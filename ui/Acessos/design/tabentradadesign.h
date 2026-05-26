#ifndef TABENTRADADESIGN_H
#define TABENTRADADESIGN_H

#include <QLabel>
#include <QPushButton>
#include <QTableView>
#include <QWidget>

struct VagasDisponiveisSnapshot;

class TabEntradaDesign : public QWidget
{
public:
    explicit TabEntradaDesign(QWidget *parent = nullptr);
    void updateParkingAvailability(const VagasDisponiveisSnapshot &snapshot);

    QPushButton *btnInserir;
    QPushButton *btnAlterar;
    QPushButton *btnExcluir;
    QPushButton *btnConcluirSaida;

    QTableView *tvEntrada;
    QLabel *lblNenhumVeiculoEncontrado;

private:
    QLabel *m_lblVagasTotal;
    QLabel *m_lblVagasCarroVan;
    QLabel *m_lblVagasMoto;
    QLabel *m_lblVagasAviso;
};

#endif // TABENTRADADESIGN_H
