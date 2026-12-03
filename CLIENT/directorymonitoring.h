#ifndef DIRECTORYMONITORING_H
#define DIRECTORYMONITORING_H

#include <QObject>
#include <QFileSystemWatcher>
#include <QSet>

class ProcessFile;

class DirectoryMonitoring : public QFileSystemWatcher
{
    Q_OBJECT

public:
    explicit DirectoryMonitoring(QObject *parent = nullptr);

private:
    QString path;
    QSet<QString> knownFiles;
    ProcessFile *processFile;
};

#endif // DIRECTORYMONITORING_H
