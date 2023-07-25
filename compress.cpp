
#include <QDir>

#include "compress.h"
#include "tools.h"
#include "macros.h"

//////////////////////////////////////////////////////////////////////////////////////////
/// Descritor
//////////////////////////////////////////////////////////////////////////////////////////

Compress::Desc::Desc(const QByteArray &data, CSize pos)
{
    mSize = readCSize(data, pos);
    mOffset = readCSize(data, pos + CSizeOf);
    mNameSz = readCSize(data, pos + 2 * CSizeOf);
}

CSize Compress::Desc::append(QByteArray &data)
{
    CSize array[3] = {mSize, mOffset, mNameSz};
    data.append( reinterpret_cast<char*>(&array), sizeof(array) );
    return sizeof(array);
}

//////////////////////////////////////////////////////////////////////////////////////////
/// Compress
//////////////////////////////////////////////////////////////////////////////////////////


Compress::Compress()
{

}

QByteArray Compress::inflate(const QString &dirPath, bool isReducePath, int level)
{
    QString originalPath;
    bool readResult;

    mDirPath = dirPath;
    mIsReducedDirPath = isReducePath;

    clearFat();

    // Read directory (load fat)
    if( isReducePath ) {
        originalPath = QDir::current().path();
        QDir::setCurrent(dirPath);
        readResult = chunkReadDir("");
    } else {
        readResult = chunkReadDir(dirPath);
    }

    if( !readResult) {
        return QByteArray();
    }

    if( isReducePath ) {
        QDir::setCurrent(originalPath);
    }

    // Read files
    QByteArray header;
    QList<QString> keys = mFat.keys();
    foreach (QString fileName, keys) {
        Q_ASSERT( mFat.contains(fileName) );

        Desc desc( mFat.value(fileName) );
        QByteArray utf8 = fileName.toUtf8();
        desc.append(header);
        header.append(utf8);
    }

    QByteArray headerInfl = qCompress(header, level);
    QByteArray filesInfl = qCompress(mFiles, level);

    // set size of the header as first value
    CSize sz = CSizeCast( headerInfl.size() );
    QByteArray result( reinterpret_cast<char*>(&sz), static_cast<int>(CSizeOf) );

    // add header
    result.append(headerInfl);

    // add files chunk
    result.append(filesInfl);

    return result;
}

bool Compress::inflateInFile(const QString &dirPath, const QString &destPath, bool isReducePath, int level)
{
    QDir dir(dirPath);

    if(  !dir.exists() ) {
        return false;
    }

    QByteArray data = inflate(dirPath, isReducePath, level);
    if( data.isEmpty() ) {
        return false;
    }

    return Tools::fileWrite(destPath, data);
}

bool Compress::deflate(const QString &path, bool isReducedPath)
{
    mIsReducedDirPath = isReducedPath;

    clearFat();

    bool isOk = false;
    QByteArray data = Tools::fileReadAll(path, &isOk);
    if( !isOk || data.isEmpty() ) {
        return false;
    }

    // read compressed header size
    CSize headerSizeComp = readCSize( data, 0 );

    // read and decompress header with size sz
    QByteArray header = qUncompress( data.mid(CSizeOf, static_cast<int>(headerSizeComp)) );
    CSize headerSize = CSizeCast( header.size() );

    // read fat
    for( mOffset = 0; mOffset < headerSize;) {
        Desc desc(header, mOffset);
        mOffset += Desc::descSize();
        QString path = QString::fromUtf8( header.mid( static_cast<int>(mOffset), static_cast<int>(desc.nameSz())) );
        mFat[path] = desc;
        mOffset += desc.nameSz();
    }

    // decompress files

    mFiles = qUncompress( data.mid(static_cast<int>(headerSizeComp + CSizeOf)) );

    return true;
}

QByteArray Compress::file(const QString &path, bool* isOk)
{
    QString newPath;
    if( mIsReducedDirPath && !path.isEmpty() && path[0] == '/' ) {
        newPath = path.mid(1);
    }else {
        newPath = path;
    }

    Desc desc( mFat.value(newPath) );
    if( !desc.isValid() ) {
        if( isOk) {
            *isOk = false;
        }
        return QByteArray();
    }

    if( isOk) {
        *isOk = true;
    }

    return mFiles.mid( static_cast<int>(desc.offset()), static_cast<int>(desc.size()) );
}

bool Compress::dump(const QString &destDir)
{
    QDir rootDir = QDir::current();
    if( !rootDir.exists(destDir) ) {
        if( !rootDir.mkdir(destDir) ) {
            return false;
        }
    }

    rootDir.cd(destDir);

    for( FAT::const_key_value_iterator it = mFat.constKeyValueBegin(); it != mFat.constKeyValueEnd(); ++ it ) {
#ifdef QT_5
        const QString& path = (*it).first;
        const Desc& desc = (*it).second;
#else
        const QString& path = it->first;
        const Desc& desc = it->second;
#endif


        QFileInfo fi(path);
        QString dirPath = fi.dir().path();
        if( !rootDir.exists(dirPath) ) {
            if( !rootDir.mkpath(dirPath) ) {
                return false;
            }
        }

        if( !Tools::fileWrite( STR2("%1/%2", destDir, path), mFiles.mid(static_cast<int>(desc.offset()), static_cast<int>(desc.size()))) ) {
            return false;
        }

    }

    return true;
}

bool Compress::load(const QString &srcDir, const QString &dstFile)
{
    if( !inflateInFile( srcDir, dstFile, true)) {
        return false;
    }

    return deflate( dstFile, true );
}

CSize Compress::readCSize(const QByteArray &data, CSize pos)
{
    return * (reinterpret_cast<const CSize*>(&(data.data()[pos])));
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
    QByteArray data = Tools::fileReadAll(path, &isOk);
    if( !isOk ) {
        return false;
    }

    mFiles.append( data );

    mFat[path] = Desc(data.size(), mOffset, path.length());
    mOffset += CSizeCast( data.size() );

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

        QString path = dirPath.isEmpty() ?
                    fileName :
                    STR2("%1/%2", dirPath, fileName);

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


