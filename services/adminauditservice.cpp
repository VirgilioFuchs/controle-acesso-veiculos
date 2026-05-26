#include "adminauditservice.h"

#include "../repositories/acessosrepository.h"
#include "../repositories/userrepository.h"
#include "useractivitylogger.h"

#include <QtConcurrent/QtConcurrent>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPageSize>
#include <QPdfWriter>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTextDocument>
#include <QTextStream>
#include <QStringConverter>
#include <QVector>

#include <algorithm>
#include <memory>

namespace {

struct ExportDateFilter
{
    QDate startDate;
    QDate endDate;
};

struct ExportSection
{
    QString title;
    QString sheetName;
    QString label;
    QStringList headers;
    QVector<QStringList> rows;
};

struct PreparedExport
{
    AuthenticatedUser currentUser;
    AdminAuditExportRequest::Format format = AdminAuditExportRequest::Format::Csv;
    QString outputFilePath;
    QVector<ExportSection> sections;
};

struct AsyncExportState
{
    bool success = false;
    QString outputFilePath;
    QString errorMsg;
};

QString csvEscape(QString value)
{
    value.replace('"', "\"\"");
    if (value.contains(';') || value.contains('"') || value.contains('\n') || value.contains('\r')) {
        return QStringLiteral("\"%1\"").arg(value);
    }

    return value;
}

QString xmlEscape(QString value)
{
    value.replace('&', QStringLiteral("&amp;"));
    value.replace('<', QStringLiteral("&lt;"));
    value.replace('>', QStringLiteral("&gt;"));
    value.replace('"', QStringLiteral("&quot;"));
    value.replace('\'', QStringLiteral("&apos;"));
    return value;
}

QString columnName(int columnIndex)
{
    QString name;
    int index = columnIndex + 1;
    while (index > 0) {
        const int rem = (index - 1) % 26;
        name.prepend(QChar('A' + rem));
        index = (index - 1) / 26;
    }
    return name;
}

QString sanitizeSheetName(QString name)
{
    name.replace(QRegularExpression(QStringLiteral(R"([\\/:?*\[\]])")), QStringLiteral(" "));
    name = name.simplified();
    if (name.isEmpty()) {
        return QStringLiteral("Sheet");
    }
    if (name.size() > 31) {
        name.truncate(31);
    }
    return name;
}

QDate activityLogDateFromPath(const QString &filePath)
{
    QRegularExpression pattern(QStringLiteral(R"(^atividade\.log\((\d{4}-\d{2}-\d{2})\)\.txt$)"));
    const QRegularExpressionMatch match = pattern.match(QFileInfo(filePath).fileName());
    if (!match.hasMatch()) {
        return {};
    }

    return QDate::fromString(match.captured(1), QStringLiteral("yyyy-MM-dd"));
}

bool dateInsideFilter(const QDate &date, const ExportDateFilter &filter)
{
    return date.isValid()
        && filter.startDate.isValid()
        && filter.endDate.isValid()
        && date >= filter.startDate
        && date <= filter.endDate;
}

QString csvRow(const QStringList &cells)
{
    QStringList escaped;
    escaped.reserve(cells.size());
    for (const QString &cell : cells) {
        escaped << csvEscape(cell);
    }
    return escaped.join(';');
}

QString sectionLabel(const ExportSection &section)
{
    return section.title;
}

QString xlsxCellXml(int rowIndex, int columnIndex, const QString &value, int styleId = 0)
{
    QString cell = QStringLiteral("<c r=\"%1\"").arg(columnName(columnIndex) + QString::number(rowIndex));
    if (styleId > 0) {
        cell += QStringLiteral(" s=\"%1\"").arg(styleId);
    }
    cell += QStringLiteral(" t=\"inlineStr\"><is><t xml:space=\"preserve\">%1</t></is></c>").arg(xmlEscape(value));
    return cell;
}

QString csvFileContent(const AuthenticatedUser &currentUser, const QVector<ExportSection> &sections)
{
    QString content;
    QTextStream stream(&content);
    stream << QStringLiteral("sep=;\n");
    stream << QStringLiteral("# Exportacao administrativa\n");
    stream << QStringLiteral("# Gerada por: %1 (%2)\n\n")
                  .arg(csvEscape(currentUser.name), csvEscape(currentUser.role));

    for (const ExportSection &section : sections) {
        stream << QStringLiteral("# %1\n").arg(sectionLabel(section));
        stream << csvRow(section.headers) << "\n";
        for (const QStringList &row : section.rows) {
            stream << csvRow(row) << "\n";
        }
        stream << "\n";
    }

    return content;
}

QString htmlFileContent(const AuthenticatedUser &currentUser, const QVector<ExportSection> &sections)
{
    QString html;
    QTextStream stream(&html);
    stream << "<html><head><meta charset='utf-8'>"
           << "<style>"
           << "body{font-family:'Segoe UI',sans-serif;font-size:18pt;color:#1f2937;}"
           << "h1{font-size:20pt;margin:0 0 8px 0;}"
           << "table{border-collapse:collapse;width:92%;margin:0 auto 14px auto;page-break-inside:auto;}"
           << "thead{display:table-header-group;}"
           << "tr{page-break-inside:avoid;}"
           << "th,td{border:1px solid #d1d5db;padding:5px 7px;vertical-align:top;}"
           << "th{background:#dbeafe;color:#0f172a;font-weight:700;}"
           << ".section-title-cell{background:#ffffff;color:#334155;font-size:24pt;font-weight:bold;text-align:center;border:0;padding:0 0 8px 0;}"
           << ".meta{margin-bottom:12px;}"
           << ".section{page-break-after:always;}"
           << ".section:last-child{page-break-after:auto;}"
           << ".section-wrap{width:100%;text-align:center;}"
           << "</style></head><body>";
    stream << "<h1>Exportacao administrativa</h1>";
    stream << "<div class='meta'>Gerada por: " << xmlEscape(currentUser.name) << " (" << xmlEscape(currentUser.role) << ")</div>";

    for (const ExportSection &section : sections) {
        stream << "<div class='section'><div class='section-wrap'><table align='center'><thead>";
        stream << "<tr><th class='section-title-cell' colspan='" << section.headers.size() << "'>("
               << xmlEscape(section.label) << ")</th></tr><tr>";
        for (const QString &header : section.headers) {
            stream << "<th>" << xmlEscape(header) << "</th>";
        }
        stream << "</tr></thead><tbody>";
        for (const QStringList &row : section.rows) {
            stream << "<tr>";
            for (const QString &cell : row) {
                stream << "<td>" << xmlEscape(cell) << "</td>";
            }
            stream << "</tr>";
        }
        stream << "</tbody></table></div></div>";
    }

    stream << "</body></html>";
    return html;
}

double xlsxColumnWidth(const ExportSection &section, int columnIndex)
{
    int maxSize = columnIndex < section.headers.size() ? static_cast<int>(section.headers.at(columnIndex).size()) : 10;
    for (const QStringList &row : section.rows) {
        if (columnIndex < row.size()) {
            maxSize = std::max(maxSize, static_cast<int>(row.at(columnIndex).size()));
        }
    }

    return std::min(42.0, std::max(12.0, maxSize * 1.15 + 2.0));
}

QString xlsxSheetXml(const AuthenticatedUser &currentUser, const ExportSection &section)
{
    QString sheet;
    QTextStream stream(&sheet);
    const int columnCount = std::max(1, static_cast<int>(section.headers.size()));

    stream << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>";
    stream << "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">";
    stream << "<sheetPr><pageSetUpPr fitToPage=\"1\"/></sheetPr>";
    stream << "<dimension ref=\"A1:" << columnName(columnCount - 1) << (section.rows.size() + 4) << "\"/>";
    stream << "<sheetViews><sheetView workbookViewId=\"0\"><pane ySplit=\"4\" topLeftCell=\"A5\" "
           << "activePane=\"bottomLeft\" state=\"frozen\"/></sheetView></sheetViews>";
    stream << "<sheetFormatPr defaultRowHeight=\"20\"/><cols>";
    for (int col = 0; col < columnCount; ++col) {
        stream << "<col min=\"" << (col + 1) << "\" max=\"" << (col + 1)
               << "\" width=\"" << QString::number(xlsxColumnWidth(section, col), 'f', 1)
               << "\" customWidth=\"1\"/>";
    }
    stream << "</cols><sheetData>";

    int rowIndex = 1;
    auto writeRow = [&](const QStringList &values, int styleId = 0) {
        stream << "<row r=\"" << rowIndex << "\">";
        for (int col = 0; col < values.size(); ++col) {
            stream << xlsxCellXml(rowIndex, col, values.at(col), styleId);
        }
        stream << "</row>";
        ++rowIndex;
    };

    writeRow({QStringLiteral("(%1)").arg(section.label)}, 1);
    writeRow({QStringLiteral("Gerada por"), currentUser.name, currentUser.role}, 4);
    writeRow({});
    writeRow(section.headers, 2);
    for (const QStringList &row : section.rows) {
        writeRow(row, 3);
    }

    if (columnCount > 1) {
        stream << "</sheetData><mergeCells count=\"1\"><mergeCell ref=\"A1:"
               << columnName(columnCount - 1) << "1\"/></mergeCells>";
    } else {
        stream << "</sheetData>";
    }
    stream << "<pageMargins left=\"0.35\" right=\"0.35\" top=\"0.5\" bottom=\"0.5\" "
           << "header=\"0.2\" footer=\"0.2\"/></worksheet>";
    return sheet;
}

QString xlsxWorkbookXml(const QVector<ExportSection> &sections)
{
    QString workbook = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
        "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"><sheets>");
    for (int i = 0; i < sections.size(); ++i) {
        workbook += QStringLiteral("<sheet name=\"%1\" sheetId=\"%2\" r:id=\"rId%2\"/>")
                        .arg(xmlEscape(sanitizeSheetName(sections.at(i).sheetName)),
                             QString::number(i + 1));
    }
    workbook += QStringLiteral("</sheets></workbook>");
    return workbook;
}

QString xlsxWorkbookRelsXml(const QVector<ExportSection> &sections)
{
    QString rels = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">");
    for (int i = 0; i < sections.size(); ++i) {
        rels += QStringLiteral(
                    "<Relationship Id=\"rId%1\" "
                    "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" "
                    "Target=\"worksheets/sheet%1.xml\"/>")
                    .arg(QString::number(i + 1));
    }
    rels += QStringLiteral(
                "<Relationship Id=\"rId%1\" "
                "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" "
                "Target=\"styles.xml\"/>")
                .arg(QString::number(sections.size() + 1));
    rels += QStringLiteral("</Relationships>");
    return rels;
}

QString xlsxRootRelsXml()
{
    return QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" "
        "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" "
        "Target=\"xl/workbook.xml\"/>"
        "</Relationships>");
}

QString xlsxContentTypesXml(const QVector<ExportSection> &sections)
{
    QString types = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/xl/workbook.xml\" "
        "ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
        "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>"
        "<Override PartName=\"/docProps/app.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.extended-properties+xml\"/>"
        "<Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/>");

    for (int i = 0; i < sections.size(); ++i) {
        types += QStringLiteral(
                     "<Override PartName=\"/xl/worksheets/sheet%1.xml\" "
                     "ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>")
                     .arg(QString::number(i + 1));
    }

    types += QStringLiteral("</Types>");
    return types;
}

QString xlsxDocPropsAppXml()
{
    return QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<Properties xmlns=\"http://schemas.openxmlformats.org/officeDocument/2006/extended-properties\" "
        "xmlns:vt=\"http://schemas.openxmlformats.org/officeDocument/2006/docPropsVTypes\">"
        "<Application>ControleAcessoVeiculos</Application>"
        "</Properties>");
}

QString xlsxDocPropsCoreXml()
{
    return QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" "
        "xmlns:dc=\"http://purl.org/dc/elements/1.1/\" "
        "xmlns:dcterms=\"http://purl.org/dc/terms/\" "
        "xmlns:dcmitype=\"http://purl.org/dc/dcmitype/\" "
        "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">"
        "<dc:title>Exportacao administrativa</dc:title>"
        "<dc:creator>ControleAcessoVeiculos</dc:creator>"
        "<cp:lastModifiedBy>ControleAcessoVeiculos</cp:lastModifiedBy>"
        "<dcterms:created xsi:type=\"dcterms:W3CDTF\">2026-01-01T00:00:00Z</dcterms:created>"
        "<dcterms:modified xsi:type=\"dcterms:W3CDTF\">2026-01-01T00:00:00Z</dcterms:modified>"
        "</cp:coreProperties>");
}

QString xlsxStylesXml()
{
    return QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<styleSheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
        "<fonts count=\"4\">"
        "<font><sz val=\"11\"/><name val=\"Calibri\"/></font>"
        "<font><sz val=\"16\"/><b/><name val=\"Calibri\"/></font>"
        "<font><sz val=\"11\"/><b/><name val=\"Calibri\"/></font>"
        "<font><sz val=\"11\"/><name val=\"Calibri\"/><color rgb=\"FF334155\"/></font>"
        "</fonts>"
        "<fills count=\"3\">"
        "<fill><patternFill patternType=\"none\"/></fill>"
        "<fill><patternFill patternType=\"gray125\"/></fill>"
        "<fill><patternFill patternType=\"solid\"><fgColor rgb=\"FFDbeafe\"/><bgColor indexed=\"64\"/></patternFill></fill>"
        "</fills>"
        "<borders count=\"1\"><border><left/><right/><top/><bottom/><diagonal/></border></borders>"
        "<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/></cellStyleXfs>"
        "<cellXfs count=\"5\">"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/>"
        "<xf numFmtId=\"0\" fontId=\"1\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyFont=\"1\" applyAlignment=\"1\"><alignment horizontal=\"center\" vertical=\"center\"/></xf>"
        "<xf numFmtId=\"0\" fontId=\"2\" fillId=\"2\" borderId=\"0\" xfId=\"0\" applyFont=\"1\" applyFill=\"1\" applyAlignment=\"1\"><alignment horizontal=\"center\" vertical=\"center\"/></xf>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyAlignment=\"1\"><alignment vertical=\"top\" wrapText=\"1\"/></xf>"
        "<xf numFmtId=\"0\" fontId=\"3\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyFont=\"1\" applyAlignment=\"1\"><alignment vertical=\"center\"/></xf>"
        "</cellXfs>"
        "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles>"
        "</styleSheet>");
}

bool writeTextFile(const QString &path, const QString &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << content;
    return true;
}

bool createXlsxPackage(const QString &filePath, const AuthenticatedUser &currentUser, const QVector<ExportSection> &sections)
{
    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        return false;
    }

    const QString root = QDir(tempDir.path()).filePath(QStringLiteral("xlsx"));
    QDir().mkpath(root);
    QDir().mkpath(QDir(root).filePath(QStringLiteral("_rels")));
    QDir().mkpath(QDir(root).filePath(QStringLiteral("docProps")));
    QDir().mkpath(QDir(root).filePath(QStringLiteral("xl/_rels")));
    QDir().mkpath(QDir(root).filePath(QStringLiteral("xl/worksheets")));

    if (!writeTextFile(QDir(root).filePath(QStringLiteral("[Content_Types].xml")), xlsxContentTypesXml(sections))
        || !writeTextFile(QDir(root).filePath(QStringLiteral("_rels/.rels")), xlsxRootRelsXml())
        || !writeTextFile(QDir(root).filePath(QStringLiteral("docProps/app.xml")), xlsxDocPropsAppXml())
        || !writeTextFile(QDir(root).filePath(QStringLiteral("docProps/core.xml")), xlsxDocPropsCoreXml())
        || !writeTextFile(QDir(root).filePath(QStringLiteral("xl/styles.xml")), xlsxStylesXml())
        || !writeTextFile(QDir(root).filePath(QStringLiteral("xl/workbook.xml")), xlsxWorkbookXml(sections))
        || !writeTextFile(QDir(root).filePath(QStringLiteral("xl/_rels/workbook.xml.rels")), xlsxWorkbookRelsXml(sections))) {
        return false;
    }

    for (int i = 0; i < sections.size(); ++i) {
        const QString sheetPath = QDir(root).filePath(QStringLiteral("xl/worksheets/sheet%1.xml").arg(i + 1));
        if (!writeTextFile(sheetPath, xlsxSheetXml(currentUser, sections.at(i)))) {
            return false;
        }
    }

    const QString zipPath = QDir(tempDir.path()).filePath(QStringLiteral("export.zip"));
    if (QFile::exists(zipPath)) {
        QFile::remove(zipPath);
    }

    const QString script = QStringLiteral(
        "Compress-Archive -Path '%1\\*' -DestinationPath '%2' -Force")
        .arg(QDir::toNativeSeparators(root).replace('\'', "''"),
             QDir::toNativeSeparators(zipPath).replace('\'', "''"));

    QProcess process;
    process.start(QStringLiteral("powershell.exe"), {
        QStringLiteral("-NoProfile"),
        QStringLiteral("-Command"),
        script
    });
    if (!process.waitForFinished(-1) || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return false;
    }

    if (QFile::exists(filePath)) {
        QFile::remove(filePath);
    }
    if (!QFile::rename(zipPath, filePath) && !QFile::copy(zipPath, filePath)) {
        return false;
    }

    return QFile::exists(filePath);
}

bool writePdfFile(const QString &filePath, const AuthenticatedUser &currentUser, const QVector<ExportSection> &sections)
{
    QPdfWriter writer(filePath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setResolution(300);

    QTextDocument doc;
    doc.setHtml(htmlFileContent(currentUser, sections));
    doc.setPageSize(QSizeF(writer.pageLayout().paintRectPixels(writer.resolution()).size()));
    doc.print(&writer);
    return true;
}

QString nextExportFilePath(AdminAuditExportRequest::Format format)
{
    const QString exportsDirPath = QDir(UserActivityLogger::dataDirectoryPath()).filePath(QStringLiteral("exports"));
    QDir().mkpath(exportsDirPath);
    const QString timestamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));

    switch (format) {
    case AdminAuditExportRequest::Format::Pdf:
        return QDir(exportsDirPath).filePath(QStringLiteral("admin-export-%1.pdf").arg(timestamp));
    case AdminAuditExportRequest::Format::Xlsx:
        return QDir(exportsDirPath).filePath(QStringLiteral("admin-export-%1.xlsx").arg(timestamp));
    default:
        return QDir(exportsDirPath).filePath(QStringLiteral("admin-export-%1.csv").arg(timestamp));
    }
}

QVector<QStringList> rowsFromDatabaseAudit(const AcessoAuditoriaEntries &entries, const ExportDateFilter &filter)
{
    QVector<QStringList> rows;
    for (const AcessoAuditoriaEntry &entry : entries) {
        if (!dateInsideFilter(entry.dataEvento, filter)) {
            continue;
        }

        rows.append({
            entry.dataEvento.isValid() ? entry.dataEvento.toString(QStringLiteral("dd/MM/yyyy")) : QString(),
            entry.horaEvento.isValid() ? entry.horaEvento.toString(QStringLiteral("HH:mm:ss")) : QString(),
            entry.adicionadoPor,
            entry.ator,
            entry.acao,
            entry.resumo
        });
    }
    return rows;
}

QVector<QStringList> rowsFromActivityLog(const QList<AdminAuditActivityLogEntry> &entries)
{
    QVector<QStringList> rows;
    rows.reserve(entries.size());
    for (const AdminAuditActivityLogEntry &entry : entries) {
        rows.append({
            entry.timestamp,
            entry.sequence,
            entry.sessionId,
            entry.user,
            entry.screen,
            entry.component,
            entry.action,
            entry.details,
            entry.code
        });
    }
    return rows;
}

QVector<QStringList> rowsFromUsers(const QList<UserListEntry> &users)
{
    QVector<QStringList> rows;
    rows.reserve(users.size());
    for (const UserListEntry &user : users) {
        rows.append({
            QString::number(user.id),
            user.nome,
            user.login,
            user.role,
            user.isActive ? QStringLiteral("Ativo") : QStringLiteral("Inativo")
        });
    }
    return rows;
}

bool prepareExportData(const AdminAuditService *service,
                       const AdminAuditExportRequest &request,
                       PreparedExport &prepared,
                       QString &errorMsg)
{
    errorMsg.clear();
    prepared = PreparedExport();
    prepared.currentUser = request.currentUser;
    prepared.format = request.format;

    const ExportDateFilter filter{request.startDate, request.endDate};

    if (request.includeUsers) {
        QString usersError;
        const QList<UserListEntry> users = service->loadUsers(usersError);
        if (!usersError.isEmpty()) {
            errorMsg = usersError;
            return false;
        }

        ExportSection section;
        section.title = QStringLiteral("Usuarios");
        section.sheetName = QStringLiteral("Usuarios");
        section.label = QStringLiteral("Usuarios - abaixo");
        section.headers = {
            QStringLiteral("ID"),
            QStringLiteral("Nome"),
            QStringLiteral("Login"),
            QStringLiteral("Perfil"),
            QStringLiteral("Status")
        };
        section.rows = rowsFromUsers(users);
        prepared.sections.append(section);
    }

    if (request.includeDatabaseAudit) {
        QString auditError;
        const AcessoAuditoriaEntries entries = service->loadDatabaseAudit(auditError);
        if (!auditError.isEmpty()) {
            errorMsg = auditError;
            return false;
        }

        ExportSection section;
        section.title = QStringLiteral("Auditoria do banco");
        section.sheetName = QStringLiteral("Auditoria_Banco");
        section.label = QStringLiteral("Auditoria do banco - abaixo");
        section.headers = {
            QStringLiteral("Data"),
            QStringLiteral("Hora"),
            QStringLiteral("Entrada cadastrada por"),
            QStringLiteral("Saida/acao executada por"),
            QStringLiteral("Acao"),
            QStringLiteral("Resumo")
        };
        section.rows = rowsFromDatabaseAudit(entries, filter);
        prepared.sections.append(section);
    }

    if (request.includeActivityLog) {
        QList<AdminAuditActivityLogEntry> allEntries;
        const QStringList files = service->availableActivityLogFiles();
        for (const QString &filePath : files) {
            const QDate fileDate = activityLogDateFromPath(filePath);
            if (!dateInsideFilter(fileDate, filter)) {
                continue;
            }

            QString logError;
            const QList<AdminAuditActivityLogEntry> logEntries = service->loadActivityLog(filePath, logError);
            if (!logError.isEmpty()) {
                errorMsg = logError;
                return false;
            }
            allEntries.append(logEntries);
        }

        ExportSection section;
        section.title = QStringLiteral("Log de atividade");
        section.sheetName = QStringLiteral("Log_Atividade");
        section.label = QStringLiteral("Log de atividade - abaixo");
        section.headers = {
            QStringLiteral("Timestamp"),
            QStringLiteral("Seq"),
            QStringLiteral("Sessao"),
            QStringLiteral("Usuario"),
            QStringLiteral("Tela"),
            QStringLiteral("Componente"),
            QStringLiteral("Acao"),
            QStringLiteral("Detalhes"),
            QStringLiteral("Codigo")
        };
        section.rows = rowsFromActivityLog(allEntries);
        prepared.sections.append(section);
    }

    bool hasDateFilteredRows = false;
    for (const ExportSection &section : prepared.sections) {
        if ((section.title == QStringLiteral("Auditoria do banco")
             || section.title == QStringLiteral("Log de atividade"))
            && !section.rows.isEmpty()) {
            hasDateFilteredRows = true;
            break;
        }
    }
    if ((request.includeDatabaseAudit || request.includeActivityLog) && !hasDateFilteredRows && !request.includeUsers) {
        errorMsg = QStringLiteral("Nenhum dado encontrado para o dia/periodo informado.");
        return false;
    }

    prepared.outputFilePath = nextExportFilePath(request.format);
    return true;
}

bool writePreparedExport(const PreparedExport &prepared, QString &errorMsg)
{
    errorMsg.clear();

    switch (prepared.format) {
    case AdminAuditExportRequest::Format::Pdf:
        return writePdfFile(prepared.outputFilePath, prepared.currentUser, prepared.sections);
    case AdminAuditExportRequest::Format::Xlsx:
        if (!createXlsxPackage(prepared.outputFilePath, prepared.currentUser, prepared.sections)) {
            errorMsg = QStringLiteral("Nao foi possivel gerar a exportacao.");
            return false;
        }
        return true;
    default: {
        QFile file(prepared.outputFilePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            errorMsg = file.errorString();
            return false;
        }
        QTextStream stream(&file);
        stream << csvFileContent(prepared.currentUser, prepared.sections);
        return true;
    }
    }
}

} // namespace

AdminAuditService::AdminAuditService(QObject *parent)
    : QObject(parent)
{}

AcessoAuditoriaEntries AdminAuditService::loadDatabaseAudit(QString &errorMsg) const
{
    return AcessosRepository::listarAuditoriaGeral(errorMsg);
}

QStringList AdminAuditService::availableActivityLogFiles() const
{
    return UserActivityLogger::availableLogFiles();
}

QString AdminAuditService::activityLogLabel(const QString &filePath) const
{
    const QString fileName = QFileInfo(filePath).fileName();
    QRegularExpression pattern(QStringLiteral(R"(^atividade\.log\((\d{4}-\d{2}-\d{2})\)\.txt$)"));
    const QRegularExpressionMatch match = pattern.match(fileName);
    return match.hasMatch() ? match.captured(1) : fileName;
}

QList<AdminAuditActivityLogEntry> AdminAuditService::loadActivityLog(const QString &filePath, QString &errorMsg) const
{
    QList<AdminAuditActivityLogEntry> rows;
    if (filePath.isEmpty()) {
        return rows;
    }

    const QStringList lines = UserActivityLogger::readLogLines(filePath, errorMsg);
    if (!errorMsg.isEmpty()) {
        return {};
    }

    for (const QString &line : lines) {
        const QStringList parts = line.split('|');
        if (parts.size() < 9) {
            rows.append({line, QString(), QString(), QString(), QString(), QString(), QString(), QString(), QString()});
            continue;
        }

        rows.append({
            parts.at(0),
            parts.at(1),
            parts.at(2),
            parts.at(4),
            parts.at(5),
            parts.at(6),
            parts.at(7),
            parts.at(8),
            parts.at(5) + QStringLiteral("/") + parts.at(6) + QStringLiteral("/") + parts.at(7)
        });
    }

    return rows;
}

QList<UserListEntry> AdminAuditService::loadUsers(QString &errorMsg) const
{
    return UserRepository::listarUsuarios(errorMsg);
}

QList<AdminAuditCodebookRow> AdminAuditService::loadCodebook(QString &errorMsg) const
{
    const QStringList lines = UserActivityLogger::readCodebookLines(errorMsg);
    if (!errorMsg.isEmpty()) {
        return {};
    }

    QList<AdminAuditCodebookRow> rows;
    QString currentSection;
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        if (!trimmed.contains('=')) {
            currentSection = trimmed;
            continue;
        }

        const QStringList parts = trimmed.split('=', Qt::KeepEmptyParts);
        if (parts.size() != 2) {
            continue;
        }

        rows.append({currentSection, parts.at(0), parts.at(1)});
    }

    return rows;
}

bool AdminAuditService::exportData(const AdminAuditExportRequest &request, QString &outputFilePath, QString &errorMsg) const
{
    PreparedExport prepared;
    if (!prepareExportData(this, request, prepared, errorMsg)) {
        outputFilePath.clear();
        return false;
    }

    outputFilePath = prepared.outputFilePath;
    return writePreparedExport(prepared, errorMsg);
}

bool AdminAuditService::startExport(const AdminAuditExportRequest &request, QString &errorMsg)
{
    if (isExportRunning()) {
        errorMsg = QStringLiteral("Ja existe uma exportacao em andamento.");
        return false;
    }

    PreparedExport prepared;
    if (!prepareExportData(this, request, prepared, errorMsg)) {
        return false;
    }

    auto asyncState = std::make_shared<AsyncExportState>();
    asyncState->outputFilePath = prepared.outputFilePath;

    auto *watcher = new QFutureWatcher<void>(this);
    m_exportWatcher = watcher;

    connect(watcher, &QFutureWatcher<void>::finished, this, [this, watcher, asyncState]() {
        m_exportWatcher.clear();
        watcher->deleteLater();

        if (asyncState->success) {
            emit exportFinished(asyncState->outputFilePath);
            return;
        }

        emit exportFailed(asyncState->errorMsg.isEmpty()
                              ? QStringLiteral("Nao foi possivel gerar a exportacao.")
                              : asyncState->errorMsg);
    });

    watcher->setFuture(QtConcurrent::run([prepared, asyncState]() {
        asyncState->success = writePreparedExport(prepared, asyncState->errorMsg);
    }));

    emit exportStarted();
    return true;
}

bool AdminAuditService::isExportRunning() const
{
    return m_exportWatcher && m_exportWatcher->isRunning();
}
