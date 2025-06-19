/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name     :  AppEngine
*  Task/Module Name :
*  File Name        :  PROMOSTORE.h
*  Author           :  Mohan T
*  Originated       :
*
*  Description      : Interface for promostore module.
*
*******************************************************************************/

#ifndef _PROMO_STORE_H_
#define _PROMO_STORE_H_

#define FFS_PROMO_INFO_FILE_VERSION        (2)
/*checksum mask*/
#define INUSE_BIT (0x80)
/*To hold the NULL character in the string*/
#define MAX_PROMO_URL_LEN_STORED_INC_NULL  (EPGE_MAX_PROMO_URL_LEN_STORED + 1)
/*max poster image extention length*/
#define MAX_EXTN_LEN  16
/*max length of promo URL in version 1
  in version two it is EPGE_MAX_PROMO_URL_LEN_STORED*/
#define MAX_URL_SIZE_VERSION_1 1024
/*Tags to handle various type of promo info stored in FFS.*/
typedef enum _PROMO_RECORD_TAG
{
    P_TAG_INVALID = 0,
    P_TAG_FILE_HDR = 0x01,
    P_TAG_GLB_URL = 0x02,
    P_TAG_EPG_PROMO_LIST_HDR = 0x04,
    P_TAG_EPG_PROMO_LIST = 0x08,
    P_TAG_SERVICE_PROMO_HDR = 0x10,
    P_TAG_SERVICE_PROMO = 0x20,
    P_TAG_SERVICE_PROMO_URL = 0x40,
    P_TAG_MAX = 0x80, /*add new tag above this and change this value*/
    P_TAG_ALL = 0xFF
}PROMO_RECORD_TAG;

typedef enum _PROMO_INFO_MAPPER_REASON
{
    PROMO_MAPPER_NO_CHANGE = 0x00,
    PROMO_MAPPER_VERSION_CHANGE = 0x01,
    PROMO_MAPPER_URL_LENGTH_CHANGE = 0x02,
    PROMO_MAPPER_EPG_PROMO_COUNT_CHANGE = 0x04,
    PROMO_MAPPER_SRV_PROMO_COUNT_CHANGE = 0x08
} PROMO_INFO_MAPPER_REASON;

/*16 bytes [reserved 14]*/
typedef struct _PROMO_FILE_HEADER
{
    UBYTE checksum;
    UBYTE file_version;
    USHORT epg_promo_count;
    USHORT srv_promo_count;
    USHORT url_size;
    ULONG reserved_1;
    ULONG reserved_2;
}PROMO_FILE_HEADER;

/*1036 bytes [reserved 3]*/
typedef struct _PROMO_GLOBAL_PORTAL_URL
{
    UBYTE checksum;
    UBYTE reserved_1;
    USHORT reserved_2;
    UBYTE *url;
}PROMO_GLOBAL_PORTAL_URL;

/*8 bytes [reserved 5]*/
typedef struct _PROMO_LIST_HEADER
{
    UBYTE checksum;
    UBYTE num_stored_events;
    UBYTE reserved_1;
    UBYTE reserved_2;
    ULONG reserved_3;
}PROMO_LIST_HEADER;

/*2076 bytes [reserved 9]*/
typedef struct _PROMO_LIST
{
    UBYTE checksum;
    UBYTE index;
    UBYTE type;
    UBYTE reserved_1;
    ULONG file_tag;
    UBYTE *poster_url;
    UBYTE *portal_url;
}PROMO_LIST;

/*20 bytes [reserved 7]*/
typedef struct _SERVICE_PROMO_HEADER
{
    UBYTE checksum;
    UBYTE reserved_1;
    USHORT num_stored_services;
    USHORT num_stored_urls;
    USHORT first_free_slot;
    ULONG reserved_2;
}SERVICE_PROMO_HEADER;

/*12 bytes [reserved 2]*/
typedef struct _SERVICE_PROMO
{
    UBYTE checksum;
    UBYTE reserved_1;
    USHORT service_id;
    USHORT ntwk_id;
    USHORT url_index;
    USHORT ts_id;
    USHORT reserved_2;
}SERVICE_PROMO;

/*1040 bytes [reserved 2]*/
typedef struct _SERVICE_PROMO_URL
{
    UBYTE checksum;
    UBYTE reserved_1;
    USHORT reserved_2;
    USHORT usage_services;
    USHORT reserved_3;
    UBYTE *url;
}SERVICE_PROMO_URL;

typedef struct _PROMO_INFO
{
    PROMO_FILE_HEADER *file_header;
    PROMO_GLOBAL_PORTAL_URL *glb_url;
    PROMO_LIST_HEADER *event_header;
    PROMO_LIST *promo_event;
    SERVICE_PROMO_HEADER *serv_promo_header;
    SERVICE_PROMO *serv_promo_info;
    SERVICE_PROMO_URL *serv_promo_url;
}PROMO_INFO;

typedef struct _PROMO_SERVICE
{
    USHORT  nw_id;
    USHORT srv_id;
    USHORT ts_id;
}PROMO_SERVICE;
/*******************************************************************************/

#ifdef FEATURE_PROMO_EX_SUPPORT

/*******************************************************************************
 *  Function Name : PROMOSTORE_InitGlobals
 *
 *  Description   : Function to initialise the static variables used in this module.
 *
 *  Arguments In  : void
 *
 *  Returns       : void
 *
 *******************************************************************************/
void PROMOSTORE_InitGlobals(void);

/*******************************************************************************
 *  Function Name : PROMOSTORE_Init
 *
 *  Description   : Function to initialise the cache of promo info. Data in FFS,
 *                  if present, is read and cache is populated. If FFS file not
 *                  present, it is created and cache will be populated with
 *                  default info.
 *
 *  Arguments In  : void
 *
 *  Returns       : OK - on successful initialisation
 *                  ERROR - if unsuccessful
 *
 *******************************************************************************/
STATUS PROMOSTORE_Init(void);

/*******************************************************************************
 *  Function Name : PROMOSTORE_WritePromoInfoCache
 *
 *  Description   : Function to write the promotional information in FFS with
 *                  given tag.
 *
 *  Arguments In  : PROMO_INFO *p_info - pointer to cache to be written
 *                  PROMO_RECORD_TAG tags - to specify the type of record to write
 *
 *  Returns       : OK - on successful FFS write
 *                  ERROR - on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_WritePromoInfoCache(_in_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tags);

/*******************************************************************************
 *  Function Name : PROMOSTORE_ReadPromoInfoCache
 *
 *  Description   : Function to read the promotional information stored in FFS.
 *
 *  Arguments In  : PROMO_INFO *p_info - cache pointer to populate
 *                  PROMO_RECORD_TAG tags - to specify the type of record to read
 *
 *  Returns       : OK - on successful FFS read
 *                  ERROR - on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_ReadPromoInfoCache(_out_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tags);

/*******************************************************************************
 *  Function Name : PROMOSTORE_GetStoredPromoInfo
 *
 *  Description   : Function to get the handle for accessing promo info cache.
 *
 *  Arguments In  : void
 *
 *  Returns       : PROMO_INFO *p
 *
 *******************************************************************************/
PROMO_INFO *PROMOSTORE_GetStoredPromoInfo(void);

/*******************************************************************************
 *  Function Name : PROMOSTORE_GetStorageSizeByTag
 *
 *  Description   :  Function to get the size of stored record for the storage tag.
 *
 *  Arguments In  : _in_ PROMO_RECORD_TAG tag
 *
 *  Returns       : size in ULONG
 *
 *******************************************************************************/
ULONG PROMOSTORE_GetStorageSizeByTag( _in_ PROMO_RECORD_TAG tag);

/*******************************************************************************
 *  Function Name : PROMOSTORE_RestorePromoCache
 *
 *  Description   :  Function to restore the promo info cache. To be used incase
 *                   we lost the cache information and we want to restore the old
 *                   data.
 *
 *  Arguments In  : void
 *
 *  Returns       : OK on successful restoring
 *                  ERROR on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_RestorePromoCache(void);

/*******************************************************************************
 *  Function Name : PROMOSTORE_AddPosterFile
 *
 *  Description   : Function to add the poster file to FFS
 *
 *  Arguments In  : _in_ PROMO_LIST *p_list - ptr to promo list
 *                  _in_ UBYTE type - promo type
 *                  _in_ UBYTE *file_data - data to write
 *                  _in_ ULONG file_size - size in bytes
 *
 *  Returns       : OK on successful storing
 *                  ERROR on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_AddPosterFile(_in_ PROMO_LIST *p_list, _in_ UBYTE type, _in_ UBYTE *file_data,
        _in_ ULONG file_size);

/*******************************************************************************
 *  Function Name : PROMOSTORE_RemovePosterFile
 *
 *  Description   : Function to remove the poster file from FFS
 *
 *  Arguments In  : _in_ UBYTE *url - poster url
 *                  _in_ UBYTE promo_idx - promo index
 *                  _in_ UBYTE type - promo type
 *
 *  Returns       : OK on successful removal
 *                  ERROR on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_RemovePosterFile(_in_ UBYTE *url,_in_ UBYTE promo_idx,_in_ UBYTE type);

/*******************************************************************************
 *  Function Name : PROMOSTORE_GetStoredPosterFile
 *
 *  Description   : Function to get the file info from given poster url
 *
 *  Arguments In  : _in_ UBYTE *url - poster url
 *                  _in_ UBYTE promo_idx - promo index
 *                  _in_ UBYTE type - promo type
 *                  _out_ UBYTE *file_name - poster file name
 *
 *  Returns       : OK if file exixting
 *                  ERROR on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_GetStoredPosterFile(_in_ UBYTE *url,_in_ UBYTE promo_idx,
    _in_ UBYTE type,_out_ UBYTE *file_name);

#endif/* FEATURE_PROMO_EX_SUPPORT*/

#endif /*_PROMO_STORE_H_*/


