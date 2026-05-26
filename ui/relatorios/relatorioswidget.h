#ifndef RELATORIOSWIDGET_H
#define RELATORIOSWIDGET_H

#include <QCheckBox>
#include <QComboBox>
#include <QAbstractSpinBox>
#include <QDateEdit>
#include <QFrame>
#include <QLabel>
#include <QQuickWidget>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimeEdit>
#include <QWidget>
#include <functional>
#include <memory>

#include "../../services/relatoriosfiltros.h"
#include "../../services/relatoriosresumo.h"
#include "../Acessos/design/topbardesign.h"
#include "relatoriosdashboardmodel.h"

class RelatoriosService;

class RelatoriosWidget : public QWidget
{
public:
    using SnapshotProvider = std::function<RelatoriosResumoSnapshot(const RelatoriosFiltros &)>;

    explicit RelatoriosWidget(QWidget *parent = nullptr);
    explicit RelatoriosWidget(std::shared_ptr<RelatoriosService> relatoriosService, QWidget *parent = nullptr);
    explicit RelatoriosWidget(SnapshotProvider snapshotProvider, QWidget *parent = nullptr);
    ~RelatoriosWidget() override = default;

    std::function<void()> onVoltarClicked;
    RelatoriosFiltros currentFilters() const;

private:
    void setupUi();
    void setupConnections();
    void populateMonthSelector(QComboBox *combo) const;
    void applyFilterStateToUi();
    void updateActiveFilterSummary();
    void refreshReportData();

    TopBarDesign *m_topBar = nullptr;

    QComboBox *m_monthSelector = nullptr;
    QSpinBox *m_yearSpin = nullptr;
    QComboBox *m_modeSelector = nullptr;
    QComboBox *m_statusSelector = nullptr;
    QStackedWidget *m_modeStack = nullptr;

    QComboBox *m_semesterSelector = nullptr;
    QSpinBox *m_semesterYearSpin = nullptr;
    QComboBox *m_monthRangeStartSelector = nullptr;
    QComboBox *m_monthRangeEndSelector = nullptr;
    QSpinBox *m_monthRangeYearSpin = nullptr;
    QDateEdit *m_picoDateEdit = nullptr;
    QTimeEdit *m_timeStartEdit = nullptr;
    QTimeEdit *m_timeEndEdit = nullptr;
    QDateEdit *m_specificDateEdit = nullptr;
    QDateEdit *m_rangeStartEdit = nullptr;
    QDateEdit *m_rangeEndEdit = nullptr;
    QSpinBox *m_rangeDaysSpin = nullptr;
    QDateEdit *m_rangePreviewEdit = nullptr;
    QCheckBox *m_rangeExplicitToggle = nullptr;
    QFrame *m_rangeCardFrame = nullptr;
    QWidget *m_rangePreviewFrame = nullptr;
    QFrame *m_rangeFixedFrame = nullptr;

    QLabel *m_activeFilterLabel = nullptr;
    QQuickWidget *m_dashboardView = nullptr;
    RelatoriosDashboardModel *m_dashboardModel = nullptr;

    RelatoriosFiltros m_filters;
    SnapshotProvider m_snapshotProvider;
    std::shared_ptr<RelatoriosService> m_relatoriosService;
};

#endif // RELATORIOSWIDGET_H
