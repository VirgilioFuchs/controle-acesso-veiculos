#include "catalogoveiculosservice.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QtGlobal>

namespace {

QString defaultStorageDirectory()
{
    const QString overridePath = qEnvironmentVariable("CONTROLE_ACESSO_CATALOG_DIR").trimmed();
    if (!overridePath.isEmpty()) {
        return overridePath;
    }

    const QString documentsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (documentsPath.isEmpty()) {
        return QString();
    }

    return QDir(documentsPath).filePath(QStringLiteral("PastaDados"));
}

QString canonicalValue(const QString &value)
{
    return value.simplified();
}

QString normalizedLookupKey(const QString &value)
{
    return canonicalValue(value).toCaseFolded();
}

bool containsBlockedWildcard(const QString &value)
{
    return value.contains('%') || value.contains('_');
}

QStringList filterCanonicalValues(const QStringList &values, const QString &busca)
{
    if (busca.trimmed().isEmpty()) {
        return values;
    }

    const QString buscaCanonica = normalizedLookupKey(busca);
    QStringList filtered;
    for (const QString &value : values) {
        if (normalizedLookupKey(value).contains(buscaCanonica)) {
            filtered.append(value);
        }
    }

    filtered.sort(Qt::CaseInsensitive);
    return filtered;
}

QString canonicalObjectKey(const QJsonObject &object, const QString &value)
{
    const QString expectedKey = normalizedLookupKey(value);
    if (expectedKey.isEmpty()) {
        return {};
    }

    for (const QString &existingKey : object.keys()) {
        if (normalizedLookupKey(existingKey) == expectedKey) {
            return existingKey;
        }
    }

    return {};
}

QString canonicalArrayValue(const QJsonArray &array, const QString &value)
{
    const QString expectedKey = normalizedLookupKey(value);
    if (expectedKey.isEmpty()) {
        return {};
    }

    for (const QJsonValue &entry : array) {
        const QString entryText = entry.toString();
        if (normalizedLookupKey(entryText) == expectedKey) {
            return entryText.simplified();
        }
    }

    return {};
}

}

CatalogoVeiculosService::CatalogoVeiculosService(const QString &storageDirectory,
                                                 const QString &seedSourcePath)
    : m_storageDirectory(storageDirectory.isEmpty() ? defaultStorageDirectory() : storageDirectory)
    , m_seedSourcePath(seedSourcePath.isEmpty()
          ? qEnvironmentVariable("CONTROLE_ACESSO_CATALOG_SEED", QStringLiteral(":/catalogs/data/vehicle_catalog.json"))
          : seedSourcePath)
{
}

QString CatalogoVeiculosService::catalogPath() const
{
    if (m_storageDirectory.isEmpty()) {
        return QString();
    }

    return QDir(m_storageDirectory).filePath(QStringLiteral("vehicle_catalog.json"));
}

QString CatalogoVeiculosService::errorString() const
{
    return m_errorString;
}

bool CatalogoVeiculosService::catalogoDisponivel() const
{
    return ensureLoaded();
}

bool CatalogoVeiculosService::reload() const
{
    m_loaded = false;
    m_catalog = QJsonObject();
    m_errorString.clear();
    return ensureLoaded();
}

bool CatalogoVeiculosService::adicionarMarca(const QString &veiculo,
                                             const QString &marca,
                                             QString &marcaCanonica,
                                             QString &errorMsg) const
{
    marcaCanonica.clear();
    errorMsg.clear();

    if (!ensureLoaded()) {
        errorMsg = m_errorString;
        return false;
    }

    const QString veiculoCanonico = canonicalObjectKey(m_catalog, veiculo);
    if (veiculoCanonico.isEmpty()) {
        errorMsg = QStringLiteral("Selecione um tipo de veiculo valido antes de adicionar uma marca.");
        return false;
    }

    const QString novaMarca = canonicalValue(marca);
    if (novaMarca.isEmpty()) {
        errorMsg = QStringLiteral("Informe uma marca valida.");
        return false;
    }

    QJsonObject catalog = m_catalog;
    QJsonObject marcas = catalog.value(veiculoCanonico).toObject();
    const QString marcaExistente = canonicalObjectKey(marcas, novaMarca);
    if (!marcaExistente.isEmpty()) {
        marcaCanonica = marcaExistente;
        return true;
    }

    marcas.insert(novaMarca, QJsonArray());
    catalog.insert(veiculoCanonico, marcas);
    if (!saveCatalog(catalog)) {
        errorMsg = m_errorString;
        return false;
    }

    marcaCanonica = novaMarca;
    return true;
}

bool CatalogoVeiculosService::adicionarModelo(const QString &veiculo,
                                              const QString &marca,
                                              const QString &modelo,
                                              QString &modeloCanonico,
                                              QString &errorMsg) const
{
    modeloCanonico.clear();
    errorMsg.clear();

    if (!ensureLoaded()) {
        errorMsg = m_errorString;
        return false;
    }

    const QString veiculoCanonico = canonicalObjectKey(m_catalog, veiculo);
    if (veiculoCanonico.isEmpty()) {
        errorMsg = QStringLiteral("Selecione um tipo de veiculo valido antes de adicionar um modelo.");
        return false;
    }

    QJsonObject catalog = m_catalog;
    QJsonObject marcas = catalog.value(veiculoCanonico).toObject();
    const QString marcaCanonica = canonicalObjectKey(marcas, marca);
    if (marcaCanonica.isEmpty()) {
        errorMsg = QStringLiteral("Selecione uma marca valida antes de adicionar um modelo.");
        return false;
    }

    const QString novoModelo = canonicalValue(modelo);
    if (novoModelo.isEmpty()) {
        errorMsg = QStringLiteral("Informe um modelo valido.");
        return false;
    }

    QJsonArray modelos = marcas.value(marcaCanonica).toArray();
    const QString modeloExistente = canonicalArrayValue(modelos, novoModelo);
    if (!modeloExistente.isEmpty()) {
        modeloCanonico = modeloExistente;
        return true;
    }

    modelos.append(novoModelo);
    marcas.insert(marcaCanonica, modelos);
    catalog.insert(veiculoCanonico, marcas);
    if (!saveCatalog(catalog)) {
        errorMsg = m_errorString;
        return false;
    }

    modeloCanonico = novoModelo;
    return true;
}

QStringList CatalogoVeiculosService::marcasParaVeiculo(const QString &veiculo) const
{
    if (!ensureLoaded()) {
        return {};
    }

    const QString veiculoCanonico = canonicalObjectKey(m_catalog, veiculo);
    const QJsonObject marcas = m_catalog.value(veiculoCanonico).toObject();
    QStringList keys = marcas.keys();
    keys.sort(Qt::CaseInsensitive);
    return keys;
}

QStringList CatalogoVeiculosService::modelosPara(const QString &veiculo, const QString &marca) const
{
    if (!ensureLoaded()) {
        return {};
    }

    const QString veiculoCanonico = canonicalObjectKey(m_catalog, veiculo);
    const QJsonObject marcas = m_catalog.value(veiculoCanonico).toObject();
    const QString marcaCanonica = canonicalObjectKey(marcas, marca);
    const QJsonArray modelos = marcas.value(marcaCanonica).toArray();

    QStringList values;
    values.reserve(modelos.size());
    for (const QJsonValue &value : modelos) {
        const QString modelo = value.toString().simplified();
        if (!modelo.isEmpty()) {
            values.append(modelo);
        }
    }
    values.sort(Qt::CaseInsensitive);
    return values;
}

QStringList CatalogoVeiculosService::marcasFiltradasParaVeiculo(const QString &veiculo, const QString &busca) const
{
    if (!ensureLoaded()) {
        return {};
    }

    if (containsBlockedWildcard(busca)) {
        return {};
    }

    return filterCanonicalValues(marcasParaVeiculo(veiculo), busca);
}

QStringList CatalogoVeiculosService::modelosFiltradosPara(const QString &veiculo,
                                                           const QString &marca,
                                                           const QString &busca) const
{
    if (!ensureLoaded()) {
        return {};
    }

    if (containsBlockedWildcard(busca)) {
        return {};
    }

    return filterCanonicalValues(modelosPara(veiculo, marca), busca);
}

QString CatalogoVeiculosService::primeiroModeloPara(const QString &veiculo, const QString &marca) const
{
    const QStringList modelos = modelosPara(veiculo, marca);
    return modelos.isEmpty() ? QString() : modelos.first();
}

bool CatalogoVeiculosService::contemModelo(const QString &veiculo,
                                           const QString &marca,
                                           const QString &modelo) const
{
    const QString modeloBuscado = normalizedLookupKey(modelo);
    if (modeloBuscado.isEmpty()) {
        return false;
    }

    const QStringList modelos = modelosPara(veiculo, marca);
    for (const QString &modeloExistente : modelos) {
        if (normalizedLookupKey(modeloExistente) == modeloBuscado) {
            return true;
        }
    }

    return false;
}

bool CatalogoVeiculosService::ensureLoaded() const
{
    if (m_loaded) {
        return m_errorString.isEmpty();
    }

    m_loaded = true;
    return loadCatalog();
}

bool CatalogoVeiculosService::ensureCatalogExists() const
{
    const QString targetPath = catalogPath();
    if (targetPath.isEmpty()) {
        m_errorString = QStringLiteral("Nao foi possivel resolver o caminho do catalogo.");
        return false;
    }

    if (QFile::exists(targetPath)) {
        return true;
    }

    if (m_seedSourcePath.trimmed().isEmpty()) {
        m_errorString = QStringLiteral("Nenhuma origem de seed foi configurada para o catalogo.");
        return false;
    }

    QDir directory;
    if (!directory.mkpath(m_storageDirectory)) {
        m_errorString = QStringLiteral("Nao foi possivel criar a pasta do catalogo.");
        return false;
    }

    QFile sourceFile(m_seedSourcePath);
    if (!sourceFile.open(QIODevice::ReadOnly)) {
        m_errorString = QStringLiteral("Nao foi possivel abrir o seed do catalogo.");
        return false;
    }

    QSaveFile targetFile(targetPath);
    if (!targetFile.open(QIODevice::WriteOnly)) {
        m_errorString = QStringLiteral("Nao foi possivel criar o arquivo do catalogo.");
        return false;
    }

    if (targetFile.write(sourceFile.readAll()) < 0 || !targetFile.commit()) {
        m_errorString = QStringLiteral("Nao foi possivel gravar o catalogo local.");
        return false;
    }

    return true;
}

bool CatalogoVeiculosService::loadCatalog() const
{
    m_catalog = QJsonObject();
    m_errorString.clear();

    if (!ensureCatalogExists()) {
        return false;
    }

    QFile catalogFile(catalogPath());
    if (!catalogFile.open(QIODevice::ReadOnly)) {
        m_errorString = QStringLiteral("Nao foi possivel abrir o catalogo local.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(catalogFile.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        m_errorString = QStringLiteral("O catalogo local esta invalido.");
        return false;
    }

    m_catalog = document.object();
    return true;
}

bool CatalogoVeiculosService::saveCatalog(const QJsonObject &catalog) const
{
    QSaveFile catalogFile(catalogPath());
    if (!catalogFile.open(QIODevice::WriteOnly)) {
        m_errorString = QStringLiteral("Nao foi possivel gravar o catalogo local.");
        return false;
    }

    const QByteArray payload = QJsonDocument(catalog).toJson(QJsonDocument::Indented);
    if (catalogFile.write(payload) < 0 || !catalogFile.commit()) {
        m_errorString = QStringLiteral("Nao foi possivel gravar o catalogo local.");
        return false;
    }

    m_catalog = catalog;
    m_loaded = true;
    m_errorString.clear();
    return true;
}
