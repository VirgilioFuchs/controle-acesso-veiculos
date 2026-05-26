#include "catalogovalidationdialog.h"

#include "../../../services/catalogoveiculosservice.h"

#include <QComboBox>
#include <QAbstractItemView>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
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

bool containsBlockedWildcard(const QString &value)
{
    return value.contains('%') || value.contains('_');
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

QStringList filteredValues(const QStringList &values, const QString &search)
{
    if (search.trimmed().isEmpty()) {
        return values;
    }

    const QString normalizedSearch = normalizedLookupKey(search);
    QStringList filtered;
    for (const QString &value : values) {
        if (normalizedLookupKey(value).contains(normalizedSearch)) {
            filtered.append(value);
        }
    }

    filtered.sort(Qt::CaseInsensitive);
    return filtered;
}

QStringList vehicleOptions()
{
    return {QStringLiteral("Moto"), QStringLiteral("Carro"), QStringLiteral("Van")};
}

} // namespace

CatalogoValidacaoDialog::CatalogoValidacaoDialog(const CatalogoVeiculosService &service,
                                                 Modo modo,
                                                 const QString &veiculoInicial,
                                                 const QString &marcaInicial,
                                                 QWidget *parent)
    : QDialog(parent)
    , m_service(&service)
    , m_modo(modo)
    , m_searchEdit(new QLineEdit(this))
    , m_veiculoCombo(new QComboBox(this))
    , m_marcaCombo(new QComboBox(this))
    , m_listWidget(new QListWidget(this))
    , m_feedbackLabel(new QLabel(this))
    , m_buttonBox(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
    setModal(true);
    setMinimumWidth(560);
    setWindowTitle(modo == Modo::Marca ? QStringLiteral("Nova marca") : QStringLiteral("Novo modelo"));

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 16, 16, 16);
    rootLayout->setSpacing(12);

    auto *searchRow = new QHBoxLayout();
    searchRow->setContentsMargins(0, 0, 0, 0);
    searchRow->setSpacing(10);

    m_searchEdit->setObjectName("catalogValidationSearch");
    m_searchEdit->setPlaceholderText(modo == Modo::Marca
                                         ? QStringLiteral("Buscar ou informar a nova marca")
                                         : QStringLiteral("Buscar ou informar o novo modelo"));
    searchRow->addWidget(m_searchEdit, 1);

    m_veiculoCombo->setObjectName("catalogValidationVeiculo");
    searchRow->addWidget(m_veiculoCombo, 0);

    if (m_modo == Modo::Modelo) {
        m_marcaCombo->setObjectName("catalogValidationMarca");
        searchRow->addWidget(m_marcaCombo, 0);
    } else {
        m_marcaCombo->hide();
    }

    m_listWidget->setObjectName("catalogValidationList");
    m_listWidget->setSelectionMode(QAbstractItemView::SingleSelection);

    m_feedbackLabel->setWordWrap(true);
    m_feedbackLabel->setStyleSheet("color: #cfcfcf;");

    m_buttonBox->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Adicionar"));
    m_buttonBox->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Cancelar"));

    rootLayout->addLayout(searchRow);
    rootLayout->addWidget(m_listWidget, 1);
    rootLayout->addWidget(m_feedbackLabel);
    rootLayout->addWidget(m_buttonBox);

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        refreshList();
    });
    connect(m_veiculoCombo, &QComboBox::currentTextChanged, this, [this]() {
        if (m_modo == Modo::Modelo) {
            populateMarcas(QString());
        }
        refreshList();
    });
    connect(m_marcaCombo, &QComboBox::currentTextChanged, this, [this]() {
        refreshList();
    });
    connect(m_listWidget, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (item) {
            m_searchEdit->setText(item->text());
        }
    });
    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &CatalogoValidacaoDialog::accept);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &CatalogoValidacaoDialog::reject);

    populateVeiculos(veiculoInicial);
    if (m_modo == Modo::Modelo) {
        populateMarcas(marcaInicial);
    }
    refreshList();
}

QString CatalogoValidacaoDialog::valorDigitado() const
{
    return canonicalValue(m_searchEdit->text());
}

QString CatalogoValidacaoDialog::veiculoSelecionado() const
{
    return canonicalValue(m_veiculoCombo->currentText());
}

QString CatalogoValidacaoDialog::marcaSelecionada() const
{
    if (m_modo != Modo::Modelo) {
        return QString();
    }

    return canonicalValue(m_marcaCombo->currentText());
}

void CatalogoValidacaoDialog::accept()
{
    if (!canCreateCurrentValue()) {
        return;
    }

    QDialog::accept();
}

void CatalogoValidacaoDialog::populateVeiculos(const QString &veiculoInicial)
{
    const QString veiculoDesejado = canonicalValue(veiculoInicial);
    const QString currentVeiculo = veiculoSelecionado();

    m_veiculoCombo->blockSignals(true);
    m_veiculoCombo->clear();
    for (const QString &veiculo : vehicleOptions()) {
        m_veiculoCombo->addItem(veiculo, veiculo);
    }

    const QString veiculoParaSelecionar = !veiculoDesejado.isEmpty() ? veiculoDesejado : currentVeiculo;
    const int index = m_veiculoCombo->findText(veiculoParaSelecionar);
    if (index >= 0) {
        m_veiculoCombo->setCurrentIndex(index);
    } else {
        m_veiculoCombo->setCurrentIndex(0);
    }
    m_veiculoCombo->blockSignals(false);
}

void CatalogoValidacaoDialog::populateMarcas(const QString &marcaInicial)
{
    if (m_modo != Modo::Modelo || !m_service) {
        return;
    }

    const QString veiculo = veiculoSelecionado();
    const QString marcaDesejada = canonicalValue(marcaInicial);

    m_marcaCombo->blockSignals(true);
    m_marcaCombo->clear();
    m_marcaCombo->addItem(QStringLiteral("Selecione uma marca"), QString());

    const QStringList marcas = m_service->marcasParaVeiculo(veiculo);
    for (const QString &marca : marcas) {
        m_marcaCombo->addItem(marca, marca);
    }

    if (!marcaDesejada.isEmpty()) {
        const int index = findComboIndexByCanonicalText(m_marcaCombo, marcaDesejada);
        if (index >= 0) {
            m_marcaCombo->setCurrentIndex(index);
        } else {
            m_marcaCombo->insertItem(1, marcaDesejada, QString());
            m_marcaCombo->setCurrentIndex(1);
        }
    } else {
        m_marcaCombo->setCurrentIndex(0);
    }

    m_marcaCombo->blockSignals(false);
}

QStringList CatalogoValidacaoDialog::currentContextValues() const
{
    if (!m_service || !m_service->catalogoDisponivel()) {
        return {};
    }

    if (m_modo == Modo::Marca) {
        return m_service->marcasParaVeiculo(veiculoSelecionado());
    }

    if (!currentBrandValid()) {
        return {};
    }

    return m_service->modelosPara(veiculoSelecionado(), marcaSelecionada());
}

bool CatalogoValidacaoDialog::currentValueExists() const
{
    return containsCanonicalValue(currentContextValues(), valorDigitado());
}

bool CatalogoValidacaoDialog::currentBrandValid() const
{
    if (m_modo != Modo::Modelo || !m_service || !m_service->catalogoDisponivel()) {
        return true;
    }

    return containsCanonicalValue(m_service->marcasParaVeiculo(veiculoSelecionado()), marcaSelecionada());
}

bool CatalogoValidacaoDialog::canCreateCurrentValue() const
{
    const QString value = valorDigitado();
    if (value.isEmpty() || containsBlockedWildcard(value)) {
        return false;
    }

    if (!currentBrandValid()) {
        return false;
    }

    if (!m_service || !m_service->catalogoDisponivel()) {
        return true;
    }

    return !currentValueExists();
}

void CatalogoValidacaoDialog::refreshList()
{
    const QString value = valorDigitado();
    const bool blocked = containsBlockedWildcard(value);
    const bool catalogAvailable = m_service && m_service->catalogoDisponivel();
    QString feedback;

    QStringList values;
    if (!currentBrandValid()) {
        feedback = QStringLiteral("Selecione uma marca valida para continuar.");
    } else if (!blocked && catalogAvailable) {
        values = currentContextValues();
        values = filteredValues(values, value);
        if (values.isEmpty()) {
            feedback = QStringLiteral("Nenhum item encontrado neste contexto.");
        } else if (currentValueExists()) {
            feedback = QStringLiteral("Esse item ja existe no catalogo atual.");
        }
    } else if (blocked) {
        feedback = QStringLiteral("Caracteres % e _ nao sao permitidos na busca.");
    } else if (m_service) {
        feedback = m_service->errorString();
    }

    m_listWidget->clear();
    for (const QString &item : values) {
        m_listWidget->addItem(item);
    }

    m_feedbackLabel->setText(feedback);
    m_buttonBox->button(QDialogButtonBox::Ok)->setEnabled(canCreateCurrentValue());
}
