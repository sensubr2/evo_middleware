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

#define SE_NVRAM_VERSION_SZ                        ((SE_NVRAM_BYTE*2))

#define SE_NVRAM_ENABLE_MODE_SZ                    ((SE_NVRAM_BYTE*2))

#define SE_NVRAM_CHANNEL_CHANGE_TABLE_HEADER_SZ    ((SE_NVRAM_BYTE)+    \
                                                    (SE_NVRAM_SHORT)+   \
                                                    (SE_NVRAM_BYTE*2)+  \
                                                    (SE_NVRAM_LONG)+    \
                                                    (SE_NVRAM_BYTE * SE_NVRAM_HEADER_SPARE_BYTES))

#define SE_NVRAM_TABLE_CHANNEL_CHANGE_SZ            ((SE_NVRAM_BYTE*2)  +       \
                                                    (SE_NVRAM_SHORT*4)  +       \
                                                    (SE_NVRAM_BYTE*1)   +       \
                                                    (SE_NVRAM_SHORT*3)  +       \
                                                    (SE_NVRAM_LONG))

_PRIVATE_ SEUSHORT
    f_nvram_size = 0;

_PRIVATE_ SEULONG
    *f_nvram_handle = NULL;

SE_NVRAM_ITEM_DESCR f_se_nvram_description[] =
{
    { SE_NV_VERSION,                        SE_NVRAM_VERSION_SZ,                        0},
    { SE_NV_CHANNEL_CHANGE_TABLE_HEADER,    SE_NVRAM_CHANNEL_CHANGE_TABLE_HEADER_SZ,    0},
    { SE_NV_TABLE_CHANNEL_CHANGE,           SE_NVRAM_TABLE_CHANNEL_CHANGE_SZ,           0},
    { SE_NV_ENABLE_MODE,                    SE_NVRAM_ENABLE_MODE_SZ,                    0},
};

/********************************* Private function declaration *********************************/

_PRIVATE_ SESTATUS
     SENvramActionDo (const void *data, SE_NVRAM_ITEM_ID id, USHORT nvram_index, SE_NVRAM_ACTION action);

_PRIVATE_ SESTATUS
     SE_InitaliseAndGetLength(USHORT *size);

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

_PRIVATE_ UBYTE SE_CheckSum(const void *data, USHORT len);

/********************************* public function definition *********************************/
_PUBLIC_ SESTATUS
     SENVRAMOpen(_out_ ULONG* file_id)
     {
        SESTATUS  se_status = SESTATUS_ERROR;
        STATUS    status = ERROR;

        SE_INFO_DBG(("SE :: SENVRAMOpen enter file_id %u", file_id));
        if(f_nvram_handle == NULL)
        {
            SE_InitaliseAndGetLength(&f_nvram_size);
            status = APIRequestNVRAM(SE_AREA_NVRAM, f_nvram_size);
            if(status == OK)
            {
                f_nvram_handle = (SEULONG*)&f_nvram_size;
            }
        }

        if((f_nvram_handle != NULL) && (NULL != file_id))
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

/********************************* Private function *********************************/
_PRIVATE_ SESTATUS
     SENvramActionDo (const void *data, SE_NVRAM_ITEM_ID id, USHORT nvram_index, SE_NVRAM_ACTION action)
     {      
         const SE_NVRAM_ITEM_DESCR *descr;
         BOOLEAN                found = FALSE;
         SESTATUS               status = SESTATUS_OK;
         USHORT                 offset = 0;
         USHORT                 size = 0;
         USHORT                 i;
         UBYTE                  ch;
 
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
                    offset += (USHORT)(nvram_index*descr->size);
                    size = descr->size;
                    found = TRUE;
                }
                break;
            }
            else
            {
                offset += (USHORT)(descr->size * descr->num_elements);
            }
        }

        /*  If item not found, return an error */
        if (!found)
        {
            status = SE_NSTATUS_ERROR_BADID;
            SE_ERROR_DBG(("\nSE:: SENvramActionDo: Id[%d] not found ", id));
        }
        /* On valid Item perform Put/Get/Clear */
        else
        {
            switch (action)
             {
                 case SE_NV_PUT:
                     status = (STATUS)APIReadNVRAM (SE_AREA_NVRAM, offset, 1, &ch);

                     /* Continue on successful read */
                     if (status == (SESTATUS)OK)
                     {
                             /* First set the inuse bit in NVRAM to 0 so that we can find out later
                                if the write failed in the middle (e.g. power failure) */
                             SE_SET_INUSE (&ch, 0);
                             status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,offset, 1, &ch);

                             /*  Now write the data */
                             status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,(USHORT)(offset+1), (USHORT)(size-1), (void *)(((BYTE *)data)+1));

                             if (status == (SESTATUS)OK)
                             {
                                 /*  Now, rewrite the inuse and checksum byte */
                                 SE_SET_INUSE     (&ch, 1);
                                 SE_SET_CHECKSUM (&ch, SE_CheckSum (data, size));
                                 status = (STATUS)APIWriteNVRAM (SE_AREA_NVRAM,offset, 1, &ch);
                             }
                             else
                             {
                                 SE_ERROR_DBG(("\nSE:: SENvramActionDo: NV_PUT:Error writing NVRAM"));
                             }

                     }
                     else
                     {
                        SE_ERROR_DBG(("\nSE:: SENvramActionDo:NV_PUT: Failed NVRAM reading"));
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
                             SE_ERROR_DBG(("\nSE:: senvramservices.c actual_checksum[0x%x] expected_checksum[0x%x] INUSE_VAL[%d]",
                                                         SE_GET_CHECKSUM (data),
                                                         SE_CheckSum (data, size),
                                                         SE_GET_INUSE (data)));
                             status = SE_NSTATUS_ERROR_EMPTY;
                         }
                         /* if Checksum is not correct */
                         else if (SE_GET_CHECKSUM (data) != SE_CheckSum (data, size))
                         {
                             SE_ERROR_DBG(("\nSE:: senvramservices.c actual_checksum[0x%x] expected_checksum[0x%x]",
                                                         SE_GET_CHECKSUM (data),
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
         SE_INFO_DBG(("\nSE:: SENvramActionDo: Return status %d",status));
 
         return status;
     }

 /*  Compute a 7 bit checksum */
_PRIVATE_ UBYTE
     SE_CheckSum (const void *data, USHORT len)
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
         USHORT     nvram_index  = 0;
         USHORT     total_elements = SE_NVM_NELEMENTS(f_se_nvram_description);
 
          /* Start from Zero */
         *size = 0;
 
         for (nvram_index=0; nvram_index<total_elements; nvram_index++)
         {
             switch(f_se_nvram_description[nvram_index].id)
             {
                 case    SE_NV_VERSION:
                         f_se_nvram_description[nvram_index].num_elements
                             = 1;
                         break;
                         
                case     SE_NV_ENABLE_MODE:
                         f_se_nvram_description[nvram_index].num_elements
                             = 1;
                         break;
 
                 case    SE_NV_CHANNEL_CHANGE_TABLE_HEADER:
                         f_se_nvram_description[nvram_index].num_elements
                             = 1;
                         break;
 
                 case    SE_NV_TABLE_CHANNEL_CHANGE:
                         f_se_nvram_description[nvram_index].num_elements
                             = MAX_CH_TAB_SIZE;
                         break;
 
                    default:
                        break;
             }
 
             *size += (USHORT)(f_se_nvram_description[nvram_index].size * f_se_nvram_description[nvram_index].num_elements);
 
             SE_INFO_DBG(("\nSE:: NV_ID{%d] size[%d] max_num[%d] cum_size[%d] ",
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
         USHORT nvram_offset = 0;
         
         SE_NVRAM_COPY (&(version->_inuse_and_checksum), data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY (&(version->update_version),   data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
 
         return OK;
     }

 _PRIVATE_ STATUS
     VersionToBuffer (BYTE *data, SE_NVRAM_VERSION *version)
     {
         USHORT nvram_offset = 0;
 
         SE_NVRAM_COPY (data+nvram_offset, &(version->_inuse_and_checksum), nvram_offset, SE_NVRAM_BYTE);
         SE_NVRAM_COPY (data+nvram_offset, &(version->update_version),   nvram_offset, SE_NVRAM_BYTE);
 
         return OK;
     }

_PRIVATE_ STATUS
    BufferToEnableMode (BYTE *data, SE_NVRAM_ENABLE_MODE *mode)
    {
        USHORT nvram_offset = 0;
        
        SE_NVRAM_COPY (&(mode->_inuse_and_checksum),    data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (&(mode->enable),                 data+nvram_offset, nvram_offset, SE_NVRAM_BYTE);

        return OK;
    }

_PRIVATE_ STATUS
    EnableModeToBuffer (BYTE *data, SE_NVRAM_ENABLE_MODE *mode)
    {
        USHORT nvram_offset = 0;

        SE_NVRAM_COPY (data+nvram_offset, &(mode->_inuse_and_checksum), nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(mode->enable),              nvram_offset, SE_NVRAM_BYTE);

        return OK;
    }

_PRIVATE_ STATUS 
    BufferToTableEntry(BYTE *data, TABLE_CHANNEL_CHANGE* table_entry)
    {
        USHORT nvram_offset = 0;
        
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
        USHORT  nvram_offset = 0;
        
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
        USHORT nvram_offset = 0;
        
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
        USHORT nvram_offset = 0;
        
        SE_NVRAM_COPY (data+nvram_offset, &(header->_inuse_and_checksum),       nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(header->cur_row_pointer),           nvram_offset, SE_NVRAM_SHORT);
        SE_NVRAM_COPY (data+nvram_offset, &(header->num_of_table),              nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(header->active_table_index),        nvram_offset, SE_NVRAM_BYTE);
        SE_NVRAM_COPY (data+nvram_offset, &(header->cur_week_start_time),       nvram_offset, SE_NVRAM_LONG);
        
        return OK;
    }

