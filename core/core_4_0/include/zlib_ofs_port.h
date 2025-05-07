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
*  File Name           : zlib_ofs_port.h
*  Author              : Satish A
*  Creation Date       : 04/Aug/2014
*
*  Description         : OFS File system port implementation. This file has all
*                        the calls regarding the File System(FS) support for Zlib
*
******************************************************************************/

#ifndef _INCLUDE_OFS_PORT_H_
#define _INCLUDE_OFS_PORT_H_

#define FILE    void

/**************
 *  structs   *
**************/
typedef struct _ofs_file_info_
{
    ULONG	size;
    ULONG   created_time;
    ULONG   offset;
    ULONG   mode;
    ULONG 	p_object_tag;
} OFS_FILE_INFO;

/************************************************************************
* OFS WRAP API FUNCTION PROTOTYPES
************************************************************************/
FILE* OFS_WRAP_Open(const UBYTE *fname, 
                    BFS_FILE_MODE_SUPPORTED requested_mode);

int OFS_WRAP_Close(FILE *ofs_file_pointer);

int OFS_WRAP_Write(UBYTE *buf, int size, 
                   FILE *ofs_file_pointer);

int OFS_WRAP_Read(UBYTE* buf, int size, 
                  FILE *ofs_file_pointer);

int OFS_WRAP_Seek( FILE *ofs_file_pointer, 
                  ULONG offset, 
                  SEEK_TYPE origin);

int OFS_WRAP_Delete(const UBYTE *fname);

int OFS_WRAP_Rewind(FILE *file_pointer);

int OFS_WRAP_Feof(FILE *ofs_file_pointer);

int OFS_WRAP_Flush(const FILE *ofs_file_pointer);

int OFS_WRAP_Tell(FILE *ofs_file_pointer);

#endif
