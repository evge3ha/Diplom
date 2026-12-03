#include <QCoreApplication>
#include "server.h"
#include <QDebug>
#include <QDir>

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    Server s;

    return a.exec();
}
