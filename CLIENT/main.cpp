#include <QCoreApplication>
#include "directorymonitoring.h"
#include <QDir>
#include <QFile>
#include <QTextStream>



int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);


    qInfo() << "Запуск клиента мониторинга директории...";

    DirectoryMonitoring d;
    qInfo() << "Мониторинг директории запущен";

    return a.exec();
}
