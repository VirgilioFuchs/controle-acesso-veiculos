#ifndef CATALOGOVALIDATIONDIALOG_H
#define CATALOGOVALIDATIONDIALOG_H

#include <QDialog>
#include <QString>
#include <QStringList>

class CatalogoVeiculosService;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QListWidget;
class QLineEdit;

class CatalogoValidacaoDialog : public QDialog
{
public:
    enum class Modo {
        Marca,
        Modelo
    };

    explicit CatalogoValidacaoDialog(const CatalogoVeiculosService &service,
                                     Modo modo,
                                     const QString &veiculoInicial,
                                     const QString &marcaInicial = QString(),
                                     QWidget *parent = nullptr);

    QString valorDigitado() const;
    QString veiculoSelecionado() const;
    QString marcaSelecionada() const;

protected:
    void accept() override;

private:
    void populateVeiculos(const QString &veiculoInicial);
    void populateMarcas(const QString &marcaInicial);
    void refreshList();
    bool canCreateCurrentValue() const;
    bool currentValueExists() const;
    bool currentBrandValid() const;
    QStringList currentContextValues() const;

    const CatalogoVeiculosService *m_service;
    Modo m_modo;
    QLineEdit *m_searchEdit;
    QComboBox *m_veiculoCombo;
    QComboBox *m_marcaCombo;
    QListWidget *m_listWidget;
    QLabel *m_feedbackLabel;
    QDialogButtonBox *m_buttonBox;
};

#endif // CATALOGOVALIDATIONDIALOG_H
