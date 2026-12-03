#include "directorymonitoring.h"
#include <QDir>
#include <QFileInfo>
#include <QTimer>
#include "processfile.h"

DirectoryMonitoring::DirectoryMonitoring(QObject *parent)
    : QFileSystemWatcher(parent)
    , processFile(new ProcessFile(this))
{

    path = "D:/Temp/dip/CLIENT/dir/";

    qInfo() << "Мониторинг директории:" << path;

    // Создаем директорию, если она не существует
    QDir dir(path);
    if (!dir.exists()) {
        if (dir.mkpath(".")) {
            qInfo() << "Директория создана:" << path;
        } else {
            qWarning() << "Не удалось создать директорию:" << path;
            return;
        }
    }

    if (addPath(path)) {
        qInfo() << "Директория добавлена в мониторинг";
    } else {
        qWarning() << "Не удалось добавить директорию в мониторинг:" << path;
    }

    // Инициализируем список известных файлов
    QStringList fileList = dir.entryList(QDir::Files | QDir::NoDotAndDotDot);
    knownFiles = QSet<QString>(fileList.begin(), fileList.end());

    qInfo() << "Найдено файлов в директории:" << knownFiles.size();

    connect(this, &QFileSystemWatcher::directoryChanged, this, [this](const QString &changedPath) {
        QDir dir(changedPath);
        QStringList newFileList = dir.entryList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
        QSet<QString> newFileSet = QSet<QString>(newFileList.begin(), newFileList.end());

        QSet<QString> added = newFileSet - knownFiles;

        if (!added.isEmpty()) {
            qInfo() << "Обнаружено новых файлов:" << added.size();

            for(const auto &fileName : added) {
                QString fullPath = dir.absoluteFilePath(fileName);
                qInfo() << "Обнаружен новый файл:" << fileName;

                // Проверяем, доступен ли файл
                QFileInfo fileInfo(fullPath);
                if (fileInfo.exists() && fileInfo.isReadable() && fileInfo.size() > 0) {
                    // Даем время файлу полностью скопироваться
                    QTimer::singleShot(100, this, [this, fullPath]() {
                        processFile->processFile(fullPath);
                    });
                } else {
                    qWarning() << "Файл недоступен для чтения или пустой:" << fullPath;
                }
            }
        }

        knownFiles = newFileSet;
    });
}
