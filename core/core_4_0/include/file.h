/*****************************************************************************
*  Copyright (c) 1997-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 2.5
*  Task/Module Name    :    FILE MANAGER
*  File Name           :    File.h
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
*  $Revision:   1.4  $$Author:   HOWROYDN  $$Date:   Mar 16 2001 16:26:36  $
*
******************************************************************************/

#ifndef FILE_HEADER_INC
#define FILE_HEADER_INC

#include "cmi_cmm.h"
#include "apiofs.h"

/***********
 * Defines *
 ***********/
/* error return values */
#define ERR_FILE_HANDLE_INVALID     (102)
#define ERR_FILE_EOF                (103)
#define ERR_FILE_FILE_IN_USE        (104)
#define ERR_FILE_PARAMETER          (105)
#define ERR_FILE_NO_WRITE_TO_FLASH  (106)
#define ERR_FILE_INVALID_REQ        (107)
#define ERR_FILE_NOT_FOUND          (108)
#define ERR_FILE_NO_MEMORY          (109)



/***********
 * Structs *
 ***********/

/* external file referance (Handle) */
typedef struct
{
    MEMORY_TAG	ram_tag;    /* location of handle block */
    UBYTE       handle_no;  /* offset in handle block */
} FM_FILE;


/* Various references for seeking within a file */
typedef enum
{
    FM_SEEK_CUR,
    FM_SEEK_END,
    FM_SEEK_SET
}FM_SEEK_MODE;
/***********
 * Protos  *
 ***********/

/************************** FMWrite.c *******************************/
STATUS FMWrite (const void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length);

/************************** FMRead.c *******************************/
STATUS FMRead (void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length);

/************************** FMSeek.c *******************************/
STATUS FMSeek (FM_FILE *file_handle, LONG *offset, int origin);

/************************** FMRemove.c ******************************/
STATUS FMRemove (const UBYTE *file_name);

/************************** FMOpen.c ********************************/
STATUS FMOpen (const UBYTE *file_name, const UBYTE *file_open_mode, ULONG *file_size, FM_FILE *file_handle, UBYTE **p_p_obj_data);

/************************** FMOpen.c ********************************/
STATUS FMGetFileSize(const UBYTE *file_name, ULONG *file_size);

/************************** FMInit.c ********************************/
STATUS FMInit (const FAT *flash_files);
void FMInitFile (void);

/************************** FMClose.c *******************************/
STATUS FMClose (FM_FILE *file_handle);
STATUS FMCloseAll (ULONG task_id);

#endif /* FILE_HEADER_INC */

