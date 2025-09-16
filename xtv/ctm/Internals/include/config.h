#ifndef __CONFIG_H__
#define __CONFIG_H__

#include "ip_defs.h"
//#define CHECK_STATUS(st) if ((st)) return st

#define CHECK_STATUS_AND_RETURN(st, ret) if ((st)) return ret
#define CHECK_XSTATUS_AND_RETURN(st, ret) if ((st == X_OK)) return ret

#ifndef PtrToUlong
#define PtrToUlong(v)((unsigned long)(v))
#endif

#ifndef PtrToUint
#define PtrToUint(v)((unsigned int)(v))
#endif

#ifndef ULongToPtr
#define ULongToPtr(v) ((void*)(v))
#endif

#ifndef UIntToPtr
#define UIntToPtr(v) ((void*)(v))
#endif
//#endif

#ifndef min
#define min(a,b) (((a) < (b)) ? (a) : (b))
#endif

#ifndef max
#define max(a,b) (((a) > (b)) ? (a) : (b))
#endif

#ifdef _MSC_VER
#define PUBFUNC
#endif

//TODO: should be sync with xtvfs
#define MAX_PATH_LENGTH 50

#define UNDEF_ULONG   ((unsigned long)-1)
#define UNDEF_UINT    ((unsigned int)-1)
#define UNDEF_USHORT  ((unsigned short)-1)

#ifdef __cplusplus

namespace NDS_NS {
    template <class N>
    char LowByte(N n) {
        return static_cast<char>(0xFF & n);
    }
}

#endif

#endif
