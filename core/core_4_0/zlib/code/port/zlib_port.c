/*****************************************************************************
*  Copyright (c) 2014  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : Zlib
*  File Name           : zlib_port.c
*  Author              : Satish A
*  Creation Date       : 14/Dec/2016
*
*  Description         : File porting abstraction. This file has all
*                        the calls regarding the Multiple File System(FS) support for Zlib
*
******************************************************************************/

/* ANSI Standard Includes */
#include "stdio.h"
#include "string.h"

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API Includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coredbg.h"
#include "bfs.h"
#include "rtc.h"
#include "zlib_ofs_port.h"
#include "zlib_fs_port.h"


typedef FILE* (*ZLIB_PORT_FP_START)(const UBYTE *fname, 
                    BFS_FILE_MODE_SUPPORTED requested_mode);

typedef int (*ZLIB_PORT_FP_CLOSE)(FILE *file_pointer);

typedef int (*ZLIB_PORT_FP_WRITE)(UBYTE *buf, int size, 
                   FILE *file_pointer);

typedef int (*ZLIB_PORT_FP_READ)(UBYTE* buf, int size, 
                  FILE *file_pointer);

typedef int (*ZLIB_PORT_FP_SEEK)( FILE *file_pointer, 
                  ULONG offset, int origin);

typedef int (*ZLIB_PORT_FP_DELETE)(const UBYTE *fname);

typedef int (*ZLIB_PORT_FP_REWIND)(FILE *file_pointer);

typedef int (*ZLIB_PORT_FP_FEOF)(FILE *file_pointer);

typedef int (*ZLIB_PORT_FP_FLUSH)(const FILE *file_pointer);

typedef int (*ZLIB_PORT_FP_TELL)(FILE *file_pointer);

typedef struct _ZLIB_PORTING_FUNCTIONS
{
    ZLIB_PORT_FP_CLOSE          fp_close;
    ZLIB_PORT_FP_WRITE          fp_write;
    ZLIB_PORT_FP_READ           fp_read;
    ZLIB_PORT_FP_SEEK           fp_seek;
    ZLIB_PORT_FP_DELETE         fp_delete;
    ZLIB_PORT_FP_REWIND         fp_rewind;
    ZLIB_PORT_FP_FEOF           fp_feof;
    ZLIB_PORT_FP_FLUSH          fp_flush;
    ZLIB_PORT_FP_TELL           fp_tell;
} ZLIB_PORTING_FUNCTIONS;

static ZLIB_PORTING_FUNCTIONS f_porting_interfaces[] = 
{
#ifdef ZLIB_OFS_SUPPORT
                                                            {OFS_WRAP_Close,
                                                            OFS_WRAP_Write, 
                                                            OFS_WRAP_Read, 
                                                            OFS_WRAP_Seek, 
                                                            OFS_WRAP_Delete,
                                                            OFS_WRAP_Rewind,
                                                            OFS_WRAP_Feof,
                                                            OFS_WRAP_Flush,
                                                            OFS_WRAP_Tell},
#else
    {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
#endif

#ifdef TEMPFS_USED
                                                            {fclose,
                                                            fwrite, 
                                                            fread, 
                                                            fseek, 
                                                            remove,
                                                            rewind,
                                                            feof,
                                                            fflush,
                                                            ftell},
#else
    {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
#endif

#ifdef BFS_USED		
                                                            {BFS_API_Close,
                                                            BFS_API_Write, 
                                                            BFS_API_Read, 
                                                            BFS_API_Seek, 
                                                            BFS_API_Delete,
                                                            BFS_API_Rewind,
                                                            BFS_API_Feof,
                                                            BFS_API_Flush,
                                                            BFS_API_Tell} 
#else
    {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
#endif
};

/************************************ FUNCTIONS Definition ********************************************/

FILE* ZLIB_PORT_Open(const UBYTE *fname, 
                    BFS_FILE_MODE_SUPPORTED requested_mode)
{
    return (NULL);
}

int ZLIB_PORT_Close(FILE *zlib_file_pointer)
{
    int return_value = NOT_OK;
    ZLIB_PORT_FILE_INFO *file_pointer = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

    return_value = f_porting_interfaces[file_pointer->scheme].fp_close(file_pointer->fp);

    return (return_value);
}

int ZLIB_PORT_Write(UBYTE *buf, int size, FILE *zlib_file_pointer)
{
    ULONG bytes_written = 0;
    ZLIB_PORT_FILE_INFO *file_pointer = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

#if defined(TEMPFS_USED)
    if (file_pointer->scheme == ZLIB_TEMPFS_FILE_SCHEME)
    {
        bytes_written = fwrite(buf, 1, size, file_pointer->fp);
    }
    else
#endif
    {
        bytes_written = f_porting_interfaces[file_pointer->scheme].fp_write(buf, size, file_pointer->fp);
    }

    return ( bytes_written );
}

int ZLIB_PORT_Read(UBYTE* buf, int size, FILE *zlib_file_pointer)
{
    ULONG bytes_read = 0;
    ZLIB_PORT_FILE_INFO *file_pointer = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

#if defined(TEMPFS_USED)

    if (file_pointer->scheme == ZLIB_TEMPFS_FILE_SCHEME)
    {
        bytes_read = fread(buf, 1, size, file_pointer->fp);
    }
    else
#endif
    {
        bytes_read = f_porting_interfaces[file_pointer->scheme].fp_read(buf, size, file_pointer->fp);
    }

    return bytes_read;
}

int ZLIB_PORT_Seek(FILE *zlib_file_pointer, ULONG offset, int origin)
{
    int resultant_offset = NOT_OK;
    ZLIB_PORT_FILE_INFO *file_pointer = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

    resultant_offset = f_porting_interfaces[file_pointer->scheme].fp_seek(file_pointer->fp, offset, origin);

    return ( resultant_offset );
}

int ZLIB_PORT_Delete(const UBYTE *fname)
{
    int return_value = NOT_OK;

    return ( return_value );
}

int ZLIB_PORT_Rewind(FILE *zlib_file_pointer)
{
    int return_value = NOT_OK;
    ZLIB_PORT_FILE_INFO *file_pointer = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

    return_value = f_porting_interfaces[file_pointer->scheme].fp_rewind(file_pointer->fp);

    return ( return_value );
}

int ZLIB_PORT_Feof(FILE *zlib_file_pointer)
{
    int return_value = NOT_OK;
    ZLIB_PORT_FILE_INFO *file_pointer  = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

    return_value = f_porting_interfaces[file_pointer->scheme].fp_feof(file_pointer->fp);

    return ( return_value );
}

int ZLIB_PORT_Flush(const FILE *zlib_file_pointer)
{
    int return_value = NOT_OK;
    ZLIB_PORT_FILE_INFO *file_pointer  = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

    return_value = f_porting_interfaces[file_pointer->scheme].fp_flush(file_pointer->fp);


    return ( return_value );
}

int ZLIB_PORT_Tell(FILE *zlib_file_pointer)
{
    int return_value = NOT_OK;
    ZLIB_PORT_FILE_INFO *file_pointer = (ZLIB_PORT_FILE_INFO *)zlib_file_pointer;

    return_value = f_porting_interfaces[file_pointer->scheme].fp_tell(file_pointer->fp);

    return ( return_value );
}

