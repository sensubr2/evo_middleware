/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module              *
*  File Name           :  senvramservices.c                                   *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of HP NVRAM persistent store module  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <stdio.h>
#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"

#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "senvramservices.h"
#include "selog.h"

#define SE_NVRAM_VERSION_SZ                        ((SE_NVRAM_BYTE * 2))

#define SE_NVRAM_ENABLE_MODE_SZ                    ((SE_NVRAM_BYTE * 3) +   \
                                                    (SE_NVRAM_SHORT * 1))

#define SE_NVRAM_CHANNEL_CHANGE_TABLE_HEADER_SZ    ((SE_NVRAM_BYTE)     +    \
                                                    (SE_NVRAM_SHORT)    +   \
                                                    (SE_NVRAM_BYTE * 2)   +  \
                                                    (SE_NVRAM_LONG))

#define SE_NVRAM_TABLE_CHANNEL_CHANGE_SZ            ((SE_NVRAM_BYTE*2)  +       \
                                                    (SE_NVRAM_SHORT*4)  +       \
                                                    (SE_NVRAM_BYTE*1)   +       \
                                                    (SE_NVRAM_SHORT*3)  +       \
                                                    (SE_NVRAM_LONG))

#define SE_DEFAULT_HEADER_SZ                        ((SE_NVRAM_BYTE) + \
                                                    (SE_NVRAM_BYTE) + \
                                                    (SE_NVRAM_BYTE) + \
                                                    (2 * SE_NVRAM_SHORT ) )

/* Size of the biggest item of all SE_NVRAM_ITEM_ID's */
#define SE_NVRAM_MAX_ITEM_SZ                        (SE_NVRAM_TABLE_CHANNEL_CHANGE_SZ)

/* This is default NVRAM version when NVRAM is cleared.
   Considered as an not valid NVRAM version. */
#define SE_DEFAULT_NVRAM_RESET_VERSION              (0)

/* This macro checks and returns whether SE Nvram version has changed */
#define SE_IS_DATA_VERSION_CHANGED(update_version)   ((update_version != SE_NVRAM_UPDATE_VERSION) ? TRUE : FALSE)

typedef enum _SE_NV_MAP_EVENT
{
    SE_MAP_EVENT_NONE                     = (0x00000000),
    SE_MAP_EVENT_ITEM_CHANGED             = (0x00000001),
    SE_MAP_EVENT_NEW_MEMBER_ADDITION      = (0x00000002),
    SE_MAP_EVENT_DELETE_STRUCTURE         = (0x00000004),
    SE_MAP_EVENT_MAX                      = (0x00000008)
} SE_NV_MAP_EVENT;

typedef struct _SE_TABLE_INFO_T_
{
    SEUSHORT hoffset;       /* nvram offset for storage of header*/
    SEUSHORT doffset;       /* nvram offset for storage of data*/
} SE_TABLE_INFO_T;

/* structure for current nvram mapper information */
typedef struct _SE_GENERIC_MAPPER_INFO
{
    UBYTE *old_nvram_area;
    UBYTE *new_nvram_area;
    USHORT old_offset;
    USHORT new_offset;
    USHORT old_nvram_size;
    USHORT new_nvram_size;
} SE_GENERIC_MAPPER_INFO;

_PRIVATE_ SE_GENERIC_MAPPER_INFO *f_se_nv_mapper_info = NULL;

_PRIVATE_ SEUSHORT f_nvram_size = 0;

_PRIVATE_ SEULONG *f_nvram_handle = NULL;

SE_NVRAM_ITEM_DESCR f_se_nvram_description[] =
{
    { SE_NV_VERSION,                        SE_NVRAM_VERSION_SZ,                        0},
    { SE_NV_ENABLE_MODE,                    SE_NVRAM_ENABLE_MODE_SZ,                    0},
    { SE_NV_CHANNEL_CHANGE_TABLE_HEADER,    SE_NVRAM_CHANNEL_CHANGE_TABLE_HEADER_SZ,    0},
    { SE_NV_TABLE_CHANNEL_CHANGE,           SE_NVRAM_TABLE_CHANNEL_CHANGE_SZ,           0},
};

_PRIVATE_ SE_TABLE_INFO_T  f_se_nv_map_table[SE_NV_MAX_ITEM];

/********************************* Private function declaration *********************************/

_PRIVATE_ SESTATUS
     SENvramActionDo (BYTE *data, SE_NVRAM_ITEM_ID id, SEUSHORT nvram_index, SE_NVRAM_ACTION action);

_PRIVATE_ SESTATUS
     SE_InitaliseAndGetLength(SEUSHORT *size);

_PRIVATE_ STATUS
    VersionToBuffer (BYTE *data, SE_NVRAM_VERSION *version);

_PRIVATE_ STATUS
    BufferToVersion (BYTE *data, SE_NVRAM_VERSION *version);

_PRIVATE_ STATUS
    BufferToEnableMode (BYTE *data, SE_NVRAM_ENABLE_MODE *mode);

_PRIVATE_ STATUS
    EnableModeToBuffer (BYTE *data, SE_NVRAM_ENABLE_MODE *mode);

_PRIVATE_ STATUS 
    BufferToTableEntry(BYTE *data, TABLE_CHANNEL_CHANGE* table_entry);

_PRIVATE_ STATUS 
    TableEntryToBuffer(BYTE *data, TABLE_CHANNEL_CHANGE* table_entry);

_PRIVATE_ STATUS 
    HeaderToBuffer(BYTE *data, CHANNEL_CHANGE_TABLE_HEADER *header);

_PRIVATE_ STATUS 
    BufferToHeader(BYTE *data, CHANNEL_CHANGE_TABLE_HEADER *header);

_PRIVATE_ UBYTE SE_CheckSum(const void *data, SEUSHORT len);

_PRIVATE_ STATUS CreateHeaderByItemID(SE_NVRAM_ITEM_ID item_id, _in_ SE_TABLE_HEADER_T *hdr);

_PRIVATE_ void TableHeaderToBuffer(BYTE *data, SE_TABLE_HEADER_T *nv_header);

_PRIVATE_ STATUS BufferToTableHeader(BYTE *data, SE_TABLE_HEADER_T *header);

_PRIVATE_ STATUS GetSETlvVersionInfo(UBYTE *data, SE_BOOLEAN *se_valid_version);

_PRIVATE_ STATUS SEValidateVersionInfo(UBYTE *data);

_PRIVATE_ void SECompareStructSchema(SE_TABLE_HEADER_T *nv_hdr, SE_NV_MAP_EVENT *map_event);

_PRIVATE_ STATUS SEComapareAndDoNvramMapping(void);

/********************************* public function definition *********************************/

_PUBLIC_ SESTATUS
     SENVRAMOpen(_out_ ULONG* file_id)
     {
        SESTATUS  se_status = SESTATUS_ERROR;
        STATUS    status = ERROR;

        SE_INFO_DBG(("SE :: SENVRAMOpen enter file_id %u", file_id));
        if (f_nvram_handle == NULL)
        {
            SE_InitaliseAndGetLength(&f_nvram_size);
            status = APIRequestNVRAM(SE_AREA_NVRAM, f_nvram_size);
            SE_INFO_DBG(("[CORE call] APIRequestNVRAM called for Size= %u & %d", 
                f_nvram_size, status));
            
            if (status == OK)
            {
                f_nvram_handle = (SEULONG*)&f_nvram_size;
            }
        }

        if ((f_nvram_handle != NULL) && (NULL != file_id))
        {
            se_status = SESTATUS_OK;
            *file_id = (ULONG)f_nvram_handle;
        }
        
        SE_INFO_DBG(("SE :: SENVRAMOpen Exit se_status %d", se_status));
        return se_status;
     }

_PUBLIC_ SESTATUS 
     SENVRAM_GetVersion(_in_ ULONG file_id, _out_ SE_NVRAM_VERSION *version)
     {
         SESTATUS  se_status = SESTATUS_ERROR;
         BYTE   data[SE_NVRAM_VERSION_SZ];
         
         SE_INFO_DBG(("SE :: SENVRAM_GetVersion"));
         if((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (NULL != version))
         {
            se_status = SENvramActionDo(data, SE_NV_VERSION, 0, SE_NV_GET);
            if(se_status == SESTATUS_OK)
            {
                BufferToVersion(data, version);
            }
         }
         SE_INFO_DBG(("SE :: SENVRAM_GetVersion Exit se_status %d", se_status));
         return se_status;
     }

_PUBLIC_ SESTATUS 
     SENVRAM_PutVersion(_in_ ULONG file_id, _in_ SE_NVRAM_VERSION *version)
     {
         SESTATUS  se_status = SESTATUS_ERROR;
         BYTE   data[SE_NVRAM_VERSION_SZ];
         
         SE_INFO_DBG(("SE :: SENVRAM_PutVersion"));
         if((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (NULL != version))
         {
            VersionToBuffer(data, version);
            se_status = SENvramActionDo(data, SE_NV_VERSION, 0, SE_NV_PUT);
         }
         SE_INFO_DBG(("SE :: SENVRAM_PutVersion Exit se_status %d", se_status));
         return se_status;
     }

_PUBLIC_ SESTATUS 
     SENVRAM_GetSEEnableMode(_in_ SEULONG file_id, _out_ SE_NVRAM_ENABLE_MODE *mode)
     {
         SESTATUS  se_status = SESTATUS_ERROR;
         BYTE   data[SE_NVRAM_ENABLE_MODE_SZ];

         SE_INFO_DBG(("SE :: SENVRAM_GetSEEnableMode"));
         if((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (NULL != mode))
         {
            se_status = SENvramActionDo(data, SE_NV_ENABLE_MODE, 0, SE_NV_GET);
            if(se_status == SESTATUS_OK)
            {
                BufferToEnableMode(data, mode);
            }
         }
         
         SE_INFO_DBG(("SE :: SENVRAM_GetSEEnableMode Exit se_status %d", se_status));
         return se_status;
     }

_PUBLIC_ SESTATUS 
     SENVRAM_PutSEEnableMode(_in_ SEULONG file_id, _in_ SE_NVRAM_ENABLE_MODE *mode)
     {
         SESTATUS  se_status = SESTATUS_ERROR;
         BYTE   data[SE_NVRAM_ENABLE_MODE_SZ];
         
         SE_INFO_DBG(("SE :: SENVRAM_PutSEEnableMode"));
         if((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (NULL != mode))
         {
            EnableModeToBuffer(data, mode);
            se_status = SENvramActionDo(data, SE_NV_ENABLE_MODE, 0, SE_NV_PUT);
         }

         SE_INFO_DBG(("SE :: SENVRAM_PutSEEnableMode Exit se_status %d", se_status));
         return se_status;
     }

_PUBLIC_ SESTATUS 
    SENVRAM_GetChannelChangeTable (_in_ ULONG file_id, _in_ SEUSHORT nvram_index, _out_ TABLE_CHANNEL_CHANGE* table_entry)
    {
        SESTATUS    status          = SESTATUS_ERROR;
        BYTE        data[SE_NVRAM_TABLE_CHANNEL_CHANGE_SZ];

        SE_INFO_DBG(("SE :: SENVRAM_GetChannelChangeTable"));
        if((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (table_entry != NULL))
        {
            status = SENvramActionDo(data, SE_NV_TABLE_CHANNEL_CHANGE, nvram_index, SE_NV_GET);
            if (status == OK)
            {
                status = BufferToTableEntry(data, table_entry);
            }
        }

        SE_INFO_DBG(("SE :: SENVRAM_GetChannelChangeTable Exit status %d", status));
        return status;
    }

_PUBLIC_ SESTATUS 
     SENVRAM_PutChannelChangeTable(_in_ ULONG file_id, _in_ SEUSHORT nvram_index, _out_ TABLE_CHANNEL_CHANGE* table_entry)
     {
        SESTATUS  se_status = SESTATUS_ERROR;
        BYTE   data[SE_NVRAM_TABLE_CHANNEL_CHANGE_SZ];

        SE_INFO_DBG(("SE :: SENVRAM_PutChannelChangeTable"));
        if ((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (table_entry != NULL))
        {
            TableEntryToBuffer(data, table_entry);
            se_status = SENvramActionDo (data, SE_NV_TABLE_CHANNEL_CHANGE, nvram_index, SE_NV_PUT);
        }
        
        SE_INFO_DBG(("SE :: SENVRAM_PutChannelChangeTable Exit se_status %d", se_status));
        return se_status;
     }

_PUBLIC_ SESTATUS 
     SENVRAM_PutChannelChangeHeader(_in_ ULONG file_id, _in_ CHANNEL_CHANGE_TABLE_HEADER *header)
     {
        SESTATUS    se_status = SESTATUS_ERROR;
        BYTE        data[SE_NVRAM_CHANNEL_CHANGE_TABLE_HEADER_SZ];

        SE_INFO_DBG(("SE :: SENVRAM_PutChannelChangeHeader"));
        if ((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (header != NULL))
        {
            HeaderToBuffer (data, header);
            se_status = SENvramActionDo (data, SE_NV_CHANNEL_CHANGE_TABLE_HEADER, 0, SE_NV_PUT);
        }
        
        SE_INFO_DBG(("SE :: SENVRAM_PutChannelChangeHeader Exit se_status %d", se_status));
        return se_status;
     }

_PUBLIC_ SESTATUS 
     SENVRAM_GetChannelChangeHeader(_in_ ULONG file_id, _in_ CHANNEL_CHANGE_TABLE_HEADER *header)
     {
        SESTATUS    se_status = SESTATUS_ERROR;
        BYTE        data[SE_NVRAM_CHANNEL_CHANGE_TABLE_HEADER_SZ];

        SE_INFO_DBG(("SE :: SENVRAM_GetChannelChangeHeader"));
        if ((f_nvram_handle != NULL) && (file_id == (ULONG)f_nvram_handle) && (header != NULL))
        {
            se_status = SENvramActionDo (data, SE_NV_CHANNEL_CHANGE_TABLE_HEADER, 0, SE_NV_GET);
            if(se_status == SESTATUS_OK)
            {
                BufferToHeader (data, header);
            }
        }

        SE_INFO_DBG(("SE :: SENVRAM_GetChannelChangeHeader Exit se_status %d", se_status));
        return se_status;
     }

_PUBLIC_ SESTATUS
     SENVRAMGetSize(_out_ SEUSHORT *se_nv_size)
     {
        SESTATUS  se_status = SESTATUS_ERROR;

        se_status = APIGetNVRAMSize(SE_AREA_NVRAM, se_nv_size);
        
        SE_INFO_DBG(("SE :: SENVRAMGetSize Exit se_nv_size =%d & se_status %d", *se_nv_size, se_status));
        return se_status;
     }

_PUBLIC_ SESTATUS
     SENVRAMGetCorruptionStatus(_out_ SE_BOOLEAN *nvm_corruption_status)
     {
        SESTATUS  se_status = SESTATUS_ERROR;

        se_status = APIGetNvmManagerCorruptionStatus(SE_AREA_NVRAM, nvm_corruption_status);

        SE_INFO_DBG(("SE :: SENVRAMGetCorruptionStatus Exit nvm_corruption_status =%d & se_status %d", 
            *nvm_corruption_status, se_status));
        return se_status;
     }

_PUBLIC_ SESTATUS
     SENVRAMCompleteSENvramBootupProcess(SE_BOOLEAN nvm_corruption_status)
     {
        SESTATUS  se_status = SESTATUS_ERROR;

        /* Reset NVM Manager corruption status if corruption has happened */
        if (nvm_corruption_status)
        {
            se_status = APIResetNvmManagerCorruptionStatus(SE_AREA_NVRAM);
            SE_INFO_DBG(("SENVRAMCompleteSENvramBootupProcess se_status=[%d]", se_status));
        }

        return se_status;
     }

_PUBLIC_ void SENVRAM_InitTableInfo(void)
{
    UBYTE tag = 0;
    SEUSHORT nv_offset = 0;

    SE_INFO_DBG(("SENVRAM_InitTableInfo called"));

    /* Creating map table from client descriptor */
    for (tag = 0; tag < SE_NV_MAX_ITEM ; tag++)
    {
        if (f_se_nvram_description[tag].num_elements)
        {
            f_se_nv_map_table[tag].hoffset = nv_offset;
            SE_INFO_DBG(("SENVRAM_InitTableInfo called"));
            nv_offset += SE_DEFAULT_HEADER_SZ;
            f_se_nv_map_table[tag].doffset = nv_offset;
            nv_offset += (f_se_nvram_description[tag].size * f_se_nvram_description[tag].num_elements);         
        }
    }
}

_PUBLIC_ STATUS SENVRAM_InitNvRamWithDefaultHeaderData(void)
{
    STATUS status = SESTATUS_OK;
    UBYTE ch = 0;
    BYTE hdr_buff[SE_DEFAULT_HEADER_SZ] = {0};
    SEUSHORT offset = 0;
    SEUSHORT total_elements = SE_NVM_NELEMENTS(f_se_nvram_description);
    SE_NVRAM_ITEM_ID item_idx= 0;
    SE_TABLE_HEADER_T nv_hdr = {0};

    for (item_idx = 0; item_idx < total_elements; item_idx++)
    {
        status = CreateHeaderByItemID(item_idx, &nv_hdr);
        if (SESTATUS_OK == status)
        {
            /*Header and data will be written two seperate calls because
            NVram Write mechanism itself take care create checksum and write */
            TableHeaderToBuffer(hdr_buff, &nv_hdr);

            offset = f_se_nv_map_table[item_idx].hoffset;

            SE_SET_INUSE(&ch, 0);
            status = APIWriteNVRAM(SE_AREA_NVRAM, offset, 1, &ch);

            /*  Now write the data */
            status |= APIWriteNVRAM(SE_AREA_NVRAM, offset+1, nv_hdr.hsize-1,
                (void *)(((BYTE *)hdr_buff)+1));

            if (OK == status)
            {
                /*  Now, rewrite the inuse and checksum byte */
                SE_SET_INUSE(&ch, 1);
                SE_SET_CHECKSUM (&ch, SE_CheckSum (hdr_buff, nv_hdr.hsize));
                
                status = APIWriteNVRAM(SE_AREA_NVRAM, offset, 1, &ch);
                SE_INFO_DBG(("APIWriteNVRAM  called status=[%d]", status));
            }
            else
            {
                SE_ERROR_DBG(("InitializeNVRAMWithDefaultData Error writing NVRAM"));
            }
        }
    }

    SE_INFO_DBG(("SENVRAM_InitNvRamWithDefaultHeaderData exit :status [%d] ", status));
    return status;
}

/******************************************************************************
 *  Function Name : SENVRAM_CheckNVRAMInstance
 *****************************************************************************/
 /*!
 *  \brief          This function will check the current NVRAM instance can be used or
 *                  there is mapper to run before it.
 *
 *          Step1:  Read the current instance of NVRAM.
 *          Step2:  "SE_NV_VERSION" is to be valid before reading it.
 *          Step3:  Read & Check if the version is changed or not.
 *          Step4:  If version not changed then proceed for further initalisation.
 *          Step5:  if version changed, Run the mapper.
 *          Step6:  Write the new strucure into NVRAM.
 *  \return         STATUS.
 *
 *****************************************************************************/
_PUBLIC_ STATUS SENVRAM_CheckNVRAMInstance(SEUSHORT se_nv_size, SE_BOOLEAN *se_valid_version)
{
    STATUS  sestatus                        = SESTATUS_ERROR;
    STATUS  status                          = ERROR;
    UBYTE   loop                            = TRUE;
    UBYTE   *data                           = NULL;

    SE_INFO_DBG(("SENVRAM_CheckNVRAMInstance called "));

    do
    {
        data = (UBYTE *)SEHPAPI_Malloc((size_t)se_nv_size);
        if (data != NULL)
        {
            memset((void *)data, 0x00, (size_t)se_nv_size);

            status = APIReadNVRAM(SE_AREA_NVRAM, 0, se_nv_size, (void *)data);

            if (SESTATUS_OK != status)
            {
                SEHPAPI_Free(data);
                break;
            }

            sestatus = SEValidateVersionInfo(data);
            if (sestatus == SESTATUS_OK)
            {
                sestatus = GetSETlvVersionInfo(data, se_valid_version);
            }
            else
            {
                SE_ERROR_DBG(("SENVRAM_CheckNVRAMInstance()-> SE_NV_VERSION validation failed"));
            }

            SEHPAPI_Free(data);
        }
        else
        {
            SE_ERROR_DBG(("SENVRAM_CheckNVRAMInstance()-> SEHPAPI_Malloc fails"));
        }
    } while(loop == FALSE);

    SE_INFO_DBG(("SENVRAM_CheckNVRAMInstance exit :status [%d] ", sestatus));
    return sestatus;
}

_PUBLIC_ SEUSHORT SENVRAMValidateNvRamArea(void)
{
    STATUS status = SESTATUS_ERROR;
    SEUSHORT se_nv_code_size = 0;
    BYTE hdr_buff[SE_DEFAULT_HEADER_SZ] = {0};
    SE_NVRAM_VERSION version = {0};

    /* Calculate the NVRAM size required from config */
    SE_InitaliseAndGetLength(&se_nv_code_size);
    status = APIRequestNVRAM(SE_AREA_NVRAM, se_nv_code_size);
    SE_INFO_DBG(("SENVRAMValidateNvRamArea APIRequestNVRAM status [%d] size [%d]",
        status, se_nv_code_size));

    /* Check for Header corruption on version */
    if (SESTATUS_OK == status)
    {
        status  = APIReadNVRAM(SE_AREA_NVRAM, 0, SE_DEFAULT_HEADER_SZ, (void *)hdr_buff);
        /* validate the header for Nvram Item "SE_NV_VERSION" */
        if ((SESTATUS_OK == status) && SE_IS_CHECKSUM_VALID(hdr_buff, SE_DEFAULT_HEADER_SZ))
        {
            status  = APIReadNVRAM(SE_AREA_NVRAM, SE_DEFAULT_HEADER_SZ, SE_NVRAM_VERSION_SZ, (void *)hdr_buff);
            /* validate the data for Nvram Item "SE_NV_VERSION" */
            if ((SESTATUS_OK == status) && SE_IS_CHECKSUM_VALID(hdr_buff, SE_NVRAM_VERSION_SZ))
            {
                status = BufferToVersion(hdr_buff, &version);
                SE_INFO_DBG(("SENVRAMValidateNvRamArea: update_version [%d] ", version.update_version));    
            }
            else
            {
                status = SESTATUS_ERROR;
                SE_ERROR_DBG(("SENVRAMValidateNvRamArea()-> Read version fails"));
            }
        }
        else
        {
            status = SESTATUS_ERROR;
            SE_ERROR_DBG(("SENVRAMValidateNvRamArea()-> Read Header fails"));
        }

        if ((SESTATUS_OK != status) || TRUE == SE_IS_DATA_VERSION_CHANGED(version.update_version))
        {
            se_nv_code_size = 0;
        }
    }
    return se_nv_code_size;
}

/********************************* Private function *********************************/

/* This function reads and validates the nvram item "SE_NV_VERSION" */
_PRIVATE_ STATUS SEValidateVersionInfo(UBYTE *data)
{
    STATUS status                       = ERROR;
    BYTE hdr_buff[SE_DEFAULT_HEADER_SZ]= {0};

    memcpy(hdr_buff, data, SE_DEFAULT_HEADER_SZ);
    /* validate the header for Nvram Item "SE_NV_VERSION" */
    if (SE_IS_CHECKSUM_VALID(hdr_buff, SE_DEFAULT_HEADER_SZ))
    {
        memcpy(hdr_buff, data + SE_DEFAULT_HEADER_SZ, SE_NVRAM_VERSION_SZ);
        /* validate the data for Nvram Item "SE_NV_VERSION" */        
        if (SE_IS_CHECKSUM_VALID(hdr_buff, SE_NVRAM_VERSION_SZ))
        {
            status = SESTATUS_OK;        
        }
        else
        {
            status = ERROR;
        }    
    }
    else
    {
        status = ERROR;
    }

    SE_INFO_DBG(("SEValidateVersionInfo exit :status [%d] ", status));
    return status;
}

_PRIVATE_ void SECompareStructSchema(SE_TABLE_HEADER_T *nv_hdr, SE_NV_MAP_EVENT *map_event)
{
    STATUS status = ERROR;
    SE_TABLE_HEADER_T hdr_frm_code = {0};

    *map_event = SE_MAP_EVENT_NONE;
    status = CreateHeaderByItemID(nv_hdr->tag, &hdr_frm_code);
    if (SESTATUS_OK == status)
    {
        if (nv_hdr->num_elements != hdr_frm_code.num_elements)
        {
            *map_event = SE_MAP_EVENT_ITEM_CHANGED;
        }

        /* compare data size in nvram vs size present in the code */        
        if (nv_hdr->dsize != f_se_nvram_description[nv_hdr->tag].size)
        {
            *map_event |= SE_MAP_EVENT_NEW_MEMBER_ADDITION;
        }
    }
    else
    {
        *map_event = SE_MAP_EVENT_DELETE_STRUCTURE;
    }

    SE_INFO_DBG(("SECompareStructSchema nv_hdr.tag [%d] map_event=[%d]",
        nv_hdr->tag , *map_event));
}

_PRIVATE_ STATUS SEComapareAndDoNvramMapping(void)
{
    STATUS              status           = ERROR;
    USHORT              item_size        = 0;
    USHORT              nv_offset        = 0;
    USHORT              new_data_size    = 0;
    UBYTE               *new_item_data   = NULL;
    SE_NV_MAP_EVENT     map_event        = SE_MAP_EVENT_NONE;
    SE_TABLE_HEADER_T   nv_hdr           = {0};
    SE_TABLE_HEADER_T   nv_new_hdr       = {0};
    BYTE                hdr_buff[SE_DEFAULT_HEADER_SZ] = {0};
    USHORT              nv_index    = 0;
    UBYTE               ch = 0;
    BYTE               *data   = NULL;
    TABLE_CHANNEL_CHANGE table_entry = {0};

    /* compare each item present in nvram with descriptor present in the code */
    while (nv_offset < f_se_nv_mapper_info->old_nvram_size)
    {
        data = f_se_nv_mapper_info->old_nvram_area + nv_offset;
        if (SE_GET_CHECKSUM (data) != SE_CheckSum (data, SE_DEFAULT_HEADER_SZ))
        {
            SE_ERROR_DBG(("\n SEComapareAndDoNvramMapping Nvram TLV header is corrupted"));
            break;
        }

        status = BufferToTableHeader(f_se_nv_mapper_info->old_nvram_area + nv_offset, &nv_hdr);
        if (OK != status)
        {
            SE_ERROR_DBG(("\n SEComapareAndDoNvramMapping Nvram is corrupted No chance of recovery"));
            break;
        }

        SE_INFO_DBG(("SEComapareAndDoNvramMapping Header data [%d][%d][%d][%d][%d]",
            nv_hdr.tag, nv_hdr.hsize, nv_hdr.dsize, nv_hdr.num_elements, nv_hdr.checksum));
        
        item_size = nv_hdr.hsize + (nv_hdr.dsize * nv_hdr.num_elements);

        SECompareStructSchema(&nv_hdr, &map_event);
        if ((map_event != SE_MAP_EVENT_NONE) && (map_event != SE_MAP_EVENT_DELETE_STRUCTURE))
        {
            /* from code descriptor*/
            new_data_size = (SE_DEFAULT_HEADER_SZ) + 
                (f_se_nvram_description[nv_hdr.tag].size * f_se_nvram_description[nv_hdr.tag].num_elements);
            
            new_item_data = (UBYTE *)SEHPAPI_Malloc(new_data_size);
            if (!new_item_data)
            {
                SE_ERROR_DBG(("\n SEComapareAndDoNvramMapping  SEHPAPI_Malloc fails[%d]", item_size));
                status = ERROR;
                break;
            }
            SE_INFO_DBG(("SEComapareAndDoNvramMapping new_data_size [%d]",new_data_size));            
            memset(new_item_data, 0, new_data_size);
        }

        switch (map_event)
        {
            case SE_MAP_EVENT_NONE:
                new_data_size = item_size;
                SE_INFO_DBG(("SEComapareAndDoNvramMapping No Mapper is required tag [%d]",nv_hdr.tag));
                break;

                /*Need not do any thing only skip the memory */
            case SE_MAP_EVENT_DELETE_STRUCTURE :
                new_data_size = 0;
                break;

                /* Number of records have changed */
            case SE_MAP_EVENT_ITEM_CHANGED :
                /* New header data */
                nv_new_hdr = nv_hdr;
                nv_new_hdr.dsize = f_se_nvram_description[nv_hdr.tag].size;
                nv_new_hdr.num_elements = f_se_nvram_description[nv_hdr.tag].num_elements; 

                TableHeaderToBuffer(hdr_buff, &nv_new_hdr);
                nv_new_hdr.checksum = SE_CheckSum (&nv_new_hdr, nv_new_hdr.hsize);
                SE_SET_INUSE(&nv_new_hdr.checksum, 1);
                TableHeaderToBuffer(hdr_buff, &nv_new_hdr);
                
                SE_INFO_DBG(("SEComapareAndDoNvramMapping NV NEW Header data [%d][%d][%d][%d][%d]",
                    nv_new_hdr.tag, nv_new_hdr.hsize, nv_new_hdr.dsize, nv_new_hdr.num_elements, nv_new_hdr.checksum));

                memcpy(new_item_data, (void *)hdr_buff, SE_DEFAULT_HEADER_SZ);

                /* copy Data part: */
                if (f_se_nvram_description[nv_hdr.tag].num_elements > nv_hdr.num_elements)
                {
                    /* case1: num_elements is increased in new version */
                    memcpy(new_item_data + SE_DEFAULT_HEADER_SZ, 
                        (void *)(f_se_nv_mapper_info->old_nvram_area + f_se_nv_mapper_info->old_offset + SE_DEFAULT_HEADER_SZ),
                        nv_hdr.num_elements * nv_hdr.dsize);

                    /*  Now, rewrite the inuse and checksum byte */
                    SE_SET_INUSE     (&ch, 1);
                    SE_SET_CHECKSUM (&ch, SE_CheckSum ((void *)&table_entry, 1));

                    for (nv_index = nv_hdr.num_elements; nv_index < f_se_nvram_description[nv_hdr.tag].num_elements; nv_index++)
                    {                        
                        /* For New elements: updated checksum byte */                    
                        memcpy(new_item_data + SE_DEFAULT_HEADER_SZ + (nv_index * nv_hdr.dsize), 
                            (void *)&ch, 1);
                    }
                }
                else
                {
                    /* case2: num_elements is decreased in new version */                
                    memcpy(new_item_data + SE_DEFAULT_HEADER_SZ, 
                        (void *)(f_se_nv_mapper_info->old_nvram_area + f_se_nv_mapper_info->old_offset + SE_DEFAULT_HEADER_SZ),
                        new_data_size - SE_DEFAULT_HEADER_SZ);
                }
                    
                break;

                /* Member got added have changed */
            case SE_MAP_EVENT_NEW_MEMBER_ADDITION :
                /* New header data with only 'dsize' change */                
                nv_new_hdr = nv_hdr;
                nv_new_hdr.dsize = f_se_nvram_description[nv_hdr.tag].size;
                
                TableHeaderToBuffer(hdr_buff, &nv_new_hdr);
                nv_new_hdr.checksum = SE_CheckSum (hdr_buff, nv_new_hdr.hsize);
                SE_SET_INUSE(&nv_new_hdr.checksum, 1);
                TableHeaderToBuffer(hdr_buff, &nv_new_hdr);

                memcpy(new_item_data, (void *)hdr_buff, SE_DEFAULT_HEADER_SZ);

                SE_INFO_DBG(("SEComapareAndDoNvramMapping NV NEW Header data [%d][%d][%d][%d][%d]",
                    nv_new_hdr.tag, nv_new_hdr.hsize, nv_new_hdr.dsize, nv_new_hdr.num_elements, nv_new_hdr.checksum));

                /* copy Data part: */
                if (f_se_nvram_description[nv_hdr.tag].size > nv_hdr.dsize)
                {
                    /* case1: Addition of members */
                    memcpy(new_item_data + SE_DEFAULT_HEADER_SZ,
                        (void *)(f_se_nv_mapper_info->old_nvram_area + f_se_nv_mapper_info->old_offset + SE_DEFAULT_HEADER_SZ),
                        nv_hdr.num_elements * nv_hdr.dsize);
                }
                else
                {
                    /* case2: Roolback to old struct */
                    memcpy(new_item_data + SE_DEFAULT_HEADER_SZ,
                        (void *)(f_se_nv_mapper_info->old_nvram_area + f_se_nv_mapper_info->old_offset + SE_DEFAULT_HEADER_SZ),
                        nv_new_hdr.num_elements * nv_new_hdr.dsize);

                    /* Re-calculating the checksum */
                    SE_SET_CHECKSUM (new_item_data + SE_DEFAULT_HEADER_SZ,
                        SE_CheckSum ((void *)(f_se_nv_mapper_info->old_nvram_area + f_se_nv_mapper_info->old_offset + SE_DEFAULT_HEADER_SZ),
                        nv_new_hdr.num_elements * nv_new_hdr.dsize));
                }


                break;

            default :
                SE_ERROR_DBG(("\n SEComapareAndDoNvramMapping  ERROR in map_event %d", map_event));                
                break;
        }

        if (new_item_data != NULL)  /* case: MAP_EVENT_ITEM_CHANGED or MAP_EVENT_NEW_MEMBER_ADDITION */
        {
            memcpy((void *)(f_se_nv_mapper_info->new_nvram_area + f_se_nv_mapper_info->new_offset),
                (void *)new_item_data, new_data_size);
            f_se_nv_mapper_info->new_offset += new_data_size;

            SEHPAPI_Free(new_item_data);
            new_item_data = NULL;
        }
        else if (new_data_size)     /* case: MAP_EVENT_NONE */
        {
            memcpy((void *)(f_se_nv_mapper_info->new_nvram_area + f_se_nv_mapper_info->new_offset),
                (void *)(f_se_nv_mapper_info->old_nvram_area + f_se_nv_mapper_info->old_offset),
                new_data_size);
            f_se_nv_mapper_info->new_offset += new_data_size;
        }

        f_se_nv_mapper_info->old_offset += item_size;
        nv_offset += item_size;

        SE_INFO_DBG(("SEComapareAndDoNvramMapping nv_hdr.tag [%d] old_offset [%d] new_offset=[%d]",
            nv_hdr.tag,
            f_se_nv_mapper_info->old_offset,
            f_se_nv_mapper_info->new_offset));
    } /* End While */

    SE_INFO_DBG(("SEComapareAndDoNvramMapping"," status %d", status));
    return status;
}

_PRIVATE_ STATUS UpdateNewVersion(void)
{
    STATUS              status      = ERROR;    
    SE_NVRAM_VERSION    version     = {0};
    SEUSHORT            offset      = SE_DEFAULT_HEADER_SZ;
    UBYTE               ch          = 0;
    SEUSHORT            size        = SE_NVRAM_VERSION_SZ;
    BYTE                ver_data[SE_NVRAM_VERSION_SZ];

    version.update_version = SE_NVRAM_UPDATE_VERSION;
    VersionToBuffer(ver_data, &version);

    SE_SET_INUSE (&ch, 0);
    status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM, offset, 1, &ch);

    /*  Now write the data */
    status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,(SEUSHORT)(offset+1), 
        (SEUSHORT)(size-1), (void *)(((BYTE *)ver_data)+1));

    if (status == (SESTATUS)OK)
    {
        /*  Now, rewrite the inuse and checksum byte */
        SE_SET_INUSE     (&ch, 1);
        SE_SET_CHECKSUM (&ch, SE_CheckSum (ver_data, size));
        status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,offset, 1, &ch);
    }
    else
    {
        SE_ERROR_DBG(("\nSE:: UpdateNewVersion: Error writing NVRAM"));
    }

    SE_INFO_DBG(("UpdateNewVersion return sestatus = [%d] ", status));
    return status;
}

/* This function reads and validates the nvram header info */
_PRIVATE_ STATUS GetSETlvVersionInfo(UBYTE *data, SE_BOOLEAN *se_valid_version)
{
    STATUS              status      = ERROR;
    SE_TABLE_HEADER_T   nv_hdr      = {0};
    SE_GENERIC_MAPPER_INFO map_info = {0};
    SE_NVRAM_VERSION    version     = {0};

    BufferToTableHeader(data, &nv_hdr);
    BufferToVersion(data + SE_DEFAULT_HEADER_SZ, &version);    

    if (version.update_version == SE_DEFAULT_NVRAM_RESET_VERSION)
    {
        status = SESTATUS_OK;
        *se_valid_version = FALSE;
    }
    else
    {
        *se_valid_version = TRUE;
    
        if (SE_IS_DATA_VERSION_CHANGED(version.update_version))
        {
            SE_INFO_DBG(("GetSETlvVersionInfo: NVRAM Version changed. Current NV ver=[%d] & New NV ver=[%d]", 
                version.update_version, SE_NVRAM_UPDATE_VERSION));

            f_se_nv_mapper_info = &map_info;
            
            /* Need to run the data Mapper */
            status = SENVRAMGetSize(&f_se_nv_mapper_info->old_nvram_size);
            f_se_nv_mapper_info->old_nvram_area = data;

            /* Allocate Memory For New Nvram Area Equal to Code Size */
            /*calculate the required size for current Nvram  */
            SE_InitaliseAndGetLength(&(f_se_nv_mapper_info->new_nvram_size));
            f_se_nv_mapper_info->new_nvram_area = (UBYTE *)SEHPAPI_Malloc(f_se_nv_mapper_info->new_nvram_size);
            
            if (NULL != f_se_nv_mapper_info->new_nvram_area)
            {
                memset((void *)f_se_nv_mapper_info->new_nvram_area, 0, f_se_nv_mapper_info->new_nvram_size);
            }
            else
            {
                status = ERROR;     
                SE_ERROR_DBG(("\nSE:: GetSETlvVersionInfo: Allocation failed for f_se_nv_mapper_info->new_nvram_size"));                
            }

            if (OK == status)
            {
                status = SEComapareAndDoNvramMapping();

                /* Write data into Nvram */
                if (OK == status)
                {
                    status = APIRequestNVRAM(SE_AREA_NVRAM, f_se_nv_mapper_info->new_offset);
                    
                    if (OK == status)
                    {
                        /*Update the Nvram with latest data */
                        status = APIWriteNVRAM(SE_AREA_NVRAM, 0, (USHORT)f_se_nv_mapper_info->new_offset,
                            (void *)f_se_nv_mapper_info->new_nvram_area);
                        
                        SE_INFO_DBG(("GetSETlvVersionInfo APIWriteNVRAM for new size [%d] status [%d] ", 
                            f_se_nv_mapper_info->new_offset, status));
                    }

                }

                SEHPAPI_Free(f_se_nv_mapper_info->new_nvram_area);
                f_se_nv_mapper_info->new_nvram_area = NULL;
            }

            /* if the project has specific requirement. it could be called below.
               update nvram version */
            if (OK == status)
            {
                status = UpdateNewVersion();
            }
        }
        else
        {
            status = SESTATUS_OK;        
            SE_INFO_DBG(("GetSETlvVersionInfo No Change in NV version = [%d] ", version.update_version));        
        }
    }

    SE_INFO_DBG(("GetSETlvVersionInfo exit :se_valid_version [%d] & status [%d] ", 
        *se_valid_version, status));
    return status;
}


_PRIVATE_ STATUS CreateHeaderByItemID(SE_NVRAM_ITEM_ID item_id, _in_ SE_TABLE_HEADER_T *hdr)
{
    STATUS status          = ERROR;
    UBYTE var_idx          = 0;

    if ((item_id < SE_NV_MAX_ITEM) && (f_se_nvram_description[item_id].num_elements))
    {
        hdr->dsize = f_se_nvram_description[item_id].size;
        hdr->hsize = SE_DEFAULT_HEADER_SZ;
        hdr->num_elements = f_se_nvram_description[item_id].num_elements;
        hdr->tag = (UBYTE)item_id;

        status = SESTATUS_OK;
    }

    SE_INFO_DBG(("CreateHeaderByItemID item id [%d] status [%d] ",
        item_id, status));

    return status;
}

_PRIVATE_ SESTATUS
     SENvramActionDo (BYTE *data, SE_NVRAM_ITEM_ID id, SEUSHORT nvram_index, SE_NVRAM_ACTION action)
     {      
         const SE_NVRAM_ITEM_DESCR *descr;
         BOOLEAN                    found = FALSE;
         SESTATUS                   status = SESTATUS_OK;
         SEUSHORT                   offset = 0;
         SEUSHORT                   size = 0;
         SEUSHORT                   i;
         UBYTE                      ch = 0;
         BYTE                       nv_data[SE_NVRAM_MAX_ITEM_SZ] = {0};
 
         /* Find the desired item, if found then findout the offset with given index and the size of an item */
        for (found = FALSE, i = 0, descr = f_se_nvram_description;
               i < SE_NVM_NELEMENTS(f_se_nvram_description);
               i++, descr++ )
        {
            if ((SE_NVRAM_ITEM_ID)descr->id == id)
            {
                if (nvram_index >= descr->num_elements)
                {
                    status = SE_NSTATUS_ERROR_INDEX;
                }
                else
                {
                    size = descr->size;
                    found = TRUE;
                }
                break;
            }
        }

        offset = f_se_nv_map_table[id].doffset + f_se_nvram_description[id].size* nvram_index;       

        /*  If item not found, return an error */
        if (!found)
        {
            status = SE_NSTATUS_ERROR_BADID;
            SE_ERROR_DBG(("SE:: SENvramActionDo: Id[%d] not found ", id));
        }
        /* On valid Item perform Put/Get/Clear */
        else
        {
            switch (action)
             {
                 case SE_NV_PUT:
                     status = (STATUS)APIReadNVRAM (SE_AREA_NVRAM, offset, size, nv_data);

                     SE_SET_INUSE     (&ch, 1);
                     SE_SET_CHECKSUM (&ch, SE_CheckSum (data, size));
                     data[0] = ch;

                     /* Check there's something new to write as NVRAM writes are expensive */
                     /* It's not good enough to check the checksums - check the real data */
                     if ( (status == (SESTATUS)OK) && (memcmp (nv_data, ((BYTE *)data), size) != 0) )
                     {
                             ch = nv_data[0];
                             /* First set the inuse bit in NVRAM to 0 so that we can find out later
                                if the write failed in the middle (e.g. power failure) */
                             SE_SET_INUSE (&ch, 0);
                             status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,offset, 1, &ch);

                             /*  Now write the data */
                             status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,(SEUSHORT)(offset+1), 
                                (SEUSHORT)(size-1), (void *)(((BYTE *)data)+1));

                             if (status == (SESTATUS)OK)
                             {
                                 /*  Now, rewrite the inuse and checksum byte */
                                 status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,offset, 1, &data[0]);
                             }
                             else
                             {
                                 SE_ERROR_DBG(("\nSE:: SENvramActionDo: NV_PUT:Error writing NVRAM"));
                             }

                     }
                     else
                     {
                        if (status != (SESTATUS)OK)
                        {
                            SE_ERROR_DBG(("\nSE:: SENvramActionDo:NV_PUT: Failed NVRAM reading"));
                        }
                        else
                        {
                            SE_ERROR_DBG(("SE:: SENvramActionDo:NV_PUT: same data write *** "));
                        }
                     }
                     break;  /* NV_PUT */

                 case SE_NV_GET:
                     status = (STATUS)APIReadNVRAM (SE_AREA_NVRAM,offset, size, (void *)data);

                     /* Continue on successful read */
                     if (status == (SESTATUS)OK)
                     {
                         /* if inuse flag is not set */
                         if (SE_GET_INUSE (data) == 0)
                         {
                             SE_ERROR_DBG(("\nSE:: senvramservices_tlv.c offset=%d   actual_checksum[0x%x] expected_checksum[0x%x] INUSE_VAL[%d]",
                                                         offset, SE_GET_CHECKSUM (data),
                                                         SE_CheckSum (data, size),
                                                         SE_GET_INUSE (data)));
                             status = SE_NSTATUS_ERROR_EMPTY;
                         }
                         /* if Checksum is not correct */
                         else if (SE_GET_CHECKSUM (data) != SE_CheckSum (data, size))
                         {
                             SE_ERROR_DBG(("\nSE:: senvramservices_tlv.c offset=%d actual_checksum[0x%x] expected_checksum[0x%x]",
                                                         offset, SE_GET_CHECKSUM (data),
                                                         SE_CheckSum (data, size)));
                             status = SE_NSTATUS_ERROR_CSUM;
                         }
                     }
                     else
                     {
                         SE_ERROR_DBG(("\nSE:: SENvramActionDo:NV_GET: Failed NVRAM reading"));
                     }
                     break;  /* NV_GET */


                 default:
                     break;
             }   /* switch */
            }
         SE_ERROR_DBG(("SE:: SENvramActionDo: Return status %d",status));
 
         return status;
     }

 /*  Compute a 7 bit checksum */
_PRIVATE_ UBYTE
     SE_CheckSum (const void *data, SEUSHORT len)
     {
         UBYTE sum = 0xCA;
         BYTE  *data_local;
 
         data_local = (BYTE *)data;
 
         /* Don't include the checksum in the checksum */
         len--;
         data_local++;
 
         for ( ; len > 0; len--)
         {
             sum += (UBYTE)*(data_local++);
         }
 
         /* keep only last 7 bits as checksum */
         sum &= 0x7f;
 
         return (sum);
     }

_PRIVATE_ SESTATUS
     SE_InitaliseAndGetLength(SEUSHORT *size)
     {
         SEUSHORT     nvram_index  = 0;
         SEUSHORT     total_elements = SE_NVM_NELEMENTS(f_se_nvram_description);
 
          /* Start from Zero */
         *size = 0;
 
         for (nvram_index = 0; nvram_index < total_elements; nvram_index++)
         {
             switch (f_se_nvram_description[nvram_index].id)
             {
                 case    SE_NV_VERSION:
                         f_se_nvram_description[nvram_index].num_elements = 1;
                         break;
                         
                 case    SE_NV_ENABLE_MODE:
                         f_se_nvram_description[nvram_index].num_elements = 1;
                         break;
 
                 case    SE_NV_CHANNEL_CHANGE_TABLE_HEADER:
                         f_se_nvram_description[nvram_index].num_elements = 1;
                         break;
 
                 case    SE_NV_TABLE_CHANNEL_CHANGE:
                         f_se_nvram_description[nvram_index].num_elements = MAX_CH_TAB_SIZE;
                         break;
 
                    default:
                        break;
             }
 
             *size += (SEUSHORT) (SE_DEFAULT_HEADER_SZ + 
                (f_se_nvram_description[nvram_index].size * f_se_nvram_description[nvram_index].num_elements));
 
             SE_INFO_DBG(("SE:: NV_ID{%d] size[%d] max_num[%d] cum_size[%d] ",
                             f_se_nvram_description[nvram_index].id,
                             f_se_nvram_description[nvram_index].size,
                             f_se_nvram_description[nvram_index].num_elements,
                             *size));
 
         }

         return SESTATUS_OK;
     }

 _PRIVATE_ STATUS
     BufferToVersion (BYTE *data, SE_NVRAM_VERSION *version)
     {
         SEUSHORT nvram_offset = 0;
         
         SE_NVRAM_COPY (&(version->_inuse_and_checksum), data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY (&(version->update_version),   data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
 
         return OK;
     }

 _PRIVATE_ STATUS
     VersionToBuffer (BYTE *data, SE_NVRAM_VERSION *version)
     {
         SEUSHORT nvram_offset = 0;
 
         SE_NVRAM_COPY (data+nvram_offset, &(version->_inuse_and_checksum), nvram_offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY (data+nvram_offset, &(version->update_version),   nvram_offset, SE_NVRAM_BYTE);
 
         return OK;
     }

_PRIVATE_ STATUS
    BufferToEnableMode (BYTE *data, SE_NVRAM_ENABLE_MODE *mode)
    {
        SEUSHORT nvram_offset = 0;
        
        SE_NVRAM_COPY (&(mode->_inuse_and_checksum),    data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(mode->enable),                 data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(mode->recover_count),          data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(mode->recover_items),          data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);

        return OK;
    }

_PRIVATE_ STATUS
    EnableModeToBuffer (BYTE *data, SE_NVRAM_ENABLE_MODE *mode)
    {
        SEUSHORT nvram_offset = 0;

        SE_NVRAM_COPY (data+nvram_offset, &(mode->_inuse_and_checksum), nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(mode->enable),              nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(mode->recover_count),       nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(mode->recover_items),       nvram_offset, SE_NVRAM_SHORT);

        return OK;
    }

_PRIVATE_ STATUS 
    BufferToTableEntry(BYTE *data, TABLE_CHANNEL_CHANGE* table_entry)
    {
        SEUSHORT nvram_offset = 0;
        
        SE_NVRAM_COPY (&(table_entry->_inuse_and_checksum),           data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(table_entry->valid_entry),                   data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(table_entry->svc_ref.service_id),            data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(table_entry->svc_ref.transport_stream_id),   data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(table_entry->svc_ref.original_network_id),   data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(table_entry->pseudo_ch),                     data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(table_entry->svc_genre),                     data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(table_entry->start_time.mins),               data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(table_entry->start_time.day),                data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(table_entry->duration),                      data+nvram_offset, nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(table_entry->hit),                           data+nvram_offset, nvram_offset, SE_NVRAM_LONG);
        /*SE_NVRAM_COPY (&(table_entry->rank.exponent),               data+nvram_offset, nvram_offset, SE_NVRAM_LONG);*/
        /*SE_NVRAM_COPY (&(table_entry->rank.mantissa),               data+nvram_offset, nvram_offset, SE_NVRAM_LONG);*/

        table_entry->start_time.secs = (table_entry->start_time.mins * 60);
        
        return OK;
    }


_PRIVATE_ STATUS 
    TableEntryToBuffer(BYTE *data, TABLE_CHANNEL_CHANGE* table_entry)
    {
        SEUSHORT  nvram_offset = 0;
        
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->_inuse_and_checksum),          nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->valid_entry),                  nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->svc_ref.service_id),           nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->svc_ref.transport_stream_id),  nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->svc_ref.original_network_id),  nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->pseudo_ch),                    nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->svc_genre),                    nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->start_time.mins),              nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->start_time.day),               nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->duration),                     nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->hit),                          nvram_offset, SE_NVRAM_LONG);
        /*SE_NVRAM_COPY (data+nvram_offset, &(table_entry->rank.exponent),              nvram_offset, SE_NVRAM_LONG);
        SE_NVRAM_COPY (data+nvram_offset, &(table_entry->rank.mantissa),                nvram_offset, SE_NVRAM_LONG);*/

        return OK;
    }

_PRIVATE_ STATUS 
    BufferToHeader(BYTE *data, CHANNEL_CHANGE_TABLE_HEADER *header)
    {
        SEUSHORT nvram_offset = 0;
        
        SE_NVRAM_COPY (&(header->_inuse_and_checksum),      data+nvram_offset,  nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(header->cur_row_pointer),          data+nvram_offset,  nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (&(header->num_of_table),             data+nvram_offset,  nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(header->active_table_index),       data+nvram_offset,  nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(header->cur_week_start_time),          data+nvram_offset,  nvram_offset, SE_NVRAM_LONG);

        return OK;
    }

_PRIVATE_ STATUS 
    HeaderToBuffer(BYTE *data, CHANNEL_CHANGE_TABLE_HEADER *header)
    {
        SEUSHORT nvram_offset = 0;
        
        SE_NVRAM_COPY (data+nvram_offset, &(header->_inuse_and_checksum),       nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(header->cur_row_pointer),           nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(header->num_of_table),              nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(header->active_table_index),        nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(header->cur_week_start_time),       nvram_offset, SE_NVRAM_LONG);

        return OK;
    }

/* SE Table Header to buffer */
 _PRIVATE_ void 
    TableHeaderToBuffer(BYTE *data, SE_TABLE_HEADER_T *nv_header)
     {
         SEUSHORT offset = 0;
     
         SE_NVRAM_COPY(data+offset, &(nv_header->checksum),      offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY(data+offset, &(nv_header->hsize),         offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY(data+offset, &(nv_header->tag),           offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY(data+offset, &(nv_header->dsize),         offset, SE_NVRAM_SHORT);
         SE_NVRAM_COPY(data+offset, &(nv_header->num_elements),  offset, SE_NVRAM_SHORT);
     }

 _PRIVATE_ STATUS 
     BufferToTableHeader(BYTE *data, SE_TABLE_HEADER_T *header)
     {
         USHORT nvram_offset = 0;
         
         SE_NVRAM_COPY (&(header->checksum),    data+nvram_offset,  nvram_offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY (&(header->hsize),       data+nvram_offset,  nvram_offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY (&(header->tag),         data+nvram_offset,  nvram_offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY (&(header->dsize),       data+nvram_offset,  nvram_offset, SE_NVRAM_SHORT);
         SE_NVRAM_COPY (&(header->num_elements),data+nvram_offset,  nvram_offset, SE_NVRAM_SHORT);
         
         return OK;
     }


