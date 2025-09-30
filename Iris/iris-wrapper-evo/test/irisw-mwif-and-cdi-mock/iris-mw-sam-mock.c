

/*****************************************************************************
 * *  Copyright (c) 2020  : SYNAMEDIA
 * *
 * *  P R O P R I E T A R Y        C O N F I D E N T I A L
 * *
 * *  The copyright of this document is vested in SYNAMEDIA Limited without
 * *  whose prior written permission its contents must not be published,adapted
 * *  or reproduced in any form or disclosed or issued to any third party.
 * ******************************************************************************
 * *
 * *  Task/Module Name    :  dai-mwif-and-cdi-mock
 * *  File Name           :  iris-mw-sam-mock.c
 * *
 * *  Description         : mock Interface for MW SAM module
 * *                      :
 * ******************************************************************************/

#include "sam.h"

/*****************************************************************************
 *  *  Local Definitions
 *   *****************************************************************************/

/*****************************************************************************
 *  *  Local variables
 *   *****************************************************************************/

/*****************************************************************************
 *  *  Local function declarations
 *   *****************************************************************************/

/*****************************************************************************
 *  *  API implementation
 *   *****************************************************************************/


void XI64SetLong(XI64* ptargetf, XLONG high, XULONG low)
{
    ptargetf->DontUseIt[1]    =    high;
    ptargetf->DontUseIt[0]    =    low;
}

void XI64GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
    *phigh    =    ptargetf->DontUseIt[1];
    *plow    =    ptargetf->DontUseIt[0];
}

SAM_STATUS SAM_Open(_in_ XLONG client_id,_in_   XCHAR * samname,_in_  XLONG flags,_out_ XI64 * pfileSize, _out_ XLONG * sam_handle)
{
    return SAM_OK;
}

/*=========================================================================*/

 SAM_STATUS SAM_Close(_in_ XLONG client_id,_in_  XLONG  sam_handle)
{
    return SAM_OK;
}

/*=========================================================================*/

 SAM_STATUS SAM_Read(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * readbuffer, _in_ XLONG length_bytes,_out_ XLONG * bytes_read)
{
    *bytes_read = length_bytes;
    return SAM_OK;
}
/*=========================================================================*/

 SAM_STATUS SAM_Write(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * writebuffer,_in_  XLONG length_bytes,_out_ XLONG * bytes_written)

{
    * bytes_written = length_bytes;
    return SAM_OK;
}

/*=========================================================================*/

 SAM_STATUS SAM_Rename(_in_ XLONG client_id, _in_  XCHAR * old_samname, _in_  XCHAR * new_samname)
{
    return SAM_OK;
}

/*=========================================================================*/

 SAM_STATUS SAM_MkDir(_in_ XLONG client_id,_in_  XCHAR * directory_name)
{
    return SAM_OK;
}
/*=========================================================================*/

SAM_STATUS SAM_RmDir(_in_ XLONG client_id,_in_  XCHAR * directory_name)
{
    return SAM_OK;
}
/*=========================================================================*/

SAM_STATUS SAM_IsDir(_in_ XLONG client_id,_in_   XCHAR * directory_name,_out_  XBOOL * IsDir)
{
    return SAM_OK;
}
/*=========================================================================*/

SAM_STATUS SAM_Seek(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * offset, _in_ SAM_SEEK_MODE seek_mode, _out_ XI64 * new_offset)
{
    return SAM_OK;
}
/*=========================================================================*/
SAM_STATUS SAM_PSeek(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * offset, _in_ SAM_SEEK_MODE seek_mode, _out_ XI64 * new_offset)
{
    return SAM_OK;
}
/*=========================================================================*/

SAM_STATUS SAM_Delete(_in_ XLONG client_id, _in_  XCHAR * samname)
{
    return SAM_OK;
}

SAM_STATUS SAM_DeleteAll(_in_ XLONG client_id)
{
    return SAM_OK;
}

/*=========================================================================*/

SAM_STATUS SAM_GetQuota(_in_ XLONG client_id,_out_  XI64 * quota)
{
    return SAM_OK;
}

/*=========================================================================*/

SAM_STATUS SAM_GetUsedSize(_in_ XLONG client_id,_out_  XI64 * used_size)
{
    return SAM_OK;
}
/*=========================================================================*/

SAM_STATUS SAM_Stat(_in_ XLONG client_id, _in_  XCHAR * samName,_out_ SAMXTVFSFileStatus * fileStat)
{
    return SAM_OK;
}
/*=========================================================================*/

SAM_STATUS SAM_SetSize(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_ XI64 * new_size)
{
    return SAM_OK;
}

XTVFSSTATUS XTVFS_GFirstEx( xtvfsStatusObject *statobj,char *pattern, int  context)
{
    if (statobj)
    {
       strcpy (statobj->path,"iris\\fs\\");
       strcpy (statobj->filename,"stream");
       statobj->ftime = 0x5280;
       statobj->fdate = 0x4A31;
       statobj->fdate = 10497920;
    }
    return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_GNext(xtvfsStatusObject *statobj)
{
    static int next_move = 0;
    XI64 offset = {{0,0}};
    XLONG  tmpHigh = 0;
    XLONG  tmpLow = 0;

    if (statobj)
    {
       strcpy (statobj->path,"iris\\fs\\");
       strcpy (statobj->filename,"stream");
       statobj->ftime = 0x5280;
       statobj->fdate = 0x4A31;
       tmpHigh = (XLONG)(10497920 >> 32);
       tmpLow = (XLONG) (uint32_t)(10497920 & 0xFFFFFFFF);
       XI64SetLong(&offset,tmpHigh,tmpLow);

       statobj->fsize = offset;
    }
    next_move++;
    if (next_move > 10)
    {
        next_move = 0;
        return XTVFS_E_NOENT;
    }
    return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_GDone(xtvfsStatusObject *statobj)
{
    return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_OpenContext(int*    context)
{
    return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_CloseContext(int    context)
{
    return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_IsDir(char*    path, Nboolean*    b_dir)
{
    return XTVFS_SUCCEED;
}

