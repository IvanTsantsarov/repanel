#ifndef COMPRESS_H
#define COMPRESS_H

#include <QString>
#include <QMap>

typedef quint32 CSize;
#define CSizeOf sizeof(CSize)
#define CSizeCast(__value__) static_cast<CSize>(__value__)


// Structure of inflated files
// [Compressed Header size CSizeOf][header][files chunk]

// Structure of uncompressed header
// [Desc][Path], [Desc][Path]....



class Compress
{

    static quint32 readCSize( const QByteArray& data, quint32 pos );

    class Desc {
        CSize mSize = 0;
        CSize mOffset = 0;
        CSize mNameSz = 0;

    public:
        Desc(){ }

        Desc( const Desc& desc){ mSize = desc.mSize; mOffset = desc.mOffset; mNameSz = desc.mNameSz; }

        Desc(CSize sz, CSize offs, CSize nameSz) {
            mSize = sz; mOffset = offs; mNameSz = nameSz;
        }

        Desc(const QByteArray &data, CSize pos);

        bool isValid(){ return mNameSz != 0; }

        inline CSize size() const { return mSize; }
        inline CSize offset() const { return mOffset; }
        inline CSize nameSz() const { return mNameSz; }
        inline static CSize descSize() { return 3 * sizeof(CSize); }

        CSize append(QByteArray& data);
    };

    typedef QMap<QString, Desc> FAT;
    FAT mFat;
    QByteArray mFiles;
    CSize mOffset = 0;

    QString mDirPath;
    bool mIsReducedDirPath = false;
    void clearFat();

    bool chunkReadFile(const QString& path);
    bool chunkReadDir(const QString& dirPath);
public:
    Compress();

    QByteArray inflate(const QString& dirPath, bool isReducePath, int level = 9);
    bool inflateInFile(const QString& dirPath, const QString& destPath, bool isReducePath, int level = 9);
    bool deflate(const QString& dirPath, bool isReducedPath );

    QByteArray file(const QString& path, bool *isOk = nullptr);

    QString inflateDir(){ return mDirPath; }
    bool isReducedDir(){ return mIsReducedDirPath; }

    bool dump(const QString& destDir);
    bool load(const QString& srcDir, const QString& dstFile);
};

#endif // COMPRESS_H
