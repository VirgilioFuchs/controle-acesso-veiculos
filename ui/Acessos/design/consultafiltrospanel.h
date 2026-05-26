#ifndef CONSULTAFILTROSPANEL_H
#define CONSULTAFILTROSPANEL_H

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QTimeEdit>
#include <QWidget>

#include "../../../services/acessosconsultafilters.h"

class ConsultaFiltrosPanel : public QWidget
{
    Q_OBJECT

public:
    enum TabMode { Entrada = 0, Saidas = 1, Finalizados = 2 };

    explicit ConsultaFiltrosPanel(TabMode mode = Entrada, QWidget *parent = nullptr);

    AcessosConsultaFilters currentFilters() const;
    void resetFilters();

signals:
    void filtersChanged();

private slots:
    void onTextFilterChanged();
    void onImmediateFilterChanged();
    void onPeriodoToggled(bool enabled);
    void onDiasAtrasChanged(int days);
    void onDataInicialChanged(const QDate &date);
    void onDataFinalChanged(const QDate &date);
    void onExtrasToggled(bool expanded);

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void setupUi();
    void setupConnections();
    void applyTabMode();
    void emitFiltersIfChanged();
    void applyDefaultPeriodRange();
    QString inputStyle() const;
    QString labelStyle() const;

    // Standard fields
    QLineEdit *m_txtMarca;
    QLineEdit *m_txtPlaca;
    QLineEdit *m_txtModelo;
    QLineEdit *m_txtCondutor;
    QLineEdit *m_txtId;

    // Advanced section toggle
    QPushButton *m_btnExtras;
    QFrame      *m_extrasFrame;

    // Period
    QCheckBox *m_chkPeriodo;
    QDateEdit *m_dateInicial;
    QDateEdit *m_dateFinal;
    QSpinBox  *m_spinDias;

    // Time range
    QCheckBox *m_chkHorario;
    QLabel *m_lblHorarioContext;
    QTimeEdit *m_timeInicial;
    QTimeEdit *m_timeFinal;

    QCheckBox *m_chkHorarioEntrada;
    QLabel *m_lblHorarioEntradaContext;
    QTimeEdit *m_timeEntradaInicial;
    QTimeEdit *m_timeEntradaFinal;

    // Vehicle type
    QComboBox *m_comboCondutorTipo;
    QComboBox *m_comboTipo;

    // Permanence
    QCheckBox *m_chkPermanencia;
    QTimeEdit *m_timePermanencia;

    // Row container widgets (used by applyTabMode to show/hide whole rows)
    QWidget *m_wPeriodoRow   = nullptr;
    QWidget *m_wHorarioRow   = nullptr;
    QWidget *m_wHorarioEntradaRow = nullptr;
    QWidget *m_wTipoPermRow  = nullptr;

    TabMode m_tabMode;
    bool m_extrasExpanded = false;
    bool m_periodRangeInitialized = false;
    QTimer m_textFilterDebounceTimer;
    AcessosConsultaFilters m_lastEmittedFilters;
    bool m_hasLastEmittedFilters = false;
};

#endif // CONSULTAFILTROSPANEL_H
