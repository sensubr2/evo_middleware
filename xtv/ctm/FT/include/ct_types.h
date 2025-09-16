#ifndef __CT_TYPES_H__
#define __CT_TYPES_H__

#ifdef _MSC_VER
typedef size_t CT_size_t ; //TODO: make 64 bit
#else
typedef unsigned long CT_size_t ; //TODO: make 64 bit
#endif

typedef unsigned int IMPEXP_ChunkId;

typedef enum _IMPEXP_AssetFileType {
    IMPEXP_CONTENT = 0,
    IMPEXP_METADATA
} IMPEXP_AssetFileType;

#endif
