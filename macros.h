#ifndef MACROS_H
#define MACROS_H

#define UINT(__arg__) static_cast<unsigned int>((__arg__))
#define INT(__arg__) static_cast<int>((__arg__))
#define QSTR(__arg__) QString("%1").arg((__arg__))


#endif // MACROS_H
