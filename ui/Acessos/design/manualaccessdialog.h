#ifndef MANUALACCESSDIALOG_H
#define MANUALACCESSDIALOG_H

#include <QDialog>
#include <QStringList>
#include <functional>

#include "../../../services/acessoregistroinput.h"
#include "../../../services/catalogoveiculosservice.h"

class QComboBox;
class QCompleter;
class QDateEdit;
class QDialogButtonBox;
class QFormLayout;
class QLineEdit;
class QPushButton;
class QTimeEdit;
class QWidget;

class ManualAccessDialog : public QDialog
{
public:
    explicit ManualAccessDialog(QWidget *parent = nullptr);

    AcessoRegistroInput formData() const;
    void setFormData(const AcessoRegistroInput &data);
    void setEditMode(bool editMode);
    void setCondutorSuggestions(const QStringList &suggestions);
    void setPlacaSuggestions(const QStringList &suggestions);
    void setAcceptValidationCallback(const std::function<bool(const AcessoRegistroInput &, QString &)> &callback);
    QTimeEdit *horaEntradaEdit() const { return m_horaEntradaEdit; }

protected:
    void accept() override;

private:
    QString normalizedPlate() const;
    bool hasValidPlate() const;
    QString comboValue(const QComboBox *comboBox) const;
    bool marcaAtualValida() const;
    bool modeloAtualValido() const;
    void populateVeiculos();
    void reloadMarcas(const QString &preferredMarca = QString());
    void reloadModelos(const QString &preferredModelo = QString());
    void updateCatalogActionButtons();
    void adicionarMarca();
    void adicionarModelo();

    QFormLayout *m_formLayout;
    QLineEdit *m_txtPlaca;
    QWidget *m_marcaRowWidget;
    QComboBox *m_marcaCombo;
    QPushButton *m_btnAdicionarMarca;
    QWidget *m_modeloRowWidget;
    QComboBox *m_modeloCombo;
    QPushButton *m_btnAdicionarModelo;
    QLineEdit *m_txtCondutor;
    QComboBox *m_tipoCombo;
    QComboBox *m_veiculoCombo;
    QDateEdit *m_dateAcessoEdit;
    QTimeEdit *m_horaEntradaEdit;
    QDialogButtonBox *m_buttonBox;
    CatalogoVeiculosService m_catalogoService;
    bool m_editMode = false;
    std::function<bool(const AcessoRegistroInput &, QString &)> m_acceptValidationCallback;
};

#endif // MANUALACCESSDIALOG_H
