#include "controller/deskcontroller.h"
#include "database/database.h"
#include "services/useractivitylogger.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QStandardPaths>

QString criarDiretorioDB()
{
    QString pastaBanco = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);

    if (pastaBanco.isEmpty()) {
        qDebug() << "ERRO: Nao foi possivel determinar o caminho da criacao da pasta do usuario.";
        return QString();
    }

    QString caminhoDiretorio = QDir(pastaBanco).filePath("PastaDados");
    QDir diretorio;

    if (!diretorio.exists(caminhoDiretorio)) {
        if (diretorio.mkpath(caminhoDiretorio)) {
            qDebug() << "Diretorio criado em:" << caminhoDiretorio;
        } else {
            qDebug() << "ERRO: Falha ao criar o diretorio!";
            return QString();
        }
    } else {
        qDebug() << "Diretorio ja existe:" << caminhoDiretorio;
    }

    return QDir(caminhoDiretorio).filePath("dados.db");
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QString caminhoDb = criarDiretorioDB();

    if (caminhoDb.isEmpty()) {
        qDebug() << "ERRO CRITICO: caminho do banco invalido. Encerrando.";
        return -1;
    }

    database db(caminhoDb);
    UserActivityLogger::initialize(QFileInfo(caminhoDb).absolutePath());

    if (!db.isOpenDatabase()) {
        QMessageBox::critical(nullptr, "Erro critico", "Banco de dados nao pode ser inicializado.");
        return -1;
    }

    DeskController controller(db);
    controller.start();

    return a.exec();
}
