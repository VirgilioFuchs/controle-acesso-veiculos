#ifndef CATALOGOVEICULOSSERVICE_H
#define CATALOGOVEICULOSSERVICE_H

#include <QJsonObject>
#include <QString>
#include <QStringList>

class CatalogoVeiculosService
{
public:
    explicit CatalogoVeiculosService(const QString &storageDirectory = QString(),
                                     const QString &seedSourcePath = QString());

    QString catalogPath() const;
    QString errorString() const;
    bool catalogoDisponivel() const;

    bool reload() const;
    bool adicionarMarca(const QString &veiculo,
                        const QString &marca,
                        QString &marcaCanonica,
                        QString &errorMsg) const;
    bool adicionarModelo(const QString &veiculo,
                         const QString &marca,
                         const QString &modelo,
                         QString &modeloCanonico,
                         QString &errorMsg) const;

    QStringList marcasParaVeiculo(const QString &veiculo) const;
    QStringList modelosPara(const QString &veiculo, const QString &marca) const;
    QStringList marcasFiltradasParaVeiculo(const QString &veiculo, const QString &busca) const;
    QStringList modelosFiltradosPara(const QString &veiculo, const QString &marca, const QString &busca) const;
    QString primeiroModeloPara(const QString &veiculo, const QString &marca) const;
    bool contemModelo(const QString &veiculo, const QString &marca, const QString &modelo) const;

private:
    bool ensureLoaded() const;
    bool ensureCatalogExists() const;
    bool loadCatalog() const;
    bool saveCatalog(const QJsonObject &catalog) const;

    QString m_storageDirectory;
    QString m_seedSourcePath;
    mutable QJsonObject m_catalog;
    mutable QString m_errorString;
    mutable bool m_loaded = false;
};

#endif // CATALOGOVEICULOSSERVICE_H
