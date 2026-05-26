#ifndef MAINFORM_H
#define MAINFORM_H

#include <QMainWindow>
#include <functional>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainForm;
}
QT_END_NAMESPACE

class MainForm : public QMainWindow
{
public:
    explicit MainForm(QWidget *parent = nullptr, bool hideCadastroButton = false);
    ~MainForm();

    std::function<void(const QString&, const QString&)> onLogin;
    std::function<void(const QString&, const QString&, const QString&)> onRegister;
    std::function<void()> onNavigateToRegister;
    std::function<void()> onNavigateBackToLogin;

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void setupEnterNavigation();
    void on_btnEntrarUsuario_clicked();
    void on_btnIrCadastrar_clicked();
    void on_btnCadastrarUsuario_clicked();
    void on_btnVoltar_clicked();

private:
    Ui::MainForm *ui;
};

#endif // MAINFORM_H
