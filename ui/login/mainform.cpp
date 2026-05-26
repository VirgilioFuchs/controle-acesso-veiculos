#include "mainform.h"
#include "ui_mainform.h"

#include "../../services/useractivitylogger.h"

#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>

MainForm::MainForm(QWidget *parent, bool hideCadastroButton)
    : QMainWindow(parent)
    , ui(new Ui::MainForm)
{
    ui->setupUi(this);
    ui->telasCadastroLogin->setCurrentWidget(ui->pageLogin);

    connect(ui->btnEntrarUsuario, &QPushButton::clicked, this, &MainForm::on_btnEntrarUsuario_clicked);
    connect(ui->btnIrCadastrar, &QPushButton::clicked, this, &MainForm::on_btnIrCadastrar_clicked);
    connect(ui->btnCadastrarUsuario, &QPushButton::clicked, this, &MainForm::on_btnCadastrarUsuario_clicked);
    connect(ui->btnVoltar, &QPushButton::clicked, this, &MainForm::on_btnVoltar_clicked);
    setupEnterNavigation();

    if (hideCadastroButton) {
        ui->btnIrCadastrar->hide();
        ui->btnIrCadastrar->setEnabled(false);
        ui->pageCadastro->hide();
        ui->btnCadastrarUsuario->hide();
        ui->btnVoltar->hide();
    }
}

MainForm::~MainForm()
{
    delete ui;
}

void MainForm::setupEnterNavigation()
{
    ui->leUsuarioEntrar->installEventFilter(this);
    ui->leSenhaEntrar->installEventFilter(this);
    ui->btnEntrarUsuario->installEventFilter(this);
    ui->btnIrCadastrar->installEventFilter(this);
    ui->leNomeCadastrar->installEventFilter(this);
    ui->leLoginCadastrar->installEventFilter(this);
    ui->leSenhaCadastrar->installEventFilter(this);
    ui->btnCadastrarUsuario->installEventFilter(this);
    ui->btnVoltar->installEventFilter(this);

    ui->leUsuarioEntrar->setFocus();
}

bool MainForm::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::KeyPress) {
        return QMainWindow::eventFilter(watched, event);
    }

    const auto *keyEvent = static_cast<QKeyEvent *>(event);
    if (keyEvent->key() != Qt::Key_Return && keyEvent->key() != Qt::Key_Enter) {
        return QMainWindow::eventFilter(watched, event);
    }

    auto focusNext = [](QWidget *widget) {
        if (widget) {
            widget->setFocus(Qt::OtherFocusReason);
            if (auto *edit = qobject_cast<QLineEdit *>(widget)) {
                edit->selectAll();
            }
        }
    };

    if (watched == ui->leUsuarioEntrar) {
        focusNext(ui->leSenhaEntrar);
        return true;
    }
    if (watched == ui->leSenhaEntrar) {
        focusNext(ui->btnEntrarUsuario);
        return true;
    }
    if (watched == ui->leNomeCadastrar) {
        focusNext(ui->leLoginCadastrar);
        return true;
    }
    if (watched == ui->leLoginCadastrar) {
        focusNext(ui->leSenhaCadastrar);
        return true;
    }
    if (watched == ui->leSenhaCadastrar) {
        focusNext(ui->btnCadastrarUsuario);
        return true;
    }

    if (auto *button = qobject_cast<QPushButton *>(watched)) {
        if (button->isEnabled() && button->isVisible()) {
            button->click();
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainForm::on_btnEntrarUsuario_clicked()
{
    const QString loginDigitado = ui->leUsuarioEntrar->text().trimmed();
    const QString senhaDigitada = ui->leSenhaEntrar->text();
    UserActivityLogger::logEvent(0, 102, 202, QStringLiteral("tentativa_login"));

    if (loginDigitado.isEmpty() || senhaDigitada.isEmpty()) {
        QMessageBox::warning(this, "Atencao", "Preencha todos os campos!");
        UserActivityLogger::logEvent(0, 102, 205, QStringLiteral("campos_login_vazios"));
        return;
    }

    if (onLogin) {
        onLogin(loginDigitado, senhaDigitada);
        ui->leUsuarioEntrar->clear();
        ui->leSenhaEntrar->clear();
    }
}

void MainForm::on_btnIrCadastrar_clicked()
{
    ui->telasCadastroLogin->setCurrentWidget(ui->pageCadastro);
    UserActivityLogger::logEvent(1, 103, 203, QStringLiteral("navegou_para_cadastro"));
    UserActivityLogger::logEvent(1, 103, 201, QStringLiteral("tela_cadastro_aberta"));
    if (onNavigateToRegister) {
        onNavigateToRegister();
    }
}

void MainForm::on_btnCadastrarUsuario_clicked()
{
    const QString nomeUsuarioCadastrado = ui->leNomeCadastrar->text();
    const QString loginUsuarioCadastrado = ui->leLoginCadastrar->text().trimmed();
    const QString senhaUsuarioCadastrado = ui->leSenhaCadastrar->text();
    UserActivityLogger::logEvent(1, 104, 202, QStringLiteral("tentativa_cadastro"));

    if (loginUsuarioCadastrado.isEmpty() || senhaUsuarioCadastrado.isEmpty() || nomeUsuarioCadastrado.isEmpty()) {
        QMessageBox::warning(this, "Atencao", "Preencha todos os campos!");
        UserActivityLogger::logEvent(1, 104, 208, QStringLiteral("campos_cadastro_vazios"));
        return;
    }

    if (onRegister) {
        onRegister(nomeUsuarioCadastrado, loginUsuarioCadastrado, senhaUsuarioCadastrado);
        ui->leNomeCadastrar->clear();
        ui->leLoginCadastrar->clear();
        ui->leSenhaCadastrar->clear();
        ui->telasCadastroLogin->setCurrentWidget(ui->pageLogin);
        UserActivityLogger::logEvent(0, 104, 203, QStringLiteral("retorno_para_login_apos_cadastro"));
    }
}

void MainForm::on_btnVoltar_clicked()
{
    ui->telasCadastroLogin->setCurrentWidget(ui->pageLogin);
    UserActivityLogger::logEvent(0, 105, 203, QStringLiteral("retorno_para_login"));
    if (onNavigateBackToLogin) {
        onNavigateBackToLogin();
    }
}
