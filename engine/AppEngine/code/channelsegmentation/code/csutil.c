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

STATUS CSUTIL_GetCampaignFileHeader(_out_ UBYTE *header,
    _in_ ULONG header_capacity, _out_ ULONG *file_data_size)
{
    return CSUTIL_ReadFileHeader((const UBYTE *)CS_CAMPAIGN_FFS_PATH,
        header, header_capacity, file_data_size);
}

STATUS CSUTIL_ReadFileHeader(_in_ const UBYTE *file_path, _out_ UBYTE *header,
    _in_ ULONG header_capacity, _out_ ULONG *file_data_size)
{
    STATUS status = NOT_OK;
    STATUS close_status = OK;
    ULONG objtag = 0;
    ULONG file_size = 0;
    ULONG expected_read_size = 0;
    ULONG bytes_read = 0;

    if (NULL != file_data_size)
    {
        *file_data_size = 0;
    }
    if ((NULL != header) && (header_capacity > 0))
    {
        memset(header, 0, header_capacity);
    }
    if ((NULL == file_path) || (NULL == header) || (header_capacity == 0) || (NULL == file_data_size))
    {
        EPGE_ERROR_DBG(("CSUTIL_ReadFileHeader: invalid input parameter"));
        return NOT_OK;
    }

    status = APPBASE_OFSOpen(file_path, &objtag, &file_size, (UBYTE *)"r");
    if (OK == status)
    {
        if (file_size == 0)
        {
            EPGE_ERROR_DBG(("CSUTIL_ReadFileHeader: empty file"));
            status = NOT_OK;
        }
        else
        {
            expected_read_size = file_size < header_capacity ? file_size : header_capacity;
            bytes_read = expected_read_size;
            status = APPBASE_OFSRead(objtag, header, &bytes_read);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("CSUTIL_ReadFileHeader: read failed, status[%d]", status));
            }
            else if (bytes_read != expected_read_size)
            {
                EPGE_ERROR_DBG(("CSUTIL_ReadFileHeader: read size mismatch, expected[%lu] actual[%lu]",
                    (unsigned long)expected_read_size, (unsigned long)bytes_read));
                status = NOT_OK;
            }
        }
        close_status = APPBASE_OFSClose(objtag);
        if (OK != close_status)
        {
            EPGE_ERROR_DBG(("CSUTIL_ReadFileHeader: close failed, status[%d]", close_status));
            if (OK == status)
            {
                status = close_status;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("CSUTIL_ReadFileHeader: open failed, status[%d]", status));
    }

    if (OK == status)
    {
        *file_data_size = file_size;
    }
    else
    {
        memset(header, 0, header_capacity);
    }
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

STATUS CSUTIL_GetFileData(_in_ const UBYTE *file_path, _out_ UBYTE **file_data,
    _out_ ULONG *file_data_size)
{
    STATUS    status = NOT_OK;
    STATUS    close_status = OK;
    ULONG     objtag = 0;
    ULONG     file_size = 0;
    ULONG     bytes_read = 0;

    EPGE_ENTRY_DBG(("CSUTIL_GetFileData"));

    if (NULL != file_data)
    {
        *file_data = NULL;
    }
    if (NULL != file_data_size)
    {
        *file_data_size = 0;
    }

    if ((NULL == file_path) || (NULL == file_data) || (NULL == file_data_size))
    {
        EPGE_ERROR_DBG(("CSUTIL_GetFileData: invalid input parameter"));
        return NOT_OK;
    }

    status = APPBASE_OFSOpen(file_path, &objtag, &file_size, (UBYTE*)"r");
    if (OK == status)
    {
        if (file_size == 0)
        {
            EPGE_ERROR_DBG(("CSUTIL_GetFileData: empty file"));
            status = NOT_OK;
        }
        else
        {
            status = APPBASE_Malloc(file_size, (void **)file_data);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("CSUTIL_GetFileData: allocation failed, size[%lu]", (unsigned long)file_size));
            }
            else
            {
                bytes_read = file_size;
                status = APPBASE_OFSRead(objtag, *file_data, &bytes_read);
                if (OK != status)
                {
                    EPGE_ERROR_DBG(("CSUTIL_GetFileData: read failed, status[%d]", status));
                }
                else if (bytes_read != file_size)
                {
                    EPGE_ERROR_DBG(("CSUTIL_GetFileData: read size mismatch, expected[%lu] actual[%lu]",
                        (unsigned long)file_size, (unsigned long)bytes_read));
                    status = NOT_OK;
                }
            }
        }
#ifdef CS_DBUG_PRINT
/* Debugging purpose only */
        if ((OK == status) &&
            ((0 == strcmp("linuxfs:/tmp/ram/owr/campaign-binary.dat", (const UBYTE *)file_path)) |
            (0 == strcmp("linuxfs:/tmp/ram/owr/profile-binary.dat",(const UBYTE *)file_path)) |
            (0 == strcmp("ffs://profile-binary.dat", (const UBYTE *)file_path)) |
            (0 == strcmp("ffs://campaign-binary.dat", (const UBYTE *)file_path))))
        {
            int i = 0;
            printf("printing %s binary data\n",file_path);
            for (i = 0; i < file_size; i++) {
                printf("%02x ", (*file_data)[i]);
            }
            printf("\n");
        }
#endif /* PRINT_BINARY_DATA */
        close_status = APPBASE_OFSClose(objtag);
        EPGE_DBG(("CSUTIL_GetFileData: APPBASE_OFSClose status[%d] file_size is %d",close_status,file_size));
        if (OK != close_status)
        {
            EPGE_ERROR_DBG(("CSUTIL_GetFileData: close failed, status[%d]", close_status));
        }
        if ((OK == status) && (OK != close_status))
        {
            status = close_status;
        }
        if (OK == status)
        {
            *file_data_size = bytes_read;
        }
        else if (NULL != *file_data)
        {
            APPBASE_Free((void **)file_data);
        }
    }

    EPGE_DBG(("CSUTIL_GetFileData: status = %d",status));
    EPGE_EXIT_DBG(("CSUTIL_GetFileData"));
    return status;
}
