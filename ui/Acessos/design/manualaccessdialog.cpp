#include "manualaccessdialog.h"
#include "catalogovalidationdialog.h"

#include "../../../validators/validators.h"

#include <QAbstractSpinBox>
#include <QComboBox>
#include <QCompleter>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QSignalBlocker>
#include <QTime>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace {

QString canonicalValue(const QString &value)
{
    return value.simplified();
}

QString normalizedLookupKey(const QString &value)
{
    return canonicalValue(value).toCaseFolded();
}

QString formattedPlateText(const QString &value)
{
    return Validators::formatPlateStorage(value);
}

bool containsCanonicalValue(const QStringList &values, const QString &candidate)
{
    const QString normalizedCandidate = normalizedLookupKey(candidate);
    if (normalizedCandidate.isEmpty()) {
        return false;
    }

    for (const QString &value : values) {
        if (normalizedLookupKey(value) == normalizedCandidate) {
            return true;
        }
    }

    return false;
}

int findComboIndexByCanonicalText(const QComboBox *comboBox, const QString &candidate)
{
    if (!comboBox || candidate.trimmed().isEmpty()) {
        return -1;
    }

    const QString normalizedCandidate = normalizedLookupKey(candidate);
    for (int index = 0; index < comboBox->count(); ++index) {
        if (normalizedLookupKey(comboBox->itemText(index)) == normalizedCandidate) {
            return index;
        }
    }

    return -1;
}

} // namespace

ManualAccessDialog::ManualAccessDialog(QWidget *parent)
    : QDialog(parent)
    , m_formLayout(nullptr)
{
    setWindowTitle("Registro Manual");
    setModal(true);
    setMinimumWidth(460);
    setStyleSheet(
        "QDialog { background-color: #151515; color: #f1f1f1; }"
        "QLabel { color: #efefef; font-size: 14px; }"
        "QLineEdit, QComboBox, QDateEdit, QTimeEdit {"
        " background-color: #202020;"
        " color: #f2f2f2;"
        " border: 1px solid #3f3f3f;"
        " border-radius: 6px;"
        " padding: 8px 10px;"
        " min-height: 18px;"
        " selection-background-color: #4f5f68;"
        " selection-color: #ffffff;"
        "}"
        "QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QTimeEdit:focus { border: 1px solid #71838d; }"
        "QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {"
        " subcontrol-origin: border;"
        " width: 18px;"
        " background-color: #2a2a2a;"
        " border-left: 1px solid #3f3f3f;"
        "}"
        "QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover {"
        "background-color: #343434; "
        "}"
        "QAbstractSpinBox::up-arrow, QAbstractSpinBox::down-arrow {"
        "width: 10px; height: 10px; "
        "}"
        "QAbstractSpinBox::up-arrow { image: url(:/images/spin-up-light.svg); }"
        "QAbstractSpinBox::down-arrow { image: url(:/images/spin-down-light.svg); }"
        "QComboBox QAbstractItemView {"
        " background-color: #202020;"
        " color: #f2f2f2;"
        " selection-background-color: #4f5f68;"
        " selection-color: #ffffff;"
        "}"
        "QPushButton {"
        " min-height: 38px;"
        " padding: 0 16px;"
        " border-radius: 7px;"
        " border: 1px solid #4c4c4c;"
        " background-color: #2b2b2b;"
        " color: #f2f2f2;"
        " font-weight: 600;"
        "}"
        "QPushButton:hover { background-color: #343434; }"
        "QPushButton:pressed { background-color: #232323; }");

    m_catalogoService.reload();

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    m_formLayout = new QFormLayout();
    m_formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_formLayout->setHorizontalSpacing(16);
    m_formLayout->setVerticalSpacing(12);

    m_txtPlaca = new QLineEdit(this);
    m_txtPlaca->setObjectName("manualAccessPlaca");
    m_txtPlaca->setPlaceholderText("ABC-1234 ou ABC-1D23");
    m_txtPlaca->setMaxLength(9);
    m_txtPlaca->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[A-Za-z0-9-]{0,9}"), m_txtPlaca));
    connect(m_txtPlaca, &QLineEdit::textEdited, this, [this](const QString &text) {
        const QString formatted = formattedPlateText(text);
        if (formatted == m_txtPlaca->text()) {
            return;
        }

        QSignalBlocker blocker(m_txtPlaca);
        m_txtPlaca->setText(formatted);
        m_txtPlaca->setCursorPosition(formatted.length());
    });

    m_veiculoCombo = new QComboBox(this);
    m_veiculoCombo->setObjectName("manualAccessVeiculo");

    m_marcaRowWidget = new QWidget(this);
    auto *marcaLayout = new QHBoxLayout(m_marcaRowWidget);
    marcaLayout->setContentsMargins(0, 0, 0, 0);
    marcaLayout->setSpacing(8);

    m_marcaCombo = new QComboBox(this);
    m_marcaCombo->setObjectName("manualAccessMarca");
    marcaLayout->addWidget(m_marcaCombo, 1);

    m_btnAdicionarMarca = new QPushButton("Nova", this);
    m_btnAdicionarMarca->setObjectName("manualAccessAdicionarMarca");
    m_btnAdicionarMarca->setMinimumWidth(88);
    marcaLayout->addWidget(m_btnAdicionarMarca);

    m_modeloRowWidget = new QWidget(this);
    auto *modeloLayout = new QHBoxLayout(m_modeloRowWidget);
    modeloLayout->setContentsMargins(0, 0, 0, 0);
    modeloLayout->setSpacing(8);

    m_modeloCombo = new QComboBox(this);
    m_modeloCombo->setObjectName("manualAccessModelo");
    modeloLayout->addWidget(m_modeloCombo, 1);

    m_btnAdicionarModelo = new QPushButton("Novo", this);
    m_btnAdicionarModelo->setObjectName("manualAccessAdicionarModelo");
    m_btnAdicionarModelo->setMinimumWidth(88);
    modeloLayout->addWidget(m_btnAdicionarModelo);

    m_txtCondutor = new QLineEdit(this);
    m_txtCondutor->setObjectName("manualAccessCondutor");
    m_txtCondutor->setPlaceholderText("Nome do condutor");

    m_tipoCombo = new QComboBox(this);
    m_tipoCombo->setObjectName("manualAccessTipo");
    m_tipoCombo->addItems({"Responsavel", "Funcionario", "Fornecedor"});

    m_dateAcessoEdit = new QDateEdit(this);
    m_dateAcessoEdit->setObjectName("manualAccessDataAcesso");
    m_dateAcessoEdit->setCalendarPopup(true);
    m_dateAcessoEdit->setDisplayFormat("dd/MM/yyyy");
    m_dateAcessoEdit->setDate(QDate::currentDate());

    m_horaEntradaEdit = new QTimeEdit(this);
    m_horaEntradaEdit->setObjectName("manualAccessHoraEntrada");
    m_horaEntradaEdit->setDisplayFormat("HH:mm");
    m_horaEntradaEdit->setTime(QTime::currentTime());
    m_horaEntradaEdit->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
    m_horaEntradaEdit->setAccelerated(true);
    m_horaEntradaEdit->setWrapping(false);
    m_horaEntradaEdit->setCorrectionMode(QAbstractSpinBox::CorrectToNearestValue);
    m_horaEntradaEdit->setKeyboardTracking(false);

    m_formLayout->addRow("Placa", m_txtPlaca);
    m_formLayout->addRow("Veiculo", m_veiculoCombo);
    m_formLayout->addRow("Marca", m_marcaRowWidget);
    m_formLayout->addRow("Modelo", m_modeloRowWidget);
    m_formLayout->addRow("Condutor", m_txtCondutor);
    m_formLayout->addRow("Tipo", m_tipoCombo);
    m_formLayout->addRow("Data Entrada", m_dateAcessoEdit);
    m_formLayout->addRow("Hora Entrada", m_horaEntradaEdit);

    m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_buttonBox->setObjectName("manualAccessButtonBox");
    m_buttonBox->button(QDialogButtonBox::Ok)->setText("Confirmar");
    m_buttonBox->button(QDialogButtonBox::Cancel)->setText("Cancelar");

    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &ManualAccessDialog::accept);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &ManualAccessDialog::reject);
    connect(m_veiculoCombo, &QComboBox::currentTextChanged, this, [this]() {
        reloadMarcas();
    });
    connect(m_marcaCombo, &QComboBox::currentTextChanged, this, [this]() {
        reloadModelos();
    });
    connect(m_btnAdicionarMarca, &QPushButton::clicked, this, &ManualAccessDialog::adicionarMarca);
    connect(m_btnAdicionarModelo, &QPushButton::clicked, this, &ManualAccessDialog::adicionarModelo);

    rootLayout->addLayout(m_formLayout);
    rootLayout->addWidget(m_buttonBox);

    populateVeiculos();
    updateCatalogActionButtons();
    setEditMode(false);
}

AcessoRegistroInput ManualAccessDialog::formData() const
{
    AcessoRegistroInput data;
    data.placa = normalizedPlate();
    data.marca = comboValue(m_marcaCombo);
    data.modelo = comboValue(m_modeloCombo);
    data.veiculo = comboValue(m_veiculoCombo);
    data.condutor = m_txtCondutor->text().trimmed();
    data.tipo = comboValue(m_tipoCombo);
    data.dataAcesso = m_dateAcessoEdit->date();
    data.horaEntrada = m_horaEntradaEdit->time();
    data.editarDataHoraEntrada = m_editMode;
    return data;
}

void ManualAccessDialog::setFormData(const AcessoRegistroInput &data)
{
    m_txtPlaca->setText(formattedPlateText(data.placa));
    m_txtCondutor->setText(data.condutor);

    const int tipoIndex = m_tipoCombo->findText(data.tipo);
    if (tipoIndex >= 0) {
        m_tipoCombo->setCurrentIndex(tipoIndex);
    }

    const int veiculoIndex = m_veiculoCombo->findText(data.veiculo);
    if (veiculoIndex >= 0) {
        m_veiculoCombo->setCurrentIndex(veiculoIndex);
    }

    reloadMarcas(data.marca);
    reloadModelos(data.modelo);

    if (data.dataAcesso.isValid()) {
        m_dateAcessoEdit->setDate(data.dataAcesso);
    }
    if (data.horaEntrada.isValid()) {
        m_horaEntradaEdit->setTime(data.horaEntrada);
    }
}

void ManualAccessDialog::setEditMode(bool editMode)
{
    m_editMode = editMode;
    m_formLayout->setRowVisible(m_dateAcessoEdit, editMode);
    m_formLayout->setRowVisible(m_horaEntradaEdit, editMode);
}

void ManualAccessDialog::setCondutorSuggestions(const QStringList &suggestions)
{
    auto *completer = new QCompleter(suggestions, this);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setFilterMode(Qt::MatchContains);
    completer->setModelSorting(QCompleter::CaseInsensitivelySortedModel);
    m_txtCondutor->setCompleter(completer);
}

void ManualAccessDialog::setPlacaSuggestions(const QStringList &suggestions)
{
    auto *completer = new QCompleter(suggestions, this);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setFilterMode(Qt::MatchContains);
    completer->setModelSorting(QCompleter::CaseSensitivelySortedModel);
    m_txtPlaca->setCompleter(completer);
}

void ManualAccessDialog::setAcceptValidationCallback(
    const std::function<bool(const AcessoRegistroInput &, QString &)> &callback)
{
    m_acceptValidationCallback = callback;
}

void ManualAccessDialog::accept()
{
    if (normalizedPlate().isEmpty() || m_txtCondutor->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Aviso", "Placa e condutor sao obrigatorios.");
        return;
    }

    if (!hasValidPlate()) {
        QMessageBox::warning(
            this,
            "Aviso",
            "Informe uma placa valida no padrao antigo (ABC-1234) ou Mercosul (ABC-1D23).");
        return;
    }

    if (m_editMode && (!m_dateAcessoEdit->date().isValid() || !m_horaEntradaEdit->time().isValid())) {
        QMessageBox::warning(this, "Aviso", "Data e hora da entrada precisam ser validas.");
        return;
    }

    if (m_acceptValidationCallback) {
        QString validationError;
        if (!m_acceptValidationCallback(formData(), validationError)) {
            if (!validationError.trimmed().isEmpty()) {
                QMessageBox::warning(this, "Aviso", validationError);
            }
            return;
        }
    }

    const QString veiculo = comboValue(m_veiculoCombo);
    const QString marca = comboValue(m_marcaCombo);
    const QString modelo = comboValue(m_modeloCombo);
    if (veiculo.isEmpty() || comboValue(m_tipoCombo).isEmpty()) {
        QMessageBox::warning(this, "Aviso", "Veiculo e tipo sao obrigatorios.");
        return;
    }

    if (m_catalogoService.catalogoDisponivel()) {
        if (!marcaAtualValida()) {
            QMessageBox::warning(this, "Aviso", "Selecione uma marca valida.");
            return;
        }
        if (!modeloAtualValido()) {
            QMessageBox::warning(this, "Aviso", "Selecione um modelo valido.");
            return;
        }
    } else {
        if (marca.isEmpty()) {
            QMessageBox::warning(this, "Aviso", "Selecione uma marca valida.");
            return;
        }
        if (modelo.isEmpty()) {
            QMessageBox::warning(this, "Aviso", "Selecione um modelo valido.");
            return;
        }
    }

    m_txtPlaca->setText(formattedPlateText(m_txtPlaca->text()));
    QDialog::accept();
}

QString ManualAccessDialog::normalizedPlate() const
{
    return Validators::formatPlateStorage(m_txtPlaca->text());
}

bool ManualAccessDialog::hasValidPlate() const
{
    const QString typed = m_txtPlaca->text().trimmed().toUpper();
    return typed == Validators::formatPlateStorage(typed) && Validators::isValidPlate(typed);
}

QString ManualAccessDialog::comboValue(const QComboBox *comboBox) const
{
    if (!comboBox) {
        return QString();
    }

    const QVariant data = comboBox->currentData();
    if (data.isValid()) {
        const QString value = data.toString().trimmed();
        if (!value.isEmpty()) {
            return value;
        }
        return QString();
    }

    return comboBox->currentText().trimmed();
}

bool ManualAccessDialog::marcaAtualValida() const
{
    const QString veiculo = comboValue(m_veiculoCombo);
    const QString marca = comboValue(m_marcaCombo);
    if (veiculo.isEmpty() || marca.isEmpty()) {
        return false;
    }

    return containsCanonicalValue(m_catalogoService.marcasParaVeiculo(veiculo), marca);
}

bool ManualAccessDialog::modeloAtualValido() const
{
    const QString veiculo = comboValue(m_veiculoCombo);
    const QString marca = comboValue(m_marcaCombo);
    const QString modelo = comboValue(m_modeloCombo);
    if (veiculo.isEmpty() || marca.isEmpty() || modelo.isEmpty()) {
        return false;
    }

    return containsCanonicalValue(m_catalogoService.modelosPara(veiculo, marca), modelo);
}

void ManualAccessDialog::populateVeiculos()
{
    const QString currentVeiculo = comboValue(m_veiculoCombo);
    const QStringList veiculos{"Moto", "Carro", "Van"};

    QSignalBlocker blocker(m_veiculoCombo);
    m_veiculoCombo->clear();
    for (const QString &veiculo : veiculos) {
        m_veiculoCombo->addItem(veiculo, veiculo);
    }

    const int currentIndex = m_veiculoCombo->findData(currentVeiculo);
    if (currentIndex >= 0) {
        m_veiculoCombo->setCurrentIndex(currentIndex);
    } else {
        m_veiculoCombo->setCurrentIndex(0);
    }

    reloadMarcas();
}

void ManualAccessDialog::reloadMarcas(const QString &preferredMarca)
{
    const QString veiculo = comboValue(m_veiculoCombo);
    const QString marcaDesejada = preferredMarca.trimmed();
    const QStringList marcas = m_catalogoService.marcasParaVeiculo(veiculo);

    QSignalBlocker blocker(m_marcaCombo);
    m_marcaCombo->clear();
    m_marcaCombo->addItem("Selecione uma marca", QString());
    for (const QString &marca : marcas) {
        m_marcaCombo->addItem(marca, marca);
    }

    const int marcaIndex = findComboIndexByCanonicalText(m_marcaCombo, marcaDesejada);
    if (marcaIndex >= 0) {
        m_marcaCombo->setCurrentIndex(marcaIndex);
    } else if (m_editMode && !marcaDesejada.isEmpty()) {
        m_marcaCombo->insertItem(1, marcaDesejada, QString());
        m_marcaCombo->setCurrentIndex(1);
    } else {
        m_marcaCombo->setCurrentIndex(0);
    }

    reloadModelos();
    updateCatalogActionButtons();
}

void ManualAccessDialog::reloadModelos(const QString &preferredModelo)
{
    const QString veiculo = comboValue(m_veiculoCombo);
    const QString marca = comboValue(m_marcaCombo);
    const QString modeloDesejado = preferredModelo.trimmed();
    const QStringList modelos = m_catalogoService.modelosPara(veiculo, marca);

    QSignalBlocker blocker(m_modeloCombo);
    m_modeloCombo->clear();
    m_modeloCombo->addItem("Selecione um modelo", QString());
    for (const QString &modelo : modelos) {
        m_modeloCombo->addItem(modelo, modelo);
    }

    const int modeloIndex = findComboIndexByCanonicalText(m_modeloCombo, modeloDesejado);
    if (modeloIndex >= 0) {
        m_modeloCombo->setCurrentIndex(modeloIndex);
    } else if (m_editMode && !modeloDesejado.isEmpty()) {
        m_modeloCombo->insertItem(1, modeloDesejado, QString());
        m_modeloCombo->setCurrentIndex(1);
    } else if (m_modeloCombo->count() > 1) {
        m_modeloCombo->setCurrentIndex(1);
    } else {
        m_modeloCombo->setCurrentIndex(0);
    }

    updateCatalogActionButtons();
}

void ManualAccessDialog::updateCatalogActionButtons()
{
    const bool catalogAvailable = m_catalogoService.catalogoDisponivel();
    const QString veiculo = comboValue(m_veiculoCombo);

    if (m_btnAdicionarMarca) {
        m_btnAdicionarMarca->setEnabled(catalogAvailable && !veiculo.isEmpty());
    }

    if (m_btnAdicionarModelo) {
        m_btnAdicionarModelo->setEnabled(catalogAvailable && marcaAtualValida());
    }
}

void ManualAccessDialog::adicionarMarca()
{
    const QString veiculo = comboValue(m_veiculoCombo);
    if (veiculo.isEmpty()) {
        QMessageBox::warning(this, "Aviso", "Selecione um tipo de veiculo antes de adicionar uma marca.");
        return;
    }
    if (!m_catalogoService.catalogoDisponivel()) {
        QMessageBox::warning(this, "Aviso", "Catalogo indisponivel. Nao foi possivel ampliar as marcas.");
        return;
    }

    CatalogoValidacaoDialog dialog(m_catalogoService, CatalogoValidacaoDialog::Modo::Marca, veiculo, QString(), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString veiculoSelecionado = dialog.veiculoSelecionado();
    const QString novaMarca = dialog.valorDigitado();
    if (novaMarca.isEmpty()) {
        QMessageBox::warning(this, "Aviso", "Informe uma marca valida.");
        return;
    }

    QString marcaCanonica;
    QString errorMsg;
    if (!m_catalogoService.adicionarMarca(veiculoSelecionado, novaMarca, marcaCanonica, errorMsg)) {
        QMessageBox::warning(this, "Aviso", errorMsg);
        return;
    }

    m_catalogoService.reload();
    const int veiculoIndex = m_veiculoCombo->findText(veiculoSelecionado);
    if (veiculoIndex >= 0) {
        m_veiculoCombo->setCurrentIndex(veiculoIndex);
    }
    reloadMarcas(marcaCanonica);
}

void ManualAccessDialog::adicionarModelo()
{
    const QString veiculo = comboValue(m_veiculoCombo);
    const QString marca = comboValue(m_marcaCombo);
    if (veiculo.isEmpty()) {
        QMessageBox::warning(this, "Aviso", "Selecione um tipo de veiculo antes de adicionar um modelo.");
        return;
    }
    if (!marcaAtualValida()) {
        QMessageBox::warning(this, "Aviso", "Selecione uma marca valida antes de adicionar um modelo.");
        return;
    }
    if (!m_catalogoService.catalogoDisponivel()) {
        QMessageBox::warning(this, "Aviso", "Catalogo indisponivel. Nao foi possivel ampliar os modelos.");
        return;
    }

    CatalogoValidacaoDialog dialog(
        m_catalogoService, CatalogoValidacaoDialog::Modo::Modelo, veiculo, marca, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString veiculoSelecionado = dialog.veiculoSelecionado();
    const QString marcaSelecionada = dialog.marcaSelecionada();
    const QString novoModelo = dialog.valorDigitado();
    if (novoModelo.isEmpty()) {
        QMessageBox::warning(this, "Aviso", "Informe um modelo valido.");
        return;
    }

    QString modeloCanonico;
    QString errorMsg;
    if (!m_catalogoService.adicionarModelo(
            veiculoSelecionado, marcaSelecionada, novoModelo, modeloCanonico, errorMsg)) {
        QMessageBox::warning(this, "Aviso", errorMsg);
        return;
    }

    m_catalogoService.reload();
    const int veiculoIndex = m_veiculoCombo->findText(veiculoSelecionado);
    if (veiculoIndex >= 0) {
        m_veiculoCombo->setCurrentIndex(veiculoIndex);
    }
    reloadMarcas(marcaSelecionada);
    reloadModelos(modeloCanonico);
}
