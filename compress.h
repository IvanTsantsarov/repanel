#ifndef COMPRESS_H
#define COMPRESS_H
/*
#include <QString>
#include <QMap>

typedef quint32 CSize;
#define CSizeOf sizeof(CSize)

class Compress
{

    static quint32 readCSize( const QByteArray& data, quint32 pos );

    class Desc {
        CSize mSize = 0;
        CSize mOffset = 0;
        CSize mNameSz = 0;

    public:
        Desc(CSize sz, CSize offs, CSize nameSz) {
            mSize = sz; mOffset = offs; mNameSz = nameSz;
        }

        Desc(QByteArray& data, CSize pos);

        inline CSize size(){ return mSize; }
        inline CSize offset(){ return mOffset; }
        inline CSize nameSz(){ return mNameSz; }
        inline void setNameSz(CSize sz){ mNameSz = sz; }
        inline static CSize descSize() { return 3 * sizeof(CSize); }

        CSize append(QByteArray& data);
    };

    typedef QMap<QString, Desc> FAT;
    FAT mFat;
    QByteArray mFiles;
    int mOffset = 0;

    void clearFat();

    bool chunkReadFile(const QString& path);
    bool chunkReadDir(const QString& dirPath);
public:
    Compress();

    QByteArray inflate(const QString& dirPath, int level = 9);
    bool deflate(const QString& dirPath);

    QByteArray file(const QString& path);
};
*/
#endif // COMPRESS_H
