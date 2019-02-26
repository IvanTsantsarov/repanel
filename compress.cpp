/*
#include <QDir>

#include "compress.h"
#include "tools.h"
#include "macros.h"


Compress::Compress()
{

}

QByteArray Compress::inflate(const QString &dirPath, int level)
{
    clearFat();
    if( !chunkReadDir(dirPath)) {
        return QByteArray();
    }

    QByteArray header;
    QList<QString> keys = mFat.keys();
    foreach (QString fileName, keys) {

        Desc desc = mFat.value(fileName);
        QByteArray utf8 = fileName.toUtf8();
        desc.setNameSz(utf8.size());
        desc.append(header);
        header.append(utf8);
    }

    QByteArray headerInfl = qCompress(header, level);
    QByteArray filesInfl = qCompress(mFiles, level);

    CSize sz = headerInfl.size();
    QByteArray result( (char*) &sz, CSizeOf );
    result.append(headerInfl);
    result.append(filesInfl);

    return result;
}

bool Compress::deflate(const QString &path)
{
    clearFat();

    bool isOk = false;
    QByteArray& data = Tools::readAll(path, isOk);
    if( !isOk ) {
        return false;
    }

    CSize sz = readCSize( data, 0 );
    QByteArray header = qUncompress( data.mid(CSizeOf, sz) );
    int headerSize = header.size();

    for( CSize i = 0; i < headerSize;) {
        sz = readCSize(header, i);
        i += CSizeOf;
        Desc desc(header, i);
        i += Desc::descSize();

    }

    return true;
}

CSize Compress::readCSize(const QByteArray &data, CSize pos)
{
    return data.mid(pos, sizeof(CSize)).toUInt();
}

void Compress::clearFat()
{
    mOffset = 0;
    mFat.clear();
    mFiles.clear();
}

bool Compress::chunkReadFile(const QString &path)
{
    bool isOk = false;
    QByteArray data = Tools::readAll(path, &isOk);
    if( !isOk ) {
        return false;
    }

    mFiles.append( data );

    mFat[path] = Desc(data.size(), mOffset);
    mOffset += data.size();

    return true;
}

bool Compress::chunkReadDir(const QString &dirPath)
{
    QDir dir(dirPath);

    QStringList filters;
    filters << "*";
    QStringList files = dir.entryList(filters);

    foreach(QString fileName, files) {
        if( fileName == "." || fileName == ".." ) {
            continue;
        }

        path = STR2("%1/%2", dirPath, fileName);

        QFileInfo fi(path);
        if( fi.isDir()) {
            if( !chunkReadDir(path) ) {
                return false;
            }
        }else {
            if( !chunkReadFile(path) ) {
                return false;
            }
        }
    }

    return true;
}




Compress::Desc::Desc(QByteArray &data, CSize pos)
{
    mSize = readCSize(data, pos);
    mOffset = readCSize(data, pos + CSizeOf);
    mNameSz = readCSize(data, pos + 2 * CSizeOf);
}

CSize Compress::Desc::append(QByteArray &data)
{
    CSize array[3] = {mSize, mOffset, mNameSz};
    data.append( &array, sizeof(array) );
    return sizeof(array);
}
*/
