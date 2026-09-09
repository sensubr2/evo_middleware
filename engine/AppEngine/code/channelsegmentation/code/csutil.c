/*********************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems                *
*                                                                                *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                 *
**********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.          *
* without whose prior written permission its contents must not be published,     *
* adapted or reproduced in any form or disclosed or issued to any third party.   *
******************************************************************************   *
*                                                                                *
*  Project Name             :  AppEngine                                         *
*  Task/Module Name         :  utility function of channel segmentation          *
*  File Name                :  csutil.c                                          *
*  Author                   :  Basavantakumar                                    *
*  Originated               :                                                    *
*                                                                                *
*  Description              :   utility function for  segmentation module        *
*                                                                                *
**********************************************************************************
*                                                                                *
*  Last Modification  (Ref. PVCS for Modification History)                       *
*  -------------------------------------------------------                       * 
*                                                                                *
**********************************************************************************/
/* General Includes */

#include <string.h>
#include <stdio.h>

#include "type.h"
#include "device.h"

/* Xtv Include */
#include "xtv1_037.h"
/* Core Include */
#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h" 

/* Engine Include */
#include "appbase.h"
#include "mhcclient.h"
#include "caservicemapping.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csutil.h"
/* For Logger */
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CHANNELSEGMENTATION_DBG(params)
#else
    #define EPGE_DBG(params) //printf params; printf("\n")
#endif

/********************* static functions ******************************/


/******************AppEngine module internal interfaces **********************/

BOOLEAN CSUTIL_HasBytes(_in_ ULONG data_size, _in_ ULONG offset, _in_ ULONG bytes_needed)
{
    if (bytes_needed > data_size)
    {
        return FALSE;
    }

    return (offset <= (data_size - bytes_needed));
}

STATUS CSUTIL_GetProfileFileData(_out_ UBYTE **binary_data, _out_ ULONG *ffs_data_size)
{
    STATUS status = NOT_OK;
    UBYTE file_path[CS_MAX_FILE_PATH_SIZE] = {0};

    if ((NULL == binary_data) || (NULL == ffs_data_size))
    {
        EPGE_DBG(("CSUTIL_GetProfileFileData: invalid output parameter"));
        return NOT_OK;
    }

    CSUTIL_CreateFileStoragePath(STORAGE_FILE_SYSTEM_RAM, (UBYTE *)PROFILE_BINARY_FILE, file_path);
    status = CSUTIL_GetFileData(file_path, binary_data, ffs_data_size);

    return status;
}

STATUS CSUTIL_GetCampaignFileDataFromRAM(_out_ UBYTE **binary_data, _out_ ULONG *ffs_data_size)
{
    STATUS status = NOT_OK;
    UBYTE file_path[CS_MAX_FILE_PATH_SIZE] = {0};

    if ((NULL == binary_data) || (NULL == ffs_data_size))
    {
        EPGE_DBG(("CSUTIL_GetCampaignFileDataFromRAM: invalid output parameter"));
        return NOT_OK;
    }

    CSUTIL_CreateFileStoragePath(STORAGE_FILE_SYSTEM_RAM, (UBYTE *)CAMPAIGN_BINARY_FILE, file_path);
    status = CSUTIL_GetFileData(file_path, binary_data, ffs_data_size);
    return status;
}

STATUS CSUTIL_GetCampaignFileData(_out_ UBYTE **binary_data, _out_ ULONG *ffs_data_size)
{
    STATUS status = NOT_OK;
    UBYTE file_path[CS_MAX_FILE_PATH_SIZE] = {0};

    if ((NULL == binary_data) || (NULL == ffs_data_size))
    {
        EPGE_DBG(("CSUTIL_GetCampaignFileData: invalid output parameter"));
        return NOT_OK;
    }

    CSUTIL_CreateFileStoragePath(STORAGE_FILE_SYSTEM_FFS, (UBYTE *)CAMPAIGN_BINARY_FILE, file_path);
    status = CSUTIL_GetFileData(file_path, binary_data, ffs_data_size);

    return status;
}

void CSUTIL_CreateFileStoragePath(_in_ STORAGE_FILE_SYSTEM_TYPE storage_type, 
    _in_ UBYTE *file_name, _out_ UBYTE * src_file_path)
{
    EPGE_ENTRY_DBG(("CSUTIL_CreateFileStoragePath"));
	
    if ((NULL == file_name) || (NULL == src_file_path))
    {
        EPGE_DBG(("CSUTIL_CreateFileStoragePath: invalid input"));
        return;
    }

    EPGE_DBG(("CSUTIL_CreateFileStoragePath storage_type = %d, file_name = %s",
        storage_type, file_name));
    if(storage_type == STORAGE_FILE_SYSTEM_RAM)
    {
#ifdef FEATURE_TMPFS_SUPPORT
        snprintf((char *)src_file_path, CS_MAX_FILE_PATH_SIZE, "%s%s%s",
            APPENG_MHC_TMPFS_SCHEMA, APPENG_MHC_DEFAULT_TMPFS_PATH, file_name);
#endif /* FEATURE_TMPFS_SUPPORT */
    }
    else if(storage_type == STORAGE_FILE_SYSTEM_FFS)
    {
        snprintf((char *)src_file_path, CS_MAX_FILE_PATH_SIZE, "%s%s", CA_FFS_SCHEMA, file_name);
    }
    else
    {
        EPGE_DBG(("CSUTIL_CreateFileStoragePath: unsupported storage type = %d", storage_type));
    }
    EPGE_DBG(("CSUTIL_CreateFileStoragePath: src_file_path = %s",src_file_path));
    EPGE_ENTRY_DBG(("CSUTIL_CreateFileStoragePath"));
}

STATUS CSUTIL_GetFileData(_in_ UBYTE *file_path, _out_ UBYTE **file_data,
    _out_ ULONG *file_data_size)
{
    STATUS    status = NOT_OK;
    STATUS    close_status = OK;
    ULONG     objtag = 0;
    ULONG     file_size = 0;

    EPGE_ENTRY_DBG(("CSUTIL_GetFileData"));

    if ((NULL == file_path) || (NULL == file_data) || (NULL == file_data_size))
    {
        EPGE_DBG(("CSUTIL_GetFileData: invalid input parameter"));
        return NOT_OK;
    }

    *file_data = NULL;
    *file_data_size = 0;

    status = APPBASE_OFSOpen(file_path, &objtag, &file_size, (UBYTE*)"r");
    if ((OK == status) && (file_size > 0))
    {
        status = APPBASE_Malloc(file_size, (void **)file_data);
        if (OK == status)
        {
            *file_data_size = file_size;
            status = APPBASE_OFSRead(objtag, *file_data, &file_size);
            EPGE_DBG(("CSUTIL_GetFileData APPBASE_OFSRead  status =%d",status));
#ifdef CS_DBUG_PRINT
/* Debugging purpose only */
                if ((0 == strcmp("linuxfs:/tmp/ram/owr/campaign-binary.dat", (const UBYTE *)file_path)) | 
                    (0 == strcmp("linuxfs:/tmp/ram/owr/profile-binary.dat",(const UBYTE *)file_path)) |
                    (0 == strcmp("ffs://profile-binary.dat", (const UBYTE *)file_path)) |
                    (0 == strcmp("ffs://campaign-binary.dat", (const UBYTE *)file_path)))
                {
                    int i = 0;
                    printf("printing %s binary data\n",file_path);
                    for (i = 0; i < file_size; i++) {
                        printf("%02x ", (*file_data)[i]);
                    }
                    printf("\n");
                }
#endif /* PRINT_BINARY_DATA */
        }
        else
        {
            EPGE_DBG(("CSUTIL_GetFileData  APPBASE_Malloc Failed size[%u]",file_size));
        }
        close_status = APPBASE_OFSClose(objtag);
        EPGE_DBG(("CSUTIL_GetFileData: APPBASE_OFSClose status[%d] file_size is %d",close_status,file_size));
        if ((OK == status) && (OK != close_status))
        {
            status = close_status;
        }
        if ((OK != status) && (NULL != *file_data))
        {
            APPBASE_Free((void **)file_data);
            *file_data_size = 0;
        }
    }
    else if (OK == status)
    {
        EPGE_DBG(("CSUTIL_GetFileData: empty file"));
        status = NOT_OK;
    }

    EPGE_DBG(("CSUTIL_GetFileData: status = %d",status));
    EPGE_EXIT_DBG(("CSUTIL_GetFileData"));
    return status;
}

