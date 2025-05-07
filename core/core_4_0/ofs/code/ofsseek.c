/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Object Filing System
*  Task/Module Name     :    OFS
*  File Name                   :    ofsseek.c
*  Author                       :    Arvind S
*  Originated                   :
*  Description                 :
*                                   :
*
******************************************************************************/

/*ANSI includes */

/*lint -e39 -e830 -e631 -e452 -e547 -e114 -e38 -e18*/

#include <string.h>

/*General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */
#include "hditype.h"

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef SAM_USED
#include "sam.h"
#endif
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "bfs.h"
#include "ffs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "coredbg.h"
#include "xtvtypes.h"
/*Intramodule includes */
#include "httpcevt.h"
#include "ofs_int.h"
#include "ofserr.h"
#include "xtvfsapi.h"

/*lint +e39 +e830 +e631 +e452 +e547 +e114 +e38 +e18*/

/***************************Local Function ***********************************/
static STATUS FFS_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence);
static STATUS FILE_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence);
#ifdef BFS_USED
static STATUS BFS_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence);
#endif /* #if BFS_USED */
#ifdef SAM_USED
static STATUS HDD_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence);
#endif

/*******************************************************************************
 *  Function Name : OfsSeekfsObject
 *  Description   : This function will reposition the read/write offset of the
 *                  open file associated with the file tag "objtag" to the argument
 *                  "poffset" according to the directive "whence". "poffset" can
 *                  denote either a positive or a negative value. The new offset
 *                  reached is returned in "poffset"
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag          : File referenced by the object tag
 *
 *                      OFS_SEEK_MODE whence    : Origin from where the file position
 *                                                has to be set
 *                  IN/OUT:
 *                      MW_LONG64 *poffset      : Allocated pointer with the offset that
 *                                                needs to be set is given as input. Returned
 *                                                with the new offset position reached in
 *                                                the file
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS OfsSeekfsObject(OBJ_TAG object_tag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    STATUS              status      = NOT_OK;
    USHORT              indx        = 0;
    OBJECT_LIST         *object_entry;
    /* validate object tag */
    status = OfsObjTagToIndex(object_tag, &indx);

    if (status == OK)
    {
        object_entry = &g_ofs_data.object_tag_list[indx];

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsSeekfsObject",
            "OfsObjTagToIndex - status - 0x%X indx=%d", status,indx));

        switch (object_entry->scheme)
        {
            case FILE_SCHEME:
            {
                status = FILE_Seek(object_entry, poffset, whence);
            }
            break;
            case FFS_SCHEME:
            {
                status = FFS_Seek(object_entry, poffset, whence);
            }
            break;

#ifdef BFS_USED
            case BFS_SCHEME:
            {
                status = BFS_Seek(object_entry, poffset, whence);
            }
            break;
#endif /* #ifdef BFS_USED */

            case USBFS_SCHEME:
            {
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                status = USBFS_Seek(object_entry, poffset, whence);
#else
                status = FEATURE_NOT_SUPPORTED;
#endif
            }
            break;
#ifdef SAM_USED
            /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
            case HDD_SCHEME:
            {
                status = HDD_Seek(object_entry, poffset, whence);
            }
            break;
#endif
            default:
                status = ERR_OFS_INVALID_SCHEME;
                OfsError(OFS_SCHEME_NOT_SUPPORTED);
            break;
        }
    }
    else
    {
        status = ERR_OFS_OBJ_NOT_FOUND;
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsSeekfsObject", "Error - Wrong Input, status - 0x%X", status));
    }

return status;
}

/*******************************************************************************
 *  Function Name : FFS_Seek
 *  Description   :
 *  Parameters    :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS FFS_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence)
{
    STATUS      status      = NOT_OK;
    LONG        file_size   = 0;
    LONG        tmp_offset  = 0;
    ULONG       FileID      = (object_entry->fileID);

    if(FileID != 0)
    {
        status = (STATUS)COREFFS_GetFileSize(object_entry->fileID, (ULONG*)&file_size);

        if(status == OK)
        {
            switch (whence)
            {
                case OFS_SEEK_SET:      /* Offset is set to the "offset" bytes set in the API */
                    if((poffset->data[0]) <= (LONG)file_size)
                    {
                        object_entry->off_set = (poffset->data[0]);
                    }
                    else
                    {
                        status = (STATUS)ERR_OFS_END_OF_FILE;
                        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                  "OfsSeekfsObject",
                                  "OfsSeekfsObject Failed as offset(%l) is going out of file_size(%u)",
                                  (poffset->data[0]),file_size));
                    }

                break;

                case OFS_SEEK_CURRENT:  /* Offset is set to current location plus "offset" bytes */

                    tmp_offset = object_entry->off_set + (poffset->data[0]);

                    if(tmp_offset <= file_size)
                    {
                        object_entry->off_set = tmp_offset;
                    }
                    else
                    {
                        status = (STATUS)ERR_OFS_END_OF_FILE;
                        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                  "OfsSeekfsObject",
                                  "OfsSeekfsObject Failed as offset(%l) is going out of file_size(%u)",
                                  tmp_offset,file_size));
                    }

                break;

                case OFS_SEEK_END:      /* Offset is set to size of the file plus "offset" bytes */

                    tmp_offset = (LONG)(file_size - (poffset->data[0]));

                    if(tmp_offset >= 0)
                    {
                        object_entry->off_set = tmp_offset;
                    }
                    else
                    {
                        status = (STATUS)ERR_OFS_END_OF_FILE;
                        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                  "OfsSeekfsObject",
                                  "OfsSeekfsObject Failed as offset(%l) is going out of file_size(%u)",
                                  tmp_offset,file_size));
                    }
                break;

                default:

                    status = (STATUS)ERR_OFS_INVALID_PARAMETER;
                    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                              "OfsSeekfsObject",
                              "OfsSeekfsObject Failed as whence=%u is not wrong",whence));
                break;
            }

            if (status == OK)
            {
                poffset->data[0] = tmp_offset;
            }
        }
        else
        {
             OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                       "OfsSeekfsObject",
                       "COREFFS_GetFileSize Failed !!!!"));
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                  "ffs_IsFileOpen",
                  "ffs_IsFileOpen Failed !!!"));
        status = ERR_OFS_OBJ_NOT_FOUND;
    }
    return status;
}


/*******************************************************************************
 *  Function Name : BFS_Seek
 *  Description   :
 *  Parameters    :
 *  Returns       : STATUS
 ******************************************************************************/

#ifdef BFS_USED

static STATUS BFS_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence)
{
    SEEK_TYPE       origin;
    BFS_FILE_INFO   *file_pointer = NULL;
    STATUS          status = OK;

    switch (whence)
    {
        case OFS_SEEK_SET:
            origin = SEEK_FROM_FILE_BEGIN;
            break;

        case OFS_SEEK_CURRENT:
            origin = SEEK_FROM_CURR_OFFSET;
            break;

        case OFS_SEEK_END:
            origin = SEEK_FROM_FILE_END;
            break;

        default:
            status = ERR_OFS_INVALID_PARAMETER;
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                      "OfsSeekfsObject",
                      "OfsSeekfsObject Failed as whence=%u is not wrong",whence));
        break;
    }

    if(status == OK)
    {
        file_pointer = (BFS_FILE_INFO *)object_entry->file_tag.ram_tag;
        status = BFS_API_Seek((BFS_FILE *)file_pointer,
                              (ULONG)poffset->data[0],
                              origin);
        if(status != OK)
        {
            /*BFS_API_Seek will return -1 if it failed; so update the status with proper value*/
            status = Ofs_GetLastBFSErrStatus(object_entry->cache_filename);

            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                      "OfsSeekfsObject",
                      "BFS_API_Seek Failed "));
        }
        else
        {
            poffset->data[0] = file_pointer->offset;
        }
    }
    return status;
}

#endif

#ifdef SAM_USED
/*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
/*******************************************************************************
 *  Function Name : HDD_Seek
 *  Description   :
 *  Parameters    :  [IN] object_entry
 *                          [IN] poffset
 *                           [IN] whence
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS HDD_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence)
{
    SAM_SEEK_MODE    seek_mode = SAM_SEEK_MODE_INVALID;
    XI64             new_offset = {{0,0}};
    STATUS           status = OK;
    SAM_STATUS       hdd_err = SAM_ERROR;

    switch (whence)
    {
        case OFS_SEEK_SET:
            seek_mode = SAM_SEEK_MODE_SET;
            break;

        case OFS_SEEK_CURRENT:
            seek_mode = SAM_SEEK_MODE_CUR;
            break;

        case OFS_SEEK_END:
            seek_mode = SAM_SEEK_MODE_END;
            break;

        default:
            status = ERR_OFS_INVALID_PARAMETER;
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                      "HDD_Seek",
                      "HDD_Seek Failed as whence=%u is wrong",whence));
        break;
    }

    if(status == OK)
    {
        hdd_err = SAM_Seek(object_entry->user_tag,(LONG)object_entry->fileID,
                           (XI64 *)poffset, seek_mode, &new_offset);
        status = Ofs_ConvertHDDtoOFSErr(hdd_err);
        if(status != OK)
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                      "HDD_Seek",
                      "HDD_Seek Failed = %d ",status));
        }
        else
        {
            poffset->data[0] = new_offset.DontUseIt[0];
            poffset->data[1] = new_offset.DontUseIt[1];
            object_entry->off_set = (ULONG)new_offset.DontUseIt[0];
        }
    }                
    return status;
}
#endif

/*******************************************************************************
 *  Function Name : FILE_Seek
 *  Description   : 
 *  Parameters    :  
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS FILE_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence)
{
    FM_SEEK_MODE    origin = FM_SEEK_CUR;
    STATUS          status = OK;
    
    switch (whence)
    {
        case OFS_SEEK_SET:      
            origin = FM_SEEK_SET;
            break;
                
        case OFS_SEEK_CURRENT:      
            origin = FM_SEEK_CUR;
            break;
    
        case OFS_SEEK_END:      
            origin = FM_SEEK_END;
            break;
                
        default:
            status = ERR_OFS_INVALID_PARAMETER;
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                      "FILE_Seek",
                      "FILE_Seek Failed as whence=%u is not wrong",whence));
        break;
    }
    
    if(status == OK)
    {
        status = FMSeek(&(object_entry->file_tag),(LONG *)&poffset->data[0],(int)origin);
        if(status != OK)
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                      "FILE_Seek",
                      "FMSeek Failed = %d ",status));
        }
    }
    return status;
}

