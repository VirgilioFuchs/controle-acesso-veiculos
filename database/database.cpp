#include "database.h"

#include "../validators/validators.h"

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>

namespace {

bool execStatement(const QString &statement)
{
    QSqlQuery query;
    if (!query.exec(statement)) {
        qDebug() << "Erro ao executar statement:" << query.lastError().text() << statement;
        return false;
    }

    return true;
}

bool tableExists(const QString &tableName)
{
    QSqlQuery query;
    query.prepare("SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?");
    query.addBindValue(tableName);
    if (!query.exec()) {
        qDebug() << "Erro ao verificar tabela:" << query.lastError().text() << tableName;
        return false;
    }

    return query.next();
}

bool columnExists(const QString &tableName, const QString &columnName)
{
    QSqlQuery query;
    query.prepare(QStringLiteral("PRAGMA table_info(%1)").arg(tableName));
    if (!query.exec()) {
        qDebug() << "Erro ao verificar coluna:" << query.lastError().text() << tableName << columnName;
        return false;
    }

    while (query.next()) {
        if (query.value(QStringLiteral("name")).toString() == columnName) {
            return true;
        }
    }

    return false;
}

bool normalizeVehiclePlates()
{
    QSqlQuery query;
    if (!query.exec("SELECT veiculo_id, veiculo_placa FROM veiculos ORDER BY veiculo_id ASC")) {
        qDebug() << "Erro ao ler veiculos para normalizacao:" << query.lastError().text();
        return false;
    }

    QHash<QString, int> normalizedToVehicleId;

    while (query.next()) {
        const int veiculoId = query.value(0).toInt();
        const QString rawPlate = query.value(1).toString();
        const QString normalizedPlate = Validators::formatPlateStorage(rawPlate);

        const auto existing = normalizedToVehicleId.constFind(normalizedPlate);
        if (existing == normalizedToVehicleId.cend()) {
            normalizedToVehicleId.insert(normalizedPlate, veiculoId);

            if (rawPlate.trimmed() != normalizedPlate) {
                QSqlQuery updateQuery;
                updateQuery.prepare("UPDATE veiculos SET veiculo_placa = ? WHERE veiculo_id = ?");
                updateQuery.addBindValue(normalizedPlate);
                updateQuery.addBindValue(veiculoId);
                if (!updateQuery.exec()) {
                    qDebug() << "Erro ao normalizar placa de veiculo:" << updateQuery.lastError().text();
                    return false;
                }
            }
            continue;
        }

        const int keptVehicleId = existing.value();

        QSqlQuery rebindQuery;
        rebindQuery.prepare("UPDATE veiculo_condutores SET veiculo_id = ? WHERE veiculo_id = ?");
        rebindQuery.addBindValue(keptVehicleId);
        rebindQuery.addBindValue(veiculoId);
        if (!rebindQuery.exec()) {
            qDebug() << "Erro ao consolidar relacao veiculo_condutor:" << rebindQuery.lastError().text();
            return false;
        }

        QSqlQuery deleteQuery;
        deleteQuery.prepare("DELETE FROM veiculos WHERE veiculo_id = ?");
        deleteQuery.addBindValue(veiculoId);
        if (!deleteQuery.exec()) {
            qDebug() << "Erro ao remover veiculo duplicado:" << deleteQuery.lastError().text();
            return false;
        }
    }

    return true;
}

bool ensureUniqueVehiclePlateIndex()
{
    return execStatement(
        "CREATE UNIQUE INDEX IF NOT EXISTS idx_veiculos_placa_unique "
        "ON veiculos (veiculo_placa COLLATE NOCASE)");
}

QString normalizedUserLogin(const QString &login)
{
    return login.trimmed();
}

QString makeConflictLogin(int userId)
{
    return QStringLiteral("legacy-user-%1").arg(userId);
}

} // namespace

database::database(const QString &path)
{
    m_isNew = !QFileInfo::exists(path);

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=30000");
    m_db.setDatabaseName(path);
    if (!m_db.open()) {
        qDebug() << "Erro ao abrir o banco de dados!" << m_db.lastError().text();
        return;
    }

    applyPerformancePragmas();

    if (!createTable()) {
        qDebug() << "ERRO CRITICO: falha ao preparar tabelas.";
        if (m_isNew) {
            m_db.close();
            QFile::remove(path);
        }
        return;
    }

    if (!ensureAcessosColumns()) {
        qDebug() << "ERRO CRITICO: falha ao migrar tabela acessos.";
        return;
    }

    if (!ensureAcessosIndexes()) {
        qDebug() << "ERRO CRITICO: falha ao preparar indices da tabela acessos.";
        return;
    }

    if (!ensureVeiculosColumns()) {
        qDebug() << "ERRO CRITICO: falha ao migrar tabela veiculos.";
        return;
    }

    if (!normalizeVehiclePlates()) {
        qDebug() << "ERRO CRITICO: falha ao normalizar placas de veiculos.";
        return;
    }

    if (!ensureUniqueVehiclePlateIndex()) {
        qDebug() << "ERRO CRITICO: falha ao criar indice unico de placas.";
        return;
    }

    if (!ensureUniqueUserLogins()) {
        qDebug() << "ERRO CRITICO: falha ao normalizar identidade de usuarios.";
        return;
    }

    if (!columnExists(QStringLiteral("usuarios"), QStringLiteral("perfil"))) {
        if (!execStatement("ALTER TABLE usuarios ADD COLUMN perfil VARCHAR(20) NOT NULL DEFAULT 'funcionario'")) {
            qDebug() << "ERRO CRITICO: falha ao migrar perfil de usuarios.";
            return;
        }
    }

    if (!execStatement(
            "UPDATE usuarios "
            "SET perfil = CASE "
            "WHEN lower(trim(COALESCE(perfil, ''))) = 'admin' THEN 'admin' "
            "ELSE 'funcionario' END")) {
        qDebug() << "ERRO CRITICO: falha ao normalizar perfis de usuarios.";
        return;
    }

    if (!ensureAcessosFts()) {
        qDebug() << "ERRO CRITICO: falha ao preparar FTS5 para acessos.";
        return;
    }

    optimizeDatabase();

    qDebug() << (m_isNew ? "Banco de dados criado com sucesso." : "Banco existente carregado.");
}

bool database::isOpenDatabase() const
{
    return m_db.isOpen();
}

bool database::isNewDatabase() const
{
    return m_isNew;
}

void database::applyPerformancePragmas()
{
    QSqlQuery query;
    query.exec("PRAGMA foreign_key = ON");
    query.exec("PRAGMA journal_mode = WAL");
    query.exec("PRAGMA synchronous = NORMAL");
    query.exec("PRAGMA temp_store = MEMORY");
    query.exec("PRAGMA cache_size = -20000");
    query.exec("PRAGMA mmap_size = 268435456");
}

bool database::createTable()
{
    QSqlQuery query;

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS usuarios ("
            "usuario_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "usuario_nome VARCHAR(50) NOT NULL,"
            "usuario_login VARCHAR(30) NOT NULL,"
            "usuario_senha VARCHAR(255) NOT NULL,"
            "perfil VARCHAR(20) NOT NULL DEFAULT 'funcionario',"
            "is_active BOOLEAN NOT NULL DEFAULT 1"
            ")")) {
        qDebug() << "Erro tabela usuarios:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS condutores ("
            "condutor_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "condutor_nome VARCHAR(30) NOT NULL,"
            "condutor_empresa VARCHAR(30),"
            "condutor_tipo VARCHAR(10) CHECK(condutor_tipo IN ('func', 'forn', 'resp')),"
            "is_active BOOLEAN NOT NULL DEFAULT 1"
            ")")) {
        qDebug() << "Erro tabela condutores:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS veiculos ("
            "veiculo_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "veiculo_placa VARCHAR(9) NOT NULL UNIQUE,"
            "veiculo_tipo VARCHAR(10),"
            "veiculo_modelo VARCHAR(12),"
            "veiculo_marca VARCHAR(40),"
            "veiculo_cor VARCHAR(12),"
            "is_active BOOLEAN NOT NULL DEFAULT 1"
            ")")) {
        qDebug() << "Erro tabela veiculos:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS veiculo_condutores ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "veiculo_id INTEGER NOT NULL,"
            "condutor_id INTEGER NOT NULL,"
            "FOREIGN KEY (veiculo_id) REFERENCES veiculos(veiculo_id)"
            "ON UPDATE NO ACTION ON DELETE NO ACTION,"
            "FOREIGN KEY (condutor_id) REFERENCES condutores(condutor_id)"
            "ON UPDATE NO ACTION ON DELETE NO ACTION"
            ")")) {
        qDebug() << "Erro tabela veiculos condutores:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS acessos ("
            "acesso_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "placa VARCHAR(9) NOT NULL,"
            "marca VARCHAR(40),"
            "modelo VARCHAR(12),"
            "condutor VARCHAR(30) NOT NULL,"
            "tipo VARCHAR(20),"
            "veiculo VARCHAR(20),"
            "data_acesso DATE NOT NULL,"
            "hora_entrada TIME NOT NULL,"
            "data_saida DATE,"
            "hora_saida TIME,"
            "status INTEGER NOT NULL DEFAULT 1,"
            "is_deleted INTEGER NOT NULL DEFAULT 0,"
            "usuario_id INTEGER,"
            "FOREIGN KEY (usuario_id) REFERENCES usuarios(usuario_id)"
            "ON UPDATE NO ACTION ON DELETE NO ACTION"
            ")")) {
        qDebug() << "Erro tabela acessos:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS acessos_auditoria ("
            "log_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "acesso_id INTEGER NOT NULL,"
            "acao VARCHAR(30) NOT NULL,"
            "usuario_id INTEGER,"
            "data_evento DATE NOT NULL,"
            "hora_evento TIME NOT NULL,"
            "resumo VARCHAR(255),"
            "FOREIGN KEY (acesso_id) REFERENCES acessos(acesso_id)"
            "ON UPDATE NO ACTION ON DELETE NO ACTION,"
            "FOREIGN KEY (usuario_id) REFERENCES usuarios(usuario_id)"
            "ON UPDATE NO ACTION ON DELETE NO ACTION"
            ")")) {
        qDebug() << "Erro tabela acessos_auditoria:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_acessos_usuario "
            "ON acessos (usuario_id)")) {
        qDebug() << "Erro index idx_acessos_usuario:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_acessos_placa "
            "ON acessos (placa)")) {
        qDebug() << "Erro index idx_acessos_placa:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_acessos_auditoria_acesso "
            "ON acessos_auditoria (acesso_id)")) {
        qDebug() << "Erro index idx_acessos_auditoria_acesso:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_acessos_auditoria_usuario "
            "ON acessos_auditoria (usuario_id)")) {
        qDebug() << "Erro index idx_acessos_auditoria_usuario:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_condutores_nome "
            "ON condutores (condutor_nome, condutor_id, is_active)")) {
        qDebug() << "Erro index idx_condutores_nome:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_condutores_nome_ativos "
            "ON condutores (condutor_nome COLLATE NOCASE) "
            "WHERE is_active = 1")) {
        qDebug() << "Erro index idx_condutores_nome_ativos:" << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_veiculo_condutores_pair "
            "ON veiculo_condutores (veiculo_id, condutor_id)")) {
        qDebug() << "Erro index idx_veiculo_condutores_pair:" << query.lastError().text();
        return false;
    }

    return true;
}

bool database::ensureAcessosColumns()
{
    QSqlQuery pragmaQuery;
    if (!pragmaQuery.exec("PRAGMA table_info(acessos)")) {
        qDebug() << "Erro ao ler schema de acessos:" << pragmaQuery.lastError().text();
        return false;
    }

    bool hasTipo = false;
    bool hasVeiculo = false;
    bool hasMarca = false;
    bool hasIsDeleted = false;
    bool hasDataSaida = false;

    while (pragmaQuery.next()) {
        const QString columnName = pragmaQuery.value("name").toString();
        hasTipo = hasTipo || columnName == "tipo";
        hasVeiculo = hasVeiculo || columnName == "veiculo";
        hasMarca = hasMarca || columnName == "marca";
        hasIsDeleted = hasIsDeleted || columnName == "is_deleted";
        hasDataSaida = hasDataSaida || columnName == "data_saida";
    }

    QSqlQuery alterQuery;
    if (!hasTipo && !alterQuery.exec("ALTER TABLE acessos ADD COLUMN tipo VARCHAR(20)")) {
        qDebug() << "Erro ao adicionar coluna tipo:" << alterQuery.lastError().text();
        return false;
    }

    if (!hasVeiculo && !alterQuery.exec("ALTER TABLE acessos ADD COLUMN veiculo VARCHAR(20)")) {
        qDebug() << "Erro ao adicionar coluna veiculo:" << alterQuery.lastError().text();
        return false;
    }

    if (!hasMarca && !alterQuery.exec("ALTER TABLE acessos ADD COLUMN marca VARCHAR(40)")) {
        qDebug() << "Erro ao adicionar coluna marca:" << alterQuery.lastError().text();
        return false;
    }

    if (!hasIsDeleted && !alterQuery.exec("ALTER TABLE acessos ADD COLUMN is_deleted INTEGER NOT NULL DEFAULT 0")) {
        qDebug() << "Erro ao adicionar coluna is_deleted:" << alterQuery.lastError().text();
        return false;
    }

    if (!hasDataSaida && !alterQuery.exec("ALTER TABLE acessos ADD COLUMN data_saida DATE")) {
        qDebug() << "Erro ao adicionar coluna data_saida:" << alterQuery.lastError().text();
        return false;
    }

    QSqlQuery backfillQuery;
    if (!backfillQuery.exec(
            "UPDATE acessos "
            "SET data_saida = data_acesso "
            "WHERE status = 0 "
            "AND hora_saida IS NOT NULL AND hora_saida != '' "
            "AND (data_saida IS NULL OR data_saida = '')")) {
        qDebug() << "Erro ao preencher data_saida legada:" << backfillQuery.lastError().text();
        return false;
    }

    return true;
}

bool database::ensureAcessosIndexes()
{
    QSqlQuery query;

    const QStringList statements{
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_acessos_status_entrada ON acessos (is_deleted, status, data_acesso DESC, hora_entrada DESC, acesso_id DESC)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_acessos_status_saida ON acessos (is_deleted, status, data_saida DESC, hora_saida DESC, acesso_id DESC)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_acessos_data_acesso ON acessos (is_deleted, data_acesso, hora_entrada)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_acessos_data_saida ON acessos (is_deleted, data_saida, hora_saida)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_acessos_marca_modelo ON acessos (is_deleted, marca, modelo)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_acessos_tipo_veiculo ON acessos (is_deleted, tipo, veiculo)")
    };

    for (const QString &statement : statements) {
        if (!query.exec(statement)) {
            qDebug() << "Erro ao criar indice de acessos:" << query.lastError().text() << statement;
            return false;
        }
    }

    return true;
}

bool database::ensureVeiculosColumns()
{
    QSqlQuery pragmaQuery;
    if (!pragmaQuery.exec("PRAGMA table_info(veiculos)")) {
        qDebug() << "Erro ao ler schema de veiculos:" << pragmaQuery.lastError().text();
        return false;
    }

    bool hasVeiculoMarca = false;
    while (pragmaQuery.next()) {
        hasVeiculoMarca = hasVeiculoMarca || pragmaQuery.value("name").toString() == "veiculo_marca";
    }

    if (hasVeiculoMarca) {
        return true;
    }

    QSqlQuery alterQuery;
    if (!alterQuery.exec("ALTER TABLE veiculos ADD COLUMN veiculo_marca VARCHAR(40)")) {
        qDebug() << "Erro ao adicionar coluna veiculo_marca:" << alterQuery.lastError().text();
        return false;
    }

    return true;
}

bool database::ensureUniqueUserLogins()
{
    QSqlQuery query;
    if (!query.exec("SELECT usuario_id, usuario_login FROM usuarios ORDER BY usuario_id ASC")) {
        qDebug() << "Erro ao ler usuarios para normalizacao de login:" << query.lastError().text();
        return false;
    }

    QHash<QString, int> normalizedToUserId;
    while (query.next()) {
        const int userId = query.value(0).toInt();
        const QString rawLogin = query.value(1).toString();
        QString normalized = normalizedUserLogin(rawLogin);
        if (normalized.isEmpty()) {
            normalized = makeConflictLogin(userId);
        }

        const QString identityKey = normalized.toCaseFolded();
        QString finalLogin = normalized;

        const auto existing = normalizedToUserId.constFind(identityKey);
        if (existing != normalizedToUserId.cend()) {
            finalLogin = QStringLiteral("%1-legacy-%2").arg(normalized, QString::number(userId));
            qDebug() << "Conflito legado de login detectado para usuario" << userId
                     << "- renomeando para" << finalLogin;
        }

        if (rawLogin != finalLogin) {
            QSqlQuery updateQuery;
            updateQuery.prepare("UPDATE usuarios SET usuario_login = ? WHERE usuario_id = ?");
            updateQuery.addBindValue(finalLogin);
            updateQuery.addBindValue(userId);
            if (!updateQuery.exec()) {
                qDebug() << "Erro ao normalizar login de usuario:" << updateQuery.lastError().text();
                return false;
            }
        }

        normalizedToUserId.insert(finalLogin.toCaseFolded(), userId);
    }

    return execStatement(
        "CREATE UNIQUE INDEX IF NOT EXISTS idx_usuarios_login_unique "
        "ON usuarios (usuario_login COLLATE NOCASE)");
}

bool database::ensureAcessosFts()
{
    const bool hasAcessosFts = tableExists(QStringLiteral("acessos_fts"));
    if (!hasAcessosFts && !execStatement(
            "CREATE VIRTUAL TABLE IF NOT EXISTS acessos_fts USING fts5("
            "placa, condutor, marca, modelo, veiculo, "
            "tokenize = 'trigram', "
            "content = 'acessos', content_rowid = 'acesso_id')")) {
        return false;
    }

    const QStringList triggerStatements{
        QStringLiteral(
            "CREATE TRIGGER IF NOT EXISTS acessos_fts_ai "
            "AFTER INSERT ON acessos BEGIN "
            "INSERT INTO acessos_fts(rowid, placa, condutor, marca, modelo, veiculo) "
            "VALUES (new.acesso_id, COALESCE(new.placa, ''), COALESCE(new.condutor, ''), "
            "COALESCE(new.marca, ''), COALESCE(new.modelo, ''), COALESCE(new.veiculo, '')); "
            "END;"),
        QStringLiteral(
            "CREATE TRIGGER IF NOT EXISTS acessos_fts_ad "
            "AFTER DELETE ON acessos BEGIN "
            "INSERT INTO acessos_fts(acessos_fts, rowid) VALUES('delete', old.acesso_id); "
            "END;"),
        QStringLiteral(
            "CREATE TRIGGER IF NOT EXISTS acessos_fts_au "
            "AFTER UPDATE OF placa, condutor, marca, modelo, veiculo ON acessos "
            "WHEN old.is_deleted = 0 AND new.is_deleted = 0 BEGIN "
            "INSERT INTO acessos_fts(acessos_fts, rowid) VALUES('delete', old.acesso_id); "
            "INSERT INTO acessos_fts(rowid, placa, condutor, marca, modelo, veiculo) "
            "VALUES (new.acesso_id, COALESCE(new.placa, ''), COALESCE(new.condutor, ''), "
            "COALESCE(new.marca, ''), COALESCE(new.modelo, ''), COALESCE(new.veiculo, '')); "
            "END;"),
        QStringLiteral(
            "CREATE TRIGGER IF NOT EXISTS acessos_fts_delete_soft "
            "AFTER UPDATE OF is_deleted ON acessos "
            "WHEN old.is_deleted = 0 AND new.is_deleted = 1 BEGIN "
            "INSERT INTO acessos_fts(acessos_fts, rowid) VALUES('delete', old.acesso_id); "
            "END;"),
        QStringLiteral(
            "CREATE TRIGGER IF NOT EXISTS acessos_fts_restore_soft "
            "AFTER UPDATE OF is_deleted ON acessos "
            "WHEN old.is_deleted = 1 AND new.is_deleted = 0 BEGIN "
            "INSERT INTO acessos_fts(rowid, placa, condutor, marca, modelo, veiculo) "
            "VALUES (new.acesso_id, COALESCE(new.placa, ''), COALESCE(new.condutor, ''), "
            "COALESCE(new.marca, ''), COALESCE(new.modelo, ''), COALESCE(new.veiculo, '')); "
            "END;")
    };

    for (const QString &statement : triggerStatements) {
        if (!execStatement(statement)) {
            return false;
        }
    }

    if (!hasAcessosFts && !execStatement("INSERT INTO acessos_fts(acessos_fts) VALUES('rebuild')")) {
        return false;
    }

    return true;
}

void database::optimizeDatabase()
{
    execStatement("PRAGMA optimize=0x10002");
    execStatement("PRAGMA optimize");
}
