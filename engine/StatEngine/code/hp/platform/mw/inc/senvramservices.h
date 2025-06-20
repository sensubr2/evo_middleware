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
*  File Name           :  senvramservices.h                                   *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface internal HP NVRAM persistent store module *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_NVRAM_SERVICES_H_
#define _SE_NVRAM_SERVICES_H_

#define SE_NVRAM_BYTE                      (1)
#define SE_NVRAM_SHORT                     (2)
#define SE_NVRAM_LONG                      (4)

#define SE_NSTATUS_ERROR_BADID                  ((SESTATUS)1)
#define SE_NSTATUS_ERROR_INDEX                  ((SESTATUS)2)
#define SE_NSTATUS_ERROR_CSUM                   ((SESTATUS)3)
#define SE_NSTATUS_ERROR_EMPTY                  ((SESTATUS)4)
#define SE_NSTATUS_ERROR_NOMEM                  ((SESTATUS)5)

#define SE_NVRAM_HEADER_SPARE_BYTES                 (16)

typedef enum
    _SE_NVRAM_ITEM_ID_
    {
        SE_NV_VERSION = 0,                          /* 0 */
        SE_NV_ENABLE_MODE,                          /* 1 */
        SE_NV_CHANNEL_CHANGE_TABLE_HEADER,          /* 2 */
        SE_NV_TABLE_CHANNEL_CHANGE,                  /* 3 */
        SE_NV_MAX_ITEM 
    }SE_NVRAM_ITEM_ID;

typedef enum
    _SE_NVRAM_ITEM_ID_MASK_
    {
        SE_NV_VERSION_MASK                      = 1,
        SE_NV_ENABLE_MODE_MASK                  = 2,           
        SE_NV_CHANNEL_CHANGE_TABLE_HEADER_MASK  = 4,    
        SE_NV_TABLE_CHANNEL_CHANGE_MASK         = 8,
        SE_NV_ITEM_MASK_ALL                     = 0XFF        
    }SE_NVRAM_ITEM_ID_MASK;

typedef enum
    _SE_NVRAM_ACTION_
    {
        SE_NV_PUT,
        SE_NV_GET,
        SE_NV_CLEAR
    } SE_NVRAM_ACTION;

/*******************************************************************************
Basic table header Whole and Soul of Whole NVRAM management
Size of Header

Description         Offset    No of bytes      Detailed description

Checksum              0       1 Bytes          checksum
Header Size           1       1 Bytes          Size of header
TAG                   2       1 Bytes          tag / nvram item id
Length                3       2 Bytes          Size of each record
No of records         5       2 Bytes          No of records for this perticular
                                               structure
*******************************************************************************/
typedef struct _SE_TABLE_HEADER_T_
{
    SEUBYTE checksum;
    SEUBYTE hsize;
    SEUBYTE tag;
    SEUSHORT dsize;
    SEUSHORT num_elements;
} SE_TABLE_HEADER_T;

typedef struct
    _SE_NVRAM_ITEM_DESCR_
    {
        SE_NVRAM_ITEM_ID id;
        SEUSHORT        size;
        SEUSHORT        num_elements;
    } SE_NVRAM_ITEM_DESCR;

typedef struct
    _SE_NVRAM_BASE_
    {
        SEUBYTE   _inuse_and_checksum;
    } SE_NVRAM_BASE;

typedef struct
    _SE_NVRAM_VERSION_
    {
        SEUBYTE _inuse_and_checksum ;
        /* Used to reset required paramters to defaults on update version change */
        SEUBYTE update_version      ;
    } SE_NVRAM_VERSION;

typedef struct 
    _SE_NVRAM_ENABLE_MODE_
    {
        SEUBYTE     _inuse_and_checksum ;
        SEUBYTE     enable;
        SEUBYTE     recover_count;
        SEUSHORT    recover_items;
    }SE_NVRAM_ENABLE_MODE;

#define SE_NVM_NELEMENTS(array) ((sizeof(array)/sizeof(array[0])))

#define SE_SET_CHECKSUM(data,csum)                                         \
   ((SE_NVRAM_BASE *)data)->_inuse_and_checksum &= 0x80;                   \
   ((SE_NVRAM_BASE *)data)->_inuse_and_checksum |= csum;

#define SE_GET_CHECKSUM(data)                                              \
   (((SE_NVRAM_BASE *)data)->_inuse_and_checksum & 0x7f)

#define SE_SET_INUSE(data,inuse)                                           \
   ((SE_NVRAM_BASE *)data)->_inuse_and_checksum &= 0x7f;                   \
   ((SE_NVRAM_BASE *)data)->_inuse_and_checksum |= ((inuse) ? 0x80 : 0);

#define SE_GET_INUSE(data)                                                 \
   (((SE_NVRAM_BASE *)data)->_inuse_and_checksum & 0x80)

#define SE_IS_CHECKSUM_VALID(src, size)     (SE_GET_CHECKSUM((src)) == SE_CheckSum((src), (size)))

#define SE_NVRAM_COPY(dest,src,nvram_offset,size)                          \
        memcpy(dest, src, (size_t)size);                                \
        nvram_offset+=size;

#define NELEMENTS(array) ((sizeof(array)/sizeof(array[0])))

SESTATUS
     SENVRAMOpen(_out_ SEULONG* file_id);

SESTATUS 
     SENVRAM_GetVersion(_in_ SEULONG file_id, _out_ SE_NVRAM_VERSION *version);

SESTATUS 
     SENVRAM_PutVersion(_in_ SEULONG file_id, _in_ SE_NVRAM_VERSION *version);

SESTATUS 
     SENVRAM_GetSEEnableMode(_in_ SEULONG file_id, _out_ SE_NVRAM_ENABLE_MODE *mode);

SESTATUS 
     SENVRAM_PutSEEnableMode(_in_ SEULONG file_id, _in_ SE_NVRAM_ENABLE_MODE *mode);

SESTATUS 
     SENVRAM_GetChannelChangeTable (_in_ SEULONG file_id, _in_ SEUSHORT nvram_index, _out_ TABLE_CHANNEL_CHANGE* table_entry);

SESTATUS 
     SENVRAM_PutChannelChangeTable(_in_ SEULONG file_id, _in_ SEUSHORT nvram_index, _out_ TABLE_CHANNEL_CHANGE* table_entry);

SESTATUS 
     SENVRAM_PutChannelChangeHeader(_in_ SEULONG file_id, _in_ CHANNEL_CHANGE_TABLE_HEADER *header);

SESTATUS 
     SENVRAM_GetChannelChangeHeader(_in_ SEULONG file_id, _in_ CHANNEL_CHANGE_TABLE_HEADER *header);

#ifdef FEATURE_SE_NVRAM_TLV
SESTATUS
    SENVRAMGetSize(_out_ SEUSHORT *se_nv_size);

SESTATUS
    SENVRAMGetCorruptionStatus(_out_ SE_BOOLEAN *nvm_corruption_status);

SESTATUS
    SENVRAMCompleteSENvramBootupProcess(_in_ SE_BOOLEAN nvm_corruption_status);

void
    SENVRAM_InitTableInfo(void);

SESTATUS
    SENVRAM_InitNvRamWithDefaultHeaderData(void);

SESTATUS 
    SENVRAM_CheckNVRAMInstance(SEUSHORT se_nv_size, SE_BOOLEAN *se_valid_version);

SEUSHORT 
    SENVRAMValidateNvRamArea(void);

#endif /* FEATURE_SE_NVRAM_TLV */

#endif

