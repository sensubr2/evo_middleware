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
*  Project Name        : Core
*  Task/Module Name    : Zlib
*  File Name           : zlib_fs_port.h
*  Author              : Satish A
*  Creation Date       : 14/Dev/2016
*
*  Description         : Zlib multi File system port implementation. This file has all
*                        the calls regarding the File System(FS) support for Zlib
*
******************************************************************************/

#ifndef _INCLUDE_ZLIB_FS_PORT_H_
#define _INCLUDE_ZLIB_FS_PORT_H_


#define FILE    void

typedef enum _ZLIB_FILE_SCHEME
{
    ZLIB_OFS_FILE_SCHEME,
    ZLIB_TEMPFS_FILE_SCHEME,
    ZLIB_BFS_FILE_SCHEME,
    ZLIB_NO_FILE_SCHEME
} ZLIB_FILE_SCHEME;

typedef struct _zlib_file_info_
{
    FILE*    fp;
    ZLIB_FILE_SCHEME    scheme;
} ZLIB_PORT_FILE_INFO;

/************************************************************************
* ZLIB FS WRAP API FUNCTION PROTOTYPES
************************************************************************/

FILE* ZLIB_PORT_Open(const UBYTE *fname, 
                    BFS_FILE_MODE_SUPPORTED requested_mode);

int ZLIB_PORT_Close(FILE *zlib_file_pointer);


int ZLIB_PORT_Write(UBYTE *buf, int size, FILE *zlib_file_pointer);

int ZLIB_PORT_Read(UBYTE* buf, int size, FILE *zlib_file_pointer);

int ZLIB_PORT_Seek(FILE *zlib_file_pointer, ULONG offset, int origin);

int ZLIB_PORT_Delete(const UBYTE *fname);

int ZLIB_PORT_Rewind(FILE *file_pointer);

int ZLIB_PORT_Feof(FILE *zlib_file_pointer);

int ZLIB_PORT_Flush(const FILE *zlib_file_pointer);

int ZLIB_PORT_Tell(FILE *zlib_file_pointer);

#endif    /* _INCLUDE_ZLIB_FS_PORT_H_ */

