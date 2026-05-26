#include "useractivitylogger.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMutex>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringConverter>
#include <QTextStream>

namespace {

QMutex g_loggerMutex;
QString g_dataDirectoryPath;
QString g_logsDirectoryPath;
QString g_logFilePath;
QString g_codebookFilePath;
QString g_sessionId;
int g_sequence = 0;
int g_currentUserId = -1;
QString g_currentUserName = QStringLiteral("anonimo");
bool g_initialized = false;

const QRegularExpression kManagedLogFilePattern(
    QStringLiteral(R"(^atividade\.log\((\d{4}-\d{2}-\d{2})\)\.txt$)"));

QString sanitizeField(QString value)
{
    value.replace('\r', ' ');
    value.replace('\n', ' ');
    value.replace('|', '/');
    return value.trimmed();
}

QString redactLoginFields(QString value)
{
    static const QRegularExpression pattern(QStringLiteral(R"(\b(login|usuario)=([^\s]+))"));
    return value.replace(pattern, QStringLiteral("\\1=<oculto>"));
}

QString redactFileFields(QString value)
{
    static const QRegularExpression pattern(QStringLiteral(R"(\barquivo=([^\s]+))"));
    QRegularExpressionMatchIterator iterator = pattern.globalMatch(value);
    while (iterator.hasNext()) {
        const QRegularExpressionMatch match = iterator.next();
        const QString original = match.captured(0);
        const QString pathValue = match.captured(1);
        const QString fileName = QFileInfo(pathValue).fileName();
        const QString replacement = QStringLiteral("arquivo=%1").arg(
            fileName.isEmpty() ? QStringLiteral("<oculto>") : fileName);
        value.replace(original, replacement);
    }
    return value;
}

QString normalizeDetail(QString value)
{
    value = sanitizeField(std::move(value));
    value = redactLoginFields(std::move(value));
    value = redactFileFields(std::move(value));
    return value;
}

QString codebookText()
{
    return QStringLiteral(
        "TELAS\n"
        "0=login\n"
        "1=cadastro_usuario\n"
        "2=inicio\n"
        "3=acessos\n"
        "4=acessos_entrada\n"
        "5=acessos_saidas\n"
        "6=acessos_finalizadas\n"
        "7=relatorios\n"
        "8=admin_usuarios\n"
        "9=admin_auditoria\n"
        "\n"
        "COMPONENTES\n"
        "100=app\n"
        "101=desk_controller\n"
        "102=btn_login_entrar\n"
        "103=btn_login_ir_cadastrar\n"
        "104=btn_cadastro_salvar\n"
        "105=btn_cadastro_voltar\n"
        "106=btn_inicio_acessos\n"
        "107=btn_inicio_relatorios\n"
        "108=btn_logout\n"
        "109=topbar_voltar\n"
        "110=aba_acessos\n"
        "111=btn_acesso_inserir\n"
        "112=btn_acesso_alterar\n"
        "113=btn_acesso_excluir\n"
        "114=btn_acesso_concluir_saida\n"
        "115=revalidacao_exclusao\n"
        "116=filtro_pesquisa\n"
        "117=btn_inicio_admin_usuarios\n"
        "118=btn_inicio_admin_auditoria\n"
        "119=admin_usuarios_acao\n"
        "120=admin_auditoria_acao\n"
        "\n"
        "ACOES\n"
        "200=app_iniciada\n"
        "201=tela_aberta\n"
        "202=clique\n"
        "203=navegacao\n"
        "204=login_sucesso\n"
        "205=login_falha\n"
        "206=logout\n"
        "207=cadastro_sucesso\n"
        "208=cadastro_falha\n"
        "209=insercao_sucesso\n"
        "210=alteracao_sucesso\n"
        "211=exclusao_sucesso\n"
        "212=concluir_saida_sucesso\n"
        "213=troca_aba\n"
        "214=filtro_aplicado\n"
        "215=revalidacao_sucesso\n"
        "216=revalidacao_falha\n"
        "217=operacao_falha\n"
        "\n"
        "FORMATO_LOG\n"
        "timestamp|seq|session|user_id|user_name|screen|component|action|details\n");
}

QString legacyLogFilePath()
{
    return QDir(g_logsDirectoryPath).filePath(QStringLiteral("atividade.log.txt"));
}

QString legacyMigrationMarkerPath()
{
    return QDir(g_logsDirectoryPath).filePath(QStringLiteral("atividade.log.migration-v1.done"));
}

QString legacyBackupFilePath()
{
    return QDir(g_logsDirectoryPath).filePath(QStringLiteral("atividade.log.legacy-importado.txt"));
}

QString managedLogFilePathForDate(const QDate &date)
{
    return QDir(g_logsDirectoryPath)
        .filePath(QStringLiteral("atividade.log(%1).txt").arg(date.toString(QStringLiteral("yyyy-MM-dd"))));
}

QDate managedLogDateFromPath(const QString &filePath)
{
    const QRegularExpressionMatch match =
        kManagedLogFilePattern.match(QFileInfo(filePath).fileName());
    if (!match.hasMatch()) {
        return {};
    }

    return QDate::fromString(match.captured(1), QStringLiteral("yyyy-MM-dd"));
}

QStringList managedLogFilesSorted()
{
    QDir dir(g_logsDirectoryPath);
    const QFileInfoList entries = dir.entryInfoList(
        QStringList() << QStringLiteral("atividade.log(*).txt"),
        QDir::Files | QDir::Readable,
        QDir::Name | QDir::Reversed);

    QStringList paths;
    paths.reserve(entries.size());
    for (const QFileInfo &entry : entries) {
        if (kManagedLogFilePattern.match(entry.fileName()).hasMatch()) {
            paths.append(entry.absoluteFilePath());
        }
    }
    return paths;
}

QDate logDateFromLine(const QString &line, const QDate &fallbackDate)
{
    const int separatorIndex = line.indexOf('|');
    const QString timestamp = separatorIndex >= 0 ? line.left(separatorIndex).trimmed() : QString();

    QDateTime parsed = QDateTime::fromString(timestamp, Qt::ISODateWithMs);
    if (!parsed.isValid()) {
        parsed = QDateTime::fromString(timestamp, Qt::ISODate);
    }

    return parsed.isValid() ? parsed.date() : fallbackDate;
}

bool appendLinesToFile(const QString &filePath, const QStringList &lines)
{
    QFile logFile(filePath);
    if (!logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return false;
    }

    QTextStream stream(&logFile);
    stream.setEncoding(QStringConverter::Utf8);
    for (const QString &line : lines) {
        stream << line << '\n';
    }
    return true;
}

bool writeMarkerFile(const QString &markerPath, const QString &legacyPath)
{
    QSaveFile marker(markerPath);
    if (!marker.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream stream(&marker);
    stream.setEncoding(QStringConverter::Utf8);
    stream << "legacy_source=" << legacyPath << '\n';
    stream << "migrated_at=" << QDateTime::currentDateTime().toString(Qt::ISODateWithMs) << '\n';
    return marker.commit();
}

} // namespace

void UserActivityLogger::initialize(const QString &dataDirectoryPath)
{
    QMutexLocker locker(&g_loggerMutex);

    g_dataDirectoryPath = dataDirectoryPath;
    g_logsDirectoryPath = QDir(g_dataDirectoryPath).filePath(QStringLiteral("logs"));
    g_logFilePath = managedLogFilePathForDate(QDate::currentDate());
    g_codebookFilePath = QDir(g_logsDirectoryPath).filePath(QStringLiteral("legenda-codigos.txt"));
    g_sessionId = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddHHmmsszzz"));
    g_sequence = 0;
    g_currentUserId = -1;
    g_currentUserName = QStringLiteral("anonimo");
    g_initialized = true;

    ensureReady();
    appendLogLine(QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9")
                      .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs),
                           QString::number(++g_sequence),
                           g_sessionId,
                           QString::number(g_currentUserId),
                           sanitizeField(g_currentUserName),
                           QString::number(0),
                           QString::number(100),
                           QString::number(200),
                           QStringLiteral("sessao_iniciada")));
}

void UserActivityLogger::setCurrentUser(int userId, const QString &userName)
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    g_currentUserId = userId;
    g_currentUserName = userName.trimmed().isEmpty() ? QStringLiteral("sem_nome") : sanitizeField(userName);
}

void UserActivityLogger::clearCurrentUser()
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    g_currentUserId = -1;
    g_currentUserName = QStringLiteral("anonimo");
}

QString UserActivityLogger::dataDirectoryPath()
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    return g_dataDirectoryPath;
}

QString UserActivityLogger::logFilePath()
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    g_logFilePath = managedLogFilePathForDate(QDate::currentDate());
    return g_logFilePath;
}

QStringList UserActivityLogger::availableLogFiles()
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    return managedLogFilesSorted();
}

QString UserActivityLogger::codebookFilePath()
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    return g_codebookFilePath;
}

QString UserActivityLogger::fileLabel(const QString &filePath)
{
    const QString fileName = QFileInfo(filePath).fileName();
    return fileName.isEmpty() ? QStringLiteral("<oculto>") : fileName;
}

QStringList UserActivityLogger::readLogLines(QString &errorMsg)
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    g_logFilePath = managedLogFilePathForDate(QDate::currentDate());
    return readLogLines(g_logFilePath, errorMsg);
}

QStringList UserActivityLogger::readLogLines(const QString &filePath, QString &errorMsg)
{
    QFile logFile(filePath);
    if (!logFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        errorMsg = QStringLiteral("Nao foi possivel abrir o log de atividade.");
        return {};
    }

    QTextStream stream(&logFile);
    stream.setEncoding(QStringConverter::Utf8);
    QStringList lines;
    while (!stream.atEnd()) {
        lines.append(stream.readLine());
    }
    return lines;
}

QStringList UserActivityLogger::readCodebookLines(QString &errorMsg)
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();

    QFile codebook(g_codebookFilePath);
    if (!codebook.open(QIODevice::ReadOnly | QIODevice::Text)) {
        errorMsg = QStringLiteral("Nao foi possivel abrir a legenda de codigos.");
        return {};
    }

    QTextStream stream(&codebook);
    stream.setEncoding(QStringConverter::Utf8);
    QStringList lines;
    while (!stream.atEnd()) {
        lines.append(stream.readLine());
    }
    return lines;
}

void UserActivityLogger::logEvent(int screenCode,
                                  int componentCode,
                                  int actionCode,
                                  const QString &details)
{
    QMutexLocker locker(&g_loggerMutex);
    ensureReady();
    appendLogLine(QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9")
                      .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs),
                           QString::number(++g_sequence),
                           g_sessionId,
                           QString::number(g_currentUserId),
                           sanitizeField(g_currentUserName),
                           QString::number(screenCode),
                           QString::number(componentCode),
                           QString::number(actionCode),
                           normalizeDetail(details)));
}

void UserActivityLogger::ensureReady()
{
    if (!g_initialized) {
        const QString fallbackDataDir = QFileInfo(QStringLiteral("dados.db")).absolutePath();
        g_dataDirectoryPath = fallbackDataDir;
        g_logsDirectoryPath = QDir(g_dataDirectoryPath).filePath(QStringLiteral("logs"));
        g_logFilePath = managedLogFilePathForDate(QDate::currentDate());
        g_codebookFilePath = QDir(g_logsDirectoryPath).filePath(QStringLiteral("legenda-codigos.txt"));
        g_sessionId = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddHHmmsszzz"));
        g_initialized = true;
    }

    ensureLogDirectory();
    ensureCodebookFile();
    ensureLegacyMigration();
    g_logFilePath = managedLogFilePathForDate(QDate::currentDate());
}

void UserActivityLogger::ensureLogDirectory()
{
    QDir dir;
    dir.mkpath(g_logsDirectoryPath);
}

void UserActivityLogger::ensureCodebookFile()
{
    QFile codebook(g_codebookFilePath);
    if (codebook.exists()) {
        return;
    }

    if (!codebook.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&codebook);
    stream.setEncoding(QStringConverter::Utf8);
    stream << codebookText();
}

void UserActivityLogger::ensureLegacyMigration()
{
    const QString markerPath = legacyMigrationMarkerPath();
    const QString legacyPath = legacyLogFilePath();

    if (QFileInfo::exists(markerPath) || !QFileInfo::exists(legacyPath)) {
        return;
    }

    QFile legacyFile(legacyPath);
    if (!legacyFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&legacyFile);
    stream.setEncoding(QStringConverter::Utf8);

    const QDate fallbackDate = QFileInfo(legacyFile).lastModified().date().isValid()
        ? QFileInfo(legacyFile).lastModified().date()
        : QDate::currentDate();

    QHash<QString, QStringList> linesByTargetFile;
    while (!stream.atEnd()) {
        const QString line = stream.readLine();
        const QDate lineDate = logDateFromLine(line, fallbackDate);
        const QString targetFilePath = managedLogFilePathForDate(lineDate.isValid() ? lineDate : fallbackDate);
        linesByTargetFile[targetFilePath].append(line);
    }

    const QStringList targets = linesByTargetFile.keys();
    for (const QString &targetFilePath : targets) {
        if (!appendLinesToFile(targetFilePath, linesByTargetFile.value(targetFilePath))) {
            return;
        }
    }

    if (!writeMarkerFile(markerPath, legacyPath)) {
        return;
    }

    const QString backupPath = legacyBackupFilePath();
    if (!QFileInfo::exists(backupPath)) {
        if (!QFile::rename(legacyPath, backupPath)) {
            QFile::copy(legacyPath, backupPath);
        }
    }
}

void UserActivityLogger::appendLogLine(const QString &line)
{
    g_logFilePath = managedLogFilePathForDate(QDate::currentDate());
    QFile logFile(g_logFilePath);
    if (!logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&logFile);
    stream.setEncoding(QStringConverter::Utf8);
    stream << line << '\n';
}
