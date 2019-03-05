#ifndef ONETIMEFLAG_H
#define ONETIMEFLAG_H

#include <QVector>

class OneTimeFlag
{
    bool mIs = false;
    bool read()
    {
        bool result = mIs;
        mIs = false;
        return result;
    }

public:
    OneTimeFlag(bool is = false) { mIs = is; }
    void raise(){ mIs = true; }
    void clear(){ mIs = false; }

    inline operator bool(){ return read(); }
    inline operator int(){ return read() ? 1 : 0; }
};

template <typename T>
class OneTimeFlags
{
    QVector<OneTimeFlag> mVector;
public:
    OneTimeFlags(int sz) : mVector(sz) { }
    OneTimeFlags(T sz) : mVector(static_cast<int>(sz)) { }
    OneTimeFlag& operator[](int index) { mVector[static_cast<int>(index)]; }

    void raise()
    {
        int sz = mVector.size();
        for( int i = 0; i < sz; i ++ ) {
            mVector[i].raise();
        }
    }

    void clear()
    {
        int sz = mVector.size();
        for( int i = 0; i < sz; i ++ ) {
            mVector[i].clear();
        }
    }
};

#endif // ONETIMEFLAG_H
