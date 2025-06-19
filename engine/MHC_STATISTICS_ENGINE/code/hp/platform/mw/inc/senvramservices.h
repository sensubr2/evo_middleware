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
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module			  *
*  File Name           :  senvramservices.h									  *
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

#define SE_NSTATUS_ERROR_BADID					((SESTATUS)1)
#define SE_NSTATUS_ERROR_INDEX					((SESTATUS)2)
#define SE_NSTATUS_ERROR_CSUM					((SESTATUS)3)
#define SE_NSTATUS_ERROR_EMPTY					((SESTATUS)4)
#define SE_NSTATUS_ERROR_NOMEM					((SESTATUS)5)

#define SE_NVRAM_HEADER_SPARE_BYTES                 (16)

typedef enum
    _SE_NVRAM_ITEM_ID_
    {
        SE_NV_VERSION = 0,							/* 0 */
		SE_NV_ENABLE_MODE,							/* 1 */
        SE_NV_CHANNEL_CHANGE_TABLE_HEADER,			/* 2 */
		SE_NV_TABLE_CHANNEL_CHANGE					/* 3 */
	}SE_NVRAM_ITEM_ID;

typedef enum
    _SE_NVRAM_ACTION_
    {
        SE_NV_PUT,
        SE_NV_GET,
        SE_NV_CLEAR
    } SE_NVRAM_ACTION;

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
		SEUBYTE	_inuse_and_checksum ;
		/* Used to reset required paramters to defaults on update version change */
		SEUBYTE	update_version		;
	} SE_NVRAM_VERSION;

typedef struct 
	_SE_NVRAM_ENABLE_MODE_
	{
		SEUBYTE		_inuse_and_checksum ;
		SEUBYTE 	enable;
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

#endif

