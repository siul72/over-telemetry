//
// Created by lukit on 12/4/25.
//

#include "QtUtils.h"

#include <qdiriterator.h>
#include <QFile>

bool QtUtils::checkQtResource()
{
    QDirIterator it(":/", QDirIterator::Subdirectories);
    while (it.hasNext()) {
        qDebug() << it.next();
    }
    // Try to open the resource by its prefix/path
    QFile res(":/icons/speed.png");

    qDebug() << "Resource path:" << res.fileName();
    qDebug() << "Exists?" << res.exists();

    if (res.open(QIODevice::ReadOnly)) {
        QByteArray data = res.readAll();
        qDebug() << "Size of resource:" << data.size() << "bytes";
        return true;
    } else {
        qDebug() << "Failed to open resource";
        return false;
    }
}
