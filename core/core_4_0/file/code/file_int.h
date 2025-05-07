/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    File Manager
*  Task/Module Name    :    FILE
*  File Name           :    File.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    File system header file public
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.10  $$Author:   HOWROYDN  $$Date:   Jul 20 2000 15:42:56  $
*
******************************************************************************/

#include "file.h"

#ifndef FILE_INT_HEADER_INC
#define FILE_INT_HEADER_INC

/***********
 * Defines *
 ***********/

/* temp for testing TEST TEST TEST */
#define NO_HANDELS_PER_BLOCK    (10) 
#define FM_NO_DIR_PER_BLOCK     (10) 
#define FM_NO_DIR_ENTRY_NO      (FM_NO_DIR_PER_BLOCK + 1)

#define MAX_RETRYS (5)

/* file open flags */
#define READ        (1)
#define WRITE       (2)
#define CREATE      (4)
#define OPEN_EXC    (8)
/* file atributes */
#define DIRECTORY   (16)
#define FLASH_FILE  (32)

/* markers */
#define FM_END_OF_DIR_LIST  (NULL)
#define REMOVED_FILE_ENTRY  ((void*)0x0001)

/* limit applied to each component of a pathname */
#define MAX_NAME_LENGTH  255    /*  because name_length is a UBYTE */


/***********
 * Structs *
 ***********/

/* directory entry struct */
typedef struct fm_dir_entry_struct
{
    MEMORY_TAG  ram_tag;        /*  pointer to file in ram */
    ULONG       file_length;    /*  File length in Ram */
    ULONG       task_id;        /*  Task Id of task that created file */
    UBYTE       no_of_opens;    /*  The number of times the file is opened */
    MEMORY_TAG  name_tag;       /*  points to memory where filename is held */
    UBYTE       name_length;    /*  Filename length inc extension used for fast search */
    UBYTE       flags;          /*  flags asociated whith the file */
} FM_DIR_ENTRY;

/* directory header struct */
typedef struct
{
    MEMORY_TAG  next_dir_tag;       /* pointer to the next dir */
    MEMORY_TAG  previous_dir_tag;   /* pointer to the prev dir */
    UBYTE       previous_dir_entry; /* referance to the prev dir offset */
} FM_DIR_HEADER;
    
/* The structure as found in ram */
typedef struct
{
    FM_DIR_HEADER   dir_header;
    FM_DIR_ENTRY    dir_entry [FM_NO_DIR_PER_BLOCK];
} FM_DIRECTORY;

/* internal data structure */
typedef struct
{
    MEMORY_TAG  dir_start;          /* The start of the directory Tree */
    MEMORY_TAG  handles_start;      /* the start of the handle tree */
} FILE_INTERNAL;

/* header to handle entrys */
typedef struct
{
    MEMORY_TAG ram_tag;
} HANDLE_HEADER;

/* handle entry */
typedef struct
{
    MEMORY_TAG  file_tag;       /* referance to start of object */
    MEMORY_TAG  dir_tag;        /* referance to directory block */
    ULONG       file_position;  /* position in file */
    ULONG       file_length;    /* length of file */
    UBYTE       flags;          /* file flags */
    UBYTE       dir_entry_no;   /* offset into directory block */
} HANDLE_ENTRY;

/* file handle block structure */
typedef struct
{
    HANDLE_HEADER   handle_header;
    HANDLE_ENTRY    handle_entry    [NO_HANDELS_PER_BLOCK];
} FM_HANDLE;


/***********
 * Protos  *
 ***********/

/************************** FMWrite.c *******************************/
STATUS FileFlashWrite(void *buffer, ULONG size, FM_FILE *file_handle);

/************************** FMOpen.c ********************************/
STATUS validateFileOpen (UBYTE *File_Flags, FM_DIR_ENTRY *dir_entry);
STATUS BuildFileFlags (const UBYTE *file_open_mode, UBYTE *file_flags);

/************************** FMHandle.c ******************************/
STATUS FindFreeFileHandle (FM_FILE *file_handle);
STATUS ReleseFileHandle (FM_FILE *file_handle);
STATUS CreateHandleBlock (MEMORY_TAG *next_handle_tag);
STATUS ReleaseHandleBlock (MEMORY_TAG *handle_tag);
STATUS HandleLock (FM_FILE *handle, HANDLE_ENTRY **file_handle_entry);
STATUS HandleUnlock (FM_FILE *handle);

/************************** FMDir.c *********************************/
STATUS FindFile (const UBYTE *file_name, UBYTE *file_flags, MEMORY_TAG *dir_tag, UBYTE *dir_entry_no);
STATUS CreateDirBlock (MEMORY_TAG *linked_dir_tag, MEMORY_TAG org_dir_tag, UBYTE dir_entry_no);
STATUS RemoveDirBlock (MEMORY_TAG *dir_tag);
STATUS RemoveDirEntry (MEMORY_TAG *dir_tag, UBYTE dir_entry_no);
BOOLEAN ValidSchemeChar (UBYTE source);

/************************** FMClose.c *******************************/
STATUS ScanDirForObj (MEMORY_TAG dir_tag, ULONG task_id);
void CloseObjectEntry (MEMORY_TAG dir_tag, UBYTE dir_entry_no);

/***********
 * Globs   *
 ***********/
extern FILE_INTERNAL g_file_data;

#endif /* FILE_INT_HEADER_INC */

