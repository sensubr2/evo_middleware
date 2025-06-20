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
*  File Name        :  promostore.c
*  Author           :  Mohan T
*  Originated       :
*
*  Description      : Module to handle storage of promotional information.
*
*******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#ifdef FEATURE_PROMO_EX_SUPPORT

#include "apitype.h"
#include "api_ffs.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "promoinfo.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "istorage.h"
#include "promostore.h"

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_PROMOSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
/*
TODO:
1. handle various flash error status for read /write
2. Identify the scenarios for cache resetting.
3. Identify the scenarios for cache restoring.
4. Print entire data.
*/

/*******************************************************************************/

#define FFS_READ 1
#define FFS_WRITE 2

#define FFS_PROMO_INFO_FILE_NAME  ("PROMO_INFO_01.bin")
#define DECIMAL_BASE            (10)

typedef enum _PROMO_ACCESS_ERROR
{
    PROMOSTORE_NONE,
    PROMOSTORE_OK,
    PROMOSTORE_DATA_CORRUPT,
    PROMOSTORE_OPEN_ERROR,
    PROMOSTORE_READ_FAIL,
    PROMOSTORE_WRITE_FAIL,
}PROMO_ACCESS_ERROR;

#define PROMO_BYTE                          (1)
#define PROMO_SHORT                         (2)
#define PROMO_LONG                          (4)

#define PROMO_FILE_HEADER_SZ                ((PROMO_BYTE * 2) + \
                                             (PROMO_SHORT * 3) + \
                                             (PROMO_LONG * 2))

#define PROMO_GLOBAL_PORTAL_URL_FIXED_SZ    ((PROMO_BYTE * 2) + \
                                             (PROMO_SHORT))

#define PROMO_LIST_HEADER_SZ                ((PROMO_BYTE * 4) + \
                                             (PROMO_LONG))

#define PROMO_LIST_FIXED_SZ                 ((PROMO_BYTE * 2) + \
                                             (PROMO_SHORT) + \
                                             (PROMO_LONG))

#define SERVICE_PROMO_HEADER_SZ             ((PROMO_BYTE * 2) + \
                                             (PROMO_SHORT * 3) + \
                                             (PROMO_LONG))

#define SERVICE_PROMO_SZ                    ((PROMO_BYTE * 2) + \
                                             (PROMO_SHORT * 4) + \
                                             (PROMO_SHORT))

#define SERVICE_PROMO_URL_FIXED_SZ          ((PROMO_BYTE * 2) + \
                                             (PROMO_SHORT * 3))

#define PROMO_COPY(dest, src, offset, size) \
        do { \
            memcpy((void *)dest, (void *)src, (size_t)size); \
            offset += size; \
        } while (0)

/********************* file scope variables ************************************/
static PROMO_INFO *f_promo_info = NULL;

static UBYTE f_gbl_url[EPGE_MAX_PROMO_URL_LEN_STORED];
static UBYTE f_poster_url[EPGE_MAX_NUM_PROMO_EVENT][EPGE_MAX_PROMO_URL_LEN_STORED];
static UBYTE f_portal_url[EPGE_MAX_NUM_PROMO_EVENT][EPGE_MAX_PROMO_URL_LEN_STORED];
static UBYTE f_srv_url[EPGE_MAX_NUM_PROMO_SERVICE][EPGE_MAX_PROMO_URL_LEN_STORED];

static PROMO_LIST  f_promo_event[EPGE_MAX_NUM_PROMO_EVENT];
static SERVICE_PROMO  f_promo_service_list[EPGE_MAX_NUM_PROMO_SERVICE];
static SERVICE_PROMO_URL  f_promo_serv_url_list[EPGE_MAX_NUM_PROMO_SERVICE];

/*******************************************************************************/
static STATUS InitStoredInfo(_out_ PROMO_INFO *p_info);
static void InitPromoInfoCache(_out_ PROMO_INFO *p_info);
static ULONG GetPromoInfoFileSize(void);

static USHORT GetStorageSizeByTag(_in_ PROMO_RECORD_TAG tag);
static STATUS ResetPromoInfoCache(_in_ PROMO_INFO *p_info);
static BOOLEAN ValidateCheckSum(_in_ UBYTE *data, _in_ PROMO_RECORD_TAG tag);
static STATUS ReadWriteCacheByTags( _in_out_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tags,
    _in_ UBYTE ffs_action);
static STATUS WritePromoCacheToFFS(_out_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tag);
static STATUS ReadPromoCacheFromFFS(_out_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tag);
static PROMO_ACCESS_ERROR WriteToFFS(_in_ UBYTE *data, _in_ ULONG *write_size ,
    _in_ ULONG *offset);
static PROMO_ACCESS_ERROR ReadFromFFS(_out_ UBYTE *data,_in_ ULONG *read_size ,
    _in_ ULONG *offset, _in_ PROMO_RECORD_TAG tag);

static void ExtractPromoInfoFromBuffer(_out_ PROMO_INFO *p_info, _in_ UBYTE *data,
    _in_ PROMO_RECORD_TAG tag);
static void PopulateBufferWithPromoInfo(_in_ PROMO_INFO *p_info, _out_ UBYTE *data,
    _in_ PROMO_RECORD_TAG tag);

static void BufferToPromoInfoHeader(_out_ PROMO_FILE_HEADER *fl_hdr,
    _in_ UBYTE *data);
static void BufferToGlobalURL(_out_ PROMO_GLOBAL_PORTAL_URL *glb_url,
    _in_ UBYTE *data);
static void BufferToPromoListHeader(_out_ PROMO_LIST_HEADER *P_list_hdr,
    _in_ UBYTE *data);
static void BufferToPromoList(_out_ PROMO_LIST *p_list, _in_ UBYTE *data);
static void BufferToServicePromoHeader(_out_ SERVICE_PROMO_HEADER  *srv_p_hdr,
    _in_ UBYTE *data);
static void BufferToServicePromo(_out_ SERVICE_PROMO  *p_srv_promo,
    _in_ UBYTE *data);
static void BufferToServicePromoURL(_out_ SERVICE_PROMO_URL  *p_srvpromo_url,
    _in_ UBYTE *data);

static void PromoInfoHeaderToBuffer(_in_ PROMO_FILE_HEADER *fl_hdr,
    _out_ UBYTE *data);
static void GlobalURLToBuffer(_in_ PROMO_GLOBAL_PORTAL_URL *glb_url,
    _out_ UBYTE *data);
static void PromoListHeaderToBuffer(_in_ PROMO_LIST_HEADER *P_list_hdr,
    _out_ UBYTE *data);
static void PromoListToBuffer(_in_ PROMO_LIST *p_list, _out_ UBYTE *data);
static void ServicePromoHeaderToBuffer(_in_ SERVICE_PROMO_HEADER  *srv_p_hdr,
    _out_ UBYTE *data);
static void ServicePromoToBuffer(_in_ SERVICE_PROMO  *p_srv_promo,
    _out_ UBYTE *data);
static void ServicePromoURLToBuffer(_in_ SERVICE_PROMO_URL  *p_srvpromo_url,
    _out_ UBYTE *data);

static STATUS CreateFileName(_in_ UBYTE *poster_url, _in_ UBYTE promo_idx,
    _in_ UBYTE promo_type, _out_ UBYTE *file_name);

static STATUS RetreiveFileExtnFromURL(_in_ UBYTE *poster_url,  _out_ UBYTE *file_name);

static STATUS WritePosterFileToFFS(_in_ UBYTE *file_data, _in_ UBYTE *file_name,
        _in_ ULONG write_size);
static void ExecuteMapper(void);
void PROMOSTORE_PrintPromos(void);

/*******************************************************************************
 *  Function Name : PROMOSTORE_InitGlobals
 *  Description   : Function to initialise the static variables used in this module.
 *  Arguments In  : void
 *  Returns       : void
 *******************************************************************************/
void PROMOSTORE_InitGlobals(void)
{
    USHORT idx = 0;

    static PROMO_INFO promo_info;
    static PROMO_FILE_HEADER fl_hdr;
    static PROMO_GLOBAL_PORTAL_URL glb_url;
    static PROMO_LIST_HEADER promo_event_hdr;
    static SERVICE_PROMO_HEADER promo_info_hdr;

    EPGE_DBG(("PROMOSTORE_InitGlobals: start."));

    memset(&promo_info, 0, sizeof(promo_info));
    memset(&fl_hdr, 0, sizeof(fl_hdr));
    memset(&glb_url, 0, sizeof(glb_url));
    memset(&promo_info_hdr, 0, sizeof(promo_info_hdr));
    memset(&promo_event_hdr, 0, sizeof(promo_event_hdr));

    glb_url.url = f_gbl_url;
    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_EVENT; idx++)
    {
        f_promo_event[idx].poster_url = &f_poster_url[idx][0];
        f_promo_event[idx].portal_url = &f_portal_url[idx][0];
    }
    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_SERVICE; idx++)
    {
        f_promo_serv_url_list[idx].url = &f_srv_url[idx][0];
    }

    promo_info.file_header = &fl_hdr;
    promo_info.glb_url = &glb_url;
    promo_info.event_header = &promo_event_hdr;
    promo_info.serv_promo_header = &promo_info_hdr;

    promo_info.promo_event = &f_promo_event[0];
    promo_info.serv_promo_info = &f_promo_service_list[0];
    promo_info.serv_promo_url = &f_promo_serv_url_list[0];
    InitPromoInfoCache(&promo_info);

#ifdef _DEBUG
    {
        ULONG static_variable_size = 0;

        static_variable_size += sizeof(PROMO_INFO);
        static_variable_size += sizeof(PROMO_FILE_HEADER);
        static_variable_size += sizeof(PROMO_GLOBAL_PORTAL_URL);
        EPGE_DBG(("PROMOSTORE_InitGlobals: Total Static Variable Size Used = [%lu]"
            " bytes [%ld] KB", static_variable_size, static_variable_size/1024));
    }
#endif

    f_promo_info = &promo_info;

}

/*******************************************************************************
 *  Function Name : PROMOSTORE_Init
 *  Description   : Function to initialise the cache of promo info. Data in FFS,
 *                  if present, is read and cache is populated. If FFS file not
 *                  present, it is created and cache will be populated with
 *                  default info.
 *  Arguments In  : void
 *  Returns       : OK - on successful initialisation
 *                  ERROR - if unsuccessful
 *******************************************************************************/
STATUS PROMOSTORE_Init(void)
{
    STATUS ret = ERROR;

    EPGE_DBG(("PROMOSTORE_Init: start."));
    ret = InitStoredInfo(f_promo_info);
    if (ret == OK)
    {
        ExecuteMapper();
        InitPromoInfoCache(f_promo_info);
        ret = PROMOSTORE_ReadPromoInfoCache(f_promo_info, P_TAG_ALL);
    }
    else
    {
        f_promo_info = NULL;
        EPGE_ERROR_DBG(("Failed to initialize stored promo info"));
    }

    EPGE_DBG(("PROMOSTORE_Init: return [%d]", ret));

    return ret;
}

/*******************************************************************************
 *  Function Name : PROMOSTORE_WritePromoInfoCache
 *  Description   : Function to write the promotional information in FFS with
 *                  given tag.
 *  Arguments In  : PROMO_INFO *p_info - pointer to cache to be written
 *                  PROMO_RECORD_TAG tags - to specify the type of record to write
 *  Returns       : OK - on successful FFS write
 *                  ERROR - on failure
 *******************************************************************************/
STATUS PROMOSTORE_WritePromoInfoCache(_in_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tags)
{
    STATUS ret = ERROR;

    EPGE_DBG(("PROMOSTORE_WritePromoInfoCache: start."));
    ret = ReadWriteCacheByTags(p_info, tags, FFS_WRITE);

    EPGE_DBG(("PROMOSTORE_WritePromoInfoCache: return[%d]", ret));
    return ret;
}

/*******************************************************************************
 *  Function Name : PROMOSTORE_AddPosterFile
 *
 *  Description   : Function to add the poster file to FFS
 *
 *  Arguments In  : _in_ PROMO_LIST *p_list - ptr to promo list
 *                  _in_ UBYTE promo_type - promo type
 *                  _in_ UBYTE *file_data - data to write
 *                  _in_ ULONG file_size - size in bytes
 *
 *  Returns       : OK on successful storing
 *                  ERROR on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_AddPosterFile(_in_ PROMO_LIST   *p_list, _in_ UBYTE promo_type,
        _in_ UBYTE *file_data, _in_ ULONG file_size)
{
    STATUS status = ERROR;
    UBYTE  file_name[EPGE_MAX_PROMO_URL_LEN_STORED] = {0};

    EPGE_DBG(("PROMOSTORE_AddPosterFile: start."));

    status = CreateFileName(p_list->poster_url, p_list->index, promo_type, file_name);
    status |= WritePosterFileToFFS(file_data, file_name, file_size);

    EPGE_DBG(("PROMOSTORE_AddPosterFile: return[%d]", status));

    return status;
}

/*******************************************************************************
 *  Function Name : PROMOSTORE_RemovePosterFile
 *
 *  Description   : Function to remove the poster file from FFS
 *
 *  Arguments In  : _in_ UBYTE *url - poster url
 *                  _in_ UBYTE promo_idx - promo index
 *                  _in_ UBYTE promo_type - promo type
 *
 *  Returns       : OK on successful removal
 *                  ERROR on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_RemovePosterFile(_in_ UBYTE *url, _in_ UBYTE promo_idx,_in_ UBYTE promo_type)
{
    STATUS status = ERROR;
    FFS_ERROR ffs_status = FFS_ERR_PARAMETER;
    UBYTE  file_name[EPGE_MAX_PROMO_URL_LEN_STORED] = {0};

    if (OK == PROMOSTORE_GetStoredPosterFile(url, promo_idx, promo_type, file_name))
    {
        ffs_status = ENGAPIStorageDeleteFile(file_name);

        if (ffs_status == FFS_ERR_OK)
        {
            status = OK;
        }
    }

    EPGE_DBG(("PROMOSTORE_RemovePosterFile: return[%d]", status));
    return status;
}

/*******************************************************************************
 *  Function Name : PROMOSTORE_GetStoredPosterFile
 *
 *  Description   : Function to get the file info from given poster url
 *
 *  Arguments In  : _in_ UBYTE *url - poster url
 *                  _in_ UBYTE promo_idx - promo index
 *                  _in_ UBYTE promo_type - promo type
 *                  _out_ UBYTE *file_name - poster file name
 *
 *  Returns       : OK if file exixting
 *                  ERROR on failure
 *
 *******************************************************************************/
STATUS PROMOSTORE_GetStoredPosterFile(_in_ UBYTE *url, _in_ UBYTE promo_idx,_in_ UBYTE promo_type,
    _out_ UBYTE *file_name)
{
    FFS_ERROR ffs_status = FFS_ERR_PARAMETER;
    ULONG file_id = 0;
    STATUS status = ERROR;

    status = CreateFileName(url, promo_idx, promo_type, file_name);
    if (OK == status)
    {
        ffs_status = ENGAPIStorageGetFile(file_name, O_RDONLY, 0, FALSE, &file_id);
        EPGE_DBG(("PROMOSTORE_GetStoredPosterFile::ENGAPIStorageGetFile  filename:%s, ffs_status = %d",
            file_name, ffs_status));

        if (ffs_status == FFS_ERR_OK)
        {
            ENGAPIStorageCloseFile(file_id);
            status = OK;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        EPGE_DBG(("PROMOSTORE_GetStoredPosterFile:: Invalid or NULL URL "));
    }

    EPGE_DBG(("PROMOSTORE_GetStoredPosterFile: return[%d]", status));
    return status;
}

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
STATUS PROMOSTORE_ReadPromoInfoCache(_out_ PROMO_INFO *p_info,_in_ PROMO_RECORD_TAG tags)
{
    STATUS ret = ERROR;

    EPGE_DBG(("PROMOSTORE_ReadPromoInfoCache: start."));

    ret = ReadWriteCacheByTags(p_info, tags, FFS_READ);

    EPGE_DBG(("PROMOSTORE_ReadPromoInfoCache: ret [%d]", ret));
    return ret;
}

/*******************************************************************************
 *  Function Name : PROMOSTORE_GetStoredPromoInfo
 *
 *  Description   : Function to get the handle for promo info cache.
 *
 *  Arguments In  : void
 *
 *  Returns       : PROMO_INFO *p
 *
 *******************************************************************************/
PROMO_INFO *PROMOSTORE_GetStoredPromoInfo(void)
{
    return f_promo_info;
}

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
ULONG PROMOSTORE_GetStorageSizeByTag( _in_ PROMO_RECORD_TAG tag)
{
    ULONG size = 0;

    size = GetStorageSizeByTag(tag);
    EPGE_DBG(("PROMOSTORE_GetStorageSizeByTag:tag[%lu] size[%lu]", tag, size));

    return size;
}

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
STATUS PROMOSTORE_RestorePromoCache(void)
{
    STATUS ret = ERROR;

    EPGE_DBG(("PROMOSTORE_RestorePromoCache: start."));

    InitPromoInfoCache(f_promo_info);
    ret = PROMOSTORE_ReadPromoInfoCache(f_promo_info, P_TAG_ALL);

    EPGE_DBG(("PROMOSTORE_RestorePromoCache: return [%d].", ret));
    return ret;
}

/***********************Static Functions ***************************************/
static STATUS InitStoredInfo(_out_ PROMO_INFO *p_info)
{
    STATUS status = ERROR;
    ULONG file_id = 0;
    ULONG file_size = 0;
    FFS_ERROR ffs_status = FFS_ERR_OK;

    EPGE_DBG(("InitStoredInfo:"));
    file_size = GetPromoInfoFileSize();
    ffs_status = ENGAPIStorageGetFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME, O_RDONLY,
        file_size, FALSE, &file_id);

    switch (ffs_status)
    {
    case FFS_ERR_OK:
        EPGE_DBG(("InitStoredInfo: File [%s] Already present", FFS_PROMO_INFO_FILE_NAME));
        ENGAPIStorageCloseFile(file_id);
        status = OK;
        break;
    case FFS_ERR_FILE_NOT_FOUND:
        ffs_status = ENGAPIStorageGetFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME, O_WRONLY,
            file_size, TRUE, &file_id);

        EPGE_DBG(("InitStoredInfo: created new File [%s] file_size[%lu]",
            FFS_PROMO_INFO_FILE_NAME, file_size));

        if (ffs_status == FFS_ERR_OK)
        {
            ENGAPIStorageCloseFile(file_id);
            InitPromoInfoCache(p_info);
            status = ReadWriteCacheByTags(p_info, P_TAG_ALL, FFS_WRITE);

            if (status != OK)
            {
                EPGE_FATAL_DBG(("InitStoredInfo: Failed to write file in FFS. "
                    "file_size[%lu]", file_size));
            }
        }
        else
        {
            EPGE_FATAL_DBG(("InitStoredInfo: Failed to create file in FFS."
                " file_size[%lu]", file_size));
            status = ERROR;
        }
        break;
    default:
        EPGE_ERROR_DBG(("InitStoredInfo: ffs_status [%d]", ffs_status));
        break;
    }

    EPGE_DBG(("InitStoredInfo: return [%d]", status));
    return status;
}

static ULONG GetPromoInfoFileSize(void)
{
    ULONG file_size = 0;

    /*CAUTION:Allocating larger file size for near future implementation in TC*/
    file_size = GetStorageSizeByTag(P_TAG_FILE_HDR);
    file_size += GetStorageSizeByTag(P_TAG_GLB_URL);
    file_size += GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR);
    file_size += GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST);
    file_size += GetStorageSizeByTag(P_TAG_SERVICE_PROMO_HDR);
    file_size += GetStorageSizeByTag(P_TAG_SERVICE_PROMO);
    file_size += GetStorageSizeByTag(P_TAG_SERVICE_PROMO_URL);

    EPGE_DBG(("GetPromoInfoFileSize: file_size [%lu]", file_size));

    return file_size;
}

static void InitPromoInfoCache(PROMO_INFO *p_info)
{
    EPGE_DBG(("InitPromoInfoCache"));
    /*reset inuse bit */
    p_info->file_header->checksum &= (~INUSE_BIT);
    p_info->file_header->file_version = FFS_PROMO_INFO_FILE_VERSION;
    p_info->file_header->epg_promo_count = EPGE_MAX_NUM_PROMO_EVENT;
    p_info->file_header->srv_promo_count = EPGE_MAX_NUM_PROMO_SERVICE;
    p_info->file_header->url_size = EPGE_MAX_PROMO_URL_LEN_STORED;

    p_info->glb_url->checksum &= (~INUSE_BIT);
    p_info->glb_url->url[0] = '\0';

    p_info->event_header->num_stored_events = 0;
    p_info->event_header->checksum &= (~INUSE_BIT);
    p_info->promo_event->checksum &= (~INUSE_BIT);
    p_info->serv_promo_header->checksum  &= (~INUSE_BIT);
    p_info->serv_promo_header->num_stored_services = 0;
    p_info->serv_promo_header->num_stored_urls = 0;
    p_info->serv_promo_info->checksum &= (~INUSE_BIT);
    p_info->serv_promo_url->checksum &= (~INUSE_BIT);
}

static STATUS ReadWriteCacheByTags(_in_out_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tags,
    _in_ UBYTE ffs_action)
{
    ULONG rw_tag = 0;
    STATUS ret = OK;

    rw_tag = P_TAG_FILE_HDR;

    EPGE_DBG(("ReadWriteCacheByTags: tags[0x%lx]", tags));
    while (rw_tag != P_TAG_MAX)
    {
        if (tags & rw_tag)
        {
            switch (ffs_action)
            {
            case FFS_READ:
                ret = ReadPromoCacheFromFFS(p_info, rw_tag);
                break;
            case FFS_WRITE:
                ret = WritePromoCacheToFFS(p_info, rw_tag);
                break;
            default:
                break;
            }
            /*resetting the handled tag from the mask*/
            tags &= (~rw_tag);
        }
        if ((ret == OK) && (tags != P_TAG_INVALID))
        {
            rw_tag = rw_tag << 1;
        }
        else
            break;
    }

    return ret;
}

static STATUS ReadPromoCacheFromFFS(_out_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tag)
{
    PROMO_ACCESS_ERROR status = 0;
    UBYTE *data = NULL;
    ULONG read_size = 0;
    ULONG offset = 0;
    STATUS ret = ERROR;

    EPGE_DBG(("ReadPromoCacheFromFFS: tag[0x%x]", tag));
    switch (tag)
    {
    case P_TAG_FILE_HDR:
        read_size = GetStorageSizeByTag(tag);
        offset = 0;
        break;
    case P_TAG_GLB_URL:
        read_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR);
        break;
    case P_TAG_EPG_PROMO_LIST_HDR:
        read_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL);
        break;
    case P_TAG_EPG_PROMO_LIST:
        read_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR);
        break;
    case P_TAG_SERVICE_PROMO_HDR:
        read_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR) + GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST);
        break;
    case P_TAG_SERVICE_PROMO:
        read_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR) + GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST) +
            GetStorageSizeByTag(P_TAG_SERVICE_PROMO_HDR);
        break;
    case P_TAG_SERVICE_PROMO_URL:
        read_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR) + GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST) +
            GetStorageSizeByTag(P_TAG_SERVICE_PROMO_HDR) + GetStorageSizeByTag(P_TAG_SERVICE_PROMO);
        break;
    default:
        break;
    }

    data =(UBYTE *)APIMalloc(read_size);

    if (data != NULL)
    {
        memset(data, 0, read_size);
        status = ReadFromFFS(data, &read_size, &offset, tag);

        /*TODO: Handle maximum error cases and corrective action to be defined*/
        switch (status)
        {
        case PROMOSTORE_OK:
            ExtractPromoInfoFromBuffer(p_info, data, tag);
            ret = OK;
            break;
        case PROMOSTORE_DATA_CORRUPT:
            ResetPromoInfoCache(p_info);
            break;
        case PROMOSTORE_OPEN_ERROR:
        case PROMOSTORE_READ_FAIL:
            break;
        default:
            break;
        }
        APIFree(data);
    }
    else
    {
        EPGE_ERROR_DBG(("ReadPromoCacheFromFFS: Memory allocation failed. "
            "size[%lu]", read_size));
        ret = ERROR;
    }

    EPGE_DBG(("ReadPromoCacheFromFFS: returns [%d]", ret));
    return ret;
}

static STATUS WritePromoCacheToFFS(_out_ PROMO_INFO *p_info, _in_ PROMO_RECORD_TAG tag)
{
    PROMO_ACCESS_ERROR status = PROMOSTORE_NONE;
    UBYTE *data = NULL;
    ULONG write_size = 0;
    ULONG offset = 0;
    STATUS ret = ERROR;

    EPGE_DBG(("WritePromoCacheToFFS: tag[0x%x]", tag));

    switch (tag)
    {
    case P_TAG_FILE_HDR:
        write_size = GetStorageSizeByTag(tag);
        offset = 0;
        break;

    case P_TAG_GLB_URL:
        write_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR);
        break;

    case P_TAG_EPG_PROMO_LIST_HDR:
        write_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL);
        break;

    case P_TAG_EPG_PROMO_LIST:
        write_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR);
        break;

    case P_TAG_SERVICE_PROMO_HDR:
        write_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR) + GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST);
        break;

    case P_TAG_SERVICE_PROMO:
        write_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR) + GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST) +
            GetStorageSizeByTag(P_TAG_SERVICE_PROMO_HDR);
        break;

    case P_TAG_SERVICE_PROMO_URL:
        write_size = GetStorageSizeByTag(tag);
        offset = GetStorageSizeByTag(P_TAG_FILE_HDR) + GetStorageSizeByTag(P_TAG_GLB_URL) +
            GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST_HDR) + GetStorageSizeByTag(P_TAG_EPG_PROMO_LIST) +
            GetStorageSizeByTag(P_TAG_SERVICE_PROMO_HDR) + GetStorageSizeByTag(P_TAG_SERVICE_PROMO);
        break;

    default:
        break;
    }

    data = (UBYTE *)APIMalloc(write_size);

    if (data != NULL)
    {
        memset(data, 0, write_size);
        PopulateBufferWithPromoInfo(p_info, data, tag);
        status = WriteToFFS(data, &write_size, &offset);

        /*TODO: Handle maximum error cases and corrective action to be defined*/
        switch (status)
        {
        case PROMOSTORE_OK:
            ret = OK;
            break;
        case PROMOSTORE_WRITE_FAIL:
            InitPromoInfoCache(p_info);
            break;
        case PROMOSTORE_OPEN_ERROR:
            break;
        default:
            break;
        }
        APIFree(data);
    }
    else
    {
        EPGE_ERROR_DBG(("WritePromoCacheToFFS: Memory allocation failed. size[%lu]",
            write_size));
    }

    EPGE_DBG(("WritePromoCacheToFFS: returns [%d]", ret));
    return ret;
}

static STATUS WritePosterFileToFFS(_in_ UBYTE *file_data, _in_ UBYTE *file_name,
    _in_ ULONG write_size)
{
    STATUS ret = ERROR;
    FFS_ERROR ffs_status = FFS_ERR_NOT_SUPPORTED;
    ULONG file_id = 0;
    PROMO_ACCESS_ERROR p_status = PROMOSTORE_NONE;

     EPGE_DBG(("WritePosterFileToFFS: start.file_name=%s  write_size =%d ", file_name, write_size));

    ffs_status = ENGAPIStorageGetFile((UBYTE*)file_name, O_WRONLY,
                    write_size, TRUE, &file_id);

    if (ffs_status == FFS_ERR_OK)
    {
        ffs_status = ENGAPIStorageWriteFile(file_id, 0, file_data, write_size);
        if (ffs_status == FFS_ERR_OK)
        {
            p_status = PROMOSTORE_OK;
            EPGE_DBG(("WriteToFFS: FFS write success"));
        }
        else
        {
            p_status = PROMOSTORE_WRITE_FAIL;
            EPGE_ERROR_DBG(("WriteToFFS: Failed to write. ffs_status[%d] size[%lu]",
                ffs_status, write_size));
        }
        ENGAPIStorageCloseFile(file_id);
    }
    EPGE_DBG(("WritePosterFileToFFS: return[%d]", ret));
    return ret;
}

static PROMO_ACCESS_ERROR ReadFromFFS(_out_ UBYTE *data, _in_ ULONG *read_size,
    _in_ ULONG *offset, _in_ PROMO_RECORD_TAG tag)
{
    ULONG file_id = 0;
    FFS_ERROR ffs_status = FFS_ERR_NOT_SUPPORTED;
    PROMO_ACCESS_ERROR p_status = PROMOSTORE_NONE;

    EPGE_DBG(("ReadFromFFS: tag[0x%x]", tag));

    ffs_status = ENGAPIStorageGetFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME, O_RDONLY,
                    0, FALSE, &file_id);

    if (ffs_status == FFS_ERR_OK)
    {
        ffs_status = ENGAPIStorageReadFile(file_id, *offset, data, read_size);

        if (ffs_status == FFS_ERR_OK)
        {
            p_status = PROMOSTORE_OK;
            EPGE_DBG(("ReadFromFFS: reading File success"));
        }
        else
        {
            EPGE_ERROR_DBG(("ReadFromFFS: Failed to read file: file_id[%lu]"
                " offset[%lu] size[%lu] ffs_status[%lu]", file_id, *offset,
                *read_size, ffs_status));
            p_status = PROMOSTORE_READ_FAIL;
        }

        ENGAPIStorageCloseFile(file_id);
    }
    else
    {
        EPGE_ERROR_DBG(("ReadFromFFS: Failed to open file. ffs_status[0x%x]",
            ffs_status));
        p_status = PROMOSTORE_OPEN_ERROR;
    }

    if (p_status == PROMOSTORE_OK)
    {
        if (!ValidateCheckSum(data, tag))
        {
            EPGE_ERROR_DBG(("ReadFromFFS: Checksum validation failed. Data corrupted"));
            p_status = PROMOSTORE_DATA_CORRUPT;
        }
    }

    EPGE_DBG(("ReadFromFFS: returns PROMO_ACCESS_ERROR[0x%x]", p_status));
    return p_status;
}

static PROMO_ACCESS_ERROR WriteToFFS(_in_ UBYTE *data, _in_ ULONG *write_size,
    _in_ ULONG *offset)
{
    ULONG file_id = 0;
    FFS_ERROR ffs_status = FFS_ERR_NOT_SUPPORTED;
    PROMO_ACCESS_ERROR p_status;

    ffs_status = ENGAPIStorageGetFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME, O_WRONLY,
                    0, FALSE, &file_id);

    if (ffs_status == FFS_ERR_OK)
    {
        ffs_status = ENGAPIStorageWriteFile(file_id, *offset, data, *write_size);
        if (ffs_status == FFS_ERR_OK)
        {
            p_status = PROMOSTORE_OK;
            EPGE_DBG(("WriteToFFS: FFS write success"));
        }
        else
        {
            p_status = PROMOSTORE_WRITE_FAIL;
            EPGE_ERROR_DBG(("WriteToFFS: Failed to write. ffs_status[%d] size[%lu]",
                ffs_status, *write_size));
        }
        ENGAPIStorageCloseFile(file_id);
    }
    else
    {
        EPGE_ERROR_DBG(("WriteToFFS: Failed to open file. ffs_status[0x%x]",
            ffs_status));
        p_status = PROMOSTORE_OPEN_ERROR;
    }

    EPGE_DBG(("WriteToFFS: returns PROMO_ACCESS_ERROR[0x%x]", p_status));
    return p_status;
}

static void ExtractPromoInfoFromBuffer(_out_ PROMO_INFO *p_info, _in_ UBYTE *data,
    _in_ PROMO_RECORD_TAG tag)
{
    switch (tag)
    {
    case P_TAG_FILE_HDR:
        BufferToPromoInfoHeader(p_info->file_header, data);
        break;
    case P_TAG_GLB_URL:
        BufferToGlobalURL(p_info->glb_url, data);
        break;
    case P_TAG_EPG_PROMO_LIST_HDR:
        BufferToPromoListHeader(p_info->event_header, data);
        break;
    case P_TAG_EPG_PROMO_LIST:
        BufferToPromoList(p_info->promo_event, data);
        break;
    case P_TAG_SERVICE_PROMO_HDR:
        BufferToServicePromoHeader(p_info->serv_promo_header, data);
        break;
    case P_TAG_SERVICE_PROMO:
        BufferToServicePromo(p_info->serv_promo_info, data);
        break;
    case P_TAG_SERVICE_PROMO_URL:
        BufferToServicePromoURL(p_info->serv_promo_url, data);
        break;
    default:
        EPGE_DBG(("ExtractPromoInfoFromBuffer: Invalid tag type"));
        break;
    }
}

static void PopulateBufferWithPromoInfo(_in_ PROMO_INFO *p_info, _out_ UBYTE *data,
    _in_ PROMO_RECORD_TAG tag)
{
    switch (tag)
    {
    case P_TAG_FILE_HDR:
        PromoInfoHeaderToBuffer(p_info->file_header, data);
        break;
    case P_TAG_GLB_URL:
        GlobalURLToBuffer(p_info->glb_url, data);
        break;
    case P_TAG_EPG_PROMO_LIST_HDR:
        PromoListHeaderToBuffer(p_info->event_header, data);
        break;
    case P_TAG_EPG_PROMO_LIST:
        PromoListToBuffer(p_info->promo_event, data);
        break;
    case P_TAG_SERVICE_PROMO_HDR:
        ServicePromoHeaderToBuffer(p_info->serv_promo_header, data);
        break;
    case P_TAG_SERVICE_PROMO:
        ServicePromoToBuffer(p_info->serv_promo_info, data);
        break;
    case P_TAG_SERVICE_PROMO_URL:
        ServicePromoURLToBuffer(p_info->serv_promo_url, data);
        break;
    default:
        EPGE_DBG(("PopulateBufferWithPromoInfo: Invalid tag type"));
        break;
    }
}

static void BufferToPromoInfoHeader(_out_ PROMO_FILE_HEADER *fl_hdr,
    _in_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY(&(fl_hdr->checksum), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(fl_hdr->file_version), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(fl_hdr->epg_promo_count), (data + offset), offset, PROMO_SHORT);
    PROMO_COPY(&(fl_hdr->srv_promo_count), (data + offset), offset, PROMO_SHORT);
    PROMO_COPY(&(fl_hdr->url_size), (data + offset), offset, PROMO_SHORT);
    PROMO_COPY(&(fl_hdr->reserved_1), (data + offset), offset, PROMO_LONG);
    PROMO_COPY(&(fl_hdr->reserved_2), (data + offset), offset, PROMO_LONG);
}

static void BufferToGlobalURL(_out_ PROMO_GLOBAL_PORTAL_URL *glb_url,
    _in_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY(&(glb_url->checksum), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(glb_url->reserved_1), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(glb_url->reserved_2), (data + offset), offset, PROMO_SHORT);
    PROMO_COPY((glb_url->url), (data + offset), offset, PROMO_BYTE * f_promo_info->file_header->url_size);
}


static void BufferToPromoListHeader(_out_ PROMO_LIST_HEADER *p_list_hdr,
    _in_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY(&(p_list_hdr->checksum), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(p_list_hdr->num_stored_events), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(p_list_hdr->reserved_1), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(p_list_hdr->reserved_2), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(p_list_hdr->reserved_3), (data + offset), offset, PROMO_LONG);
}


static void BufferToPromoList(_out_ PROMO_LIST *p_list, _in_ UBYTE *data)
{
    USHORT offset = 0;
    USHORT  idx = 0;


    for (idx = 0; idx < f_promo_info->file_header->epg_promo_count; ++idx)
    {
        PROMO_COPY(&(p_list[idx].checksum), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_list[idx].index), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_list[idx].type), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_list[idx].reserved_1), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_list[idx].file_tag), (data + offset), offset, PROMO_LONG);
        PROMO_COPY((p_list[idx].poster_url), (data + offset), offset,
            PROMO_BYTE * f_promo_info->file_header->url_size);
        PROMO_COPY((p_list[idx].portal_url), (data + offset), offset,
            PROMO_BYTE * f_promo_info->file_header->url_size);
    }
}


static void BufferToServicePromoHeader(_out_ SERVICE_PROMO_HEADER  *srv_p_hdr,
    _in_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY(&(srv_p_hdr->checksum), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(srv_p_hdr->reserved_1), (data + offset), offset, PROMO_BYTE);
    PROMO_COPY(&(srv_p_hdr->num_stored_services), (data + offset), offset, PROMO_SHORT);
    PROMO_COPY(&(srv_p_hdr->num_stored_urls), (data + offset), offset, PROMO_SHORT);
    PROMO_COPY(&(srv_p_hdr->first_free_slot), (data + offset), offset, PROMO_SHORT);
    PROMO_COPY(&(srv_p_hdr->reserved_2), (data + offset), offset, PROMO_LONG);
}


static void BufferToServicePromo(_out_ SERVICE_PROMO  *p_srv_promo,
    _in_ UBYTE *data)
{
    USHORT offset = 0;
    USHORT idx = 0;

    for (idx = 0; idx < f_promo_info->file_header->srv_promo_count; ++idx)
    {
        PROMO_COPY(&(p_srv_promo[idx].checksum), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_srv_promo[idx].reserved_1), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_srv_promo[idx].service_id), (data + offset), offset, PROMO_SHORT);
        PROMO_COPY(&(p_srv_promo[idx].ntwk_id), (data + offset), offset, PROMO_SHORT);
        PROMO_COPY(&(p_srv_promo[idx].url_index), (data + offset), offset, PROMO_SHORT);
        PROMO_COPY(&(p_srv_promo[idx].ts_id), (data + offset), offset, PROMO_SHORT);
        PROMO_COPY(&(p_srv_promo[idx].reserved_2), (data + offset), offset, PROMO_SHORT);
    }
}


static void BufferToServicePromoURL(_out_ SERVICE_PROMO_URL  *p_srvpromo_url,
    _in_ UBYTE *data)
{
    USHORT offset = 0;
    USHORT idx = 0;

    for (idx = 0; idx < f_promo_info->file_header->srv_promo_count; ++idx)
    {
        PROMO_COPY(&(p_srvpromo_url[idx].checksum), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_srvpromo_url[idx].reserved_1), (data + offset), offset, PROMO_BYTE);
        PROMO_COPY(&(p_srvpromo_url[idx].reserved_2), (data + offset), offset, PROMO_SHORT);
        PROMO_COPY(&(p_srvpromo_url[idx].usage_services), (data + offset), offset, PROMO_SHORT);
        PROMO_COPY(&(p_srvpromo_url[idx].reserved_3), (data + offset), offset, PROMO_SHORT);
        PROMO_COPY((p_srvpromo_url[idx].url), (data + offset), offset,
            PROMO_BYTE * f_promo_info->file_header->url_size);
    }
}

static void PromoInfoHeaderToBuffer(_in_ PROMO_FILE_HEADER *fl_hdr,
    _out_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY((data + offset), &(fl_hdr->checksum), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(fl_hdr->file_version), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(fl_hdr->epg_promo_count), offset, PROMO_SHORT);
    PROMO_COPY((data + offset), &(fl_hdr->srv_promo_count), offset, PROMO_SHORT);
    PROMO_COPY((data + offset), &(fl_hdr->url_size), offset, PROMO_SHORT);
    PROMO_COPY((data + offset), &(fl_hdr->reserved_1), offset, PROMO_LONG);
    PROMO_COPY((data + offset), &(fl_hdr->reserved_2), offset, PROMO_LONG);

    fl_hdr->checksum = (fl_hdr->checksum & INUSE_BIT) | CheckSum(data, offset);
    offset = 0;
    PROMO_COPY((data + offset), &(fl_hdr->checksum), offset, PROMO_BYTE);
}


static void GlobalURLToBuffer(_in_ PROMO_GLOBAL_PORTAL_URL *glb_url,
    _out_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY((data + offset), &(glb_url->checksum), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(glb_url->reserved_1), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(glb_url->reserved_2), offset, PROMO_SHORT);
    PROMO_COPY((data + offset), (glb_url->url), offset,
        PROMO_BYTE * f_promo_info->file_header->url_size);

    glb_url->checksum = (glb_url->checksum & INUSE_BIT) | CheckSum(data, offset);
    offset = 0;
    PROMO_COPY((data + offset), &(glb_url->checksum), offset, PROMO_BYTE);
}


static void PromoListHeaderToBuffer(_in_ PROMO_LIST_HEADER *p_list_hdr,
    _out_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY((data + offset), &(p_list_hdr->checksum), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(p_list_hdr->num_stored_events), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(p_list_hdr->reserved_1), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(p_list_hdr->reserved_2), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(p_list_hdr->reserved_3), offset, PROMO_LONG);

    p_list_hdr->checksum = (p_list_hdr->checksum & INUSE_BIT) | CheckSum(data, offset);
    offset = 0;
    PROMO_COPY((data + offset), &(p_list_hdr->checksum), offset, PROMO_BYTE);
}


static void PromoListToBuffer(_in_ PROMO_LIST *p_list, _out_ UBYTE *data)
{
    USHORT offset = 0;
    USHORT chsum_offset = 0;
    USHORT  idx = 0;

    for (idx = 0; idx < f_promo_info->file_header->epg_promo_count; ++idx)
    {
        chsum_offset = offset;
        PROMO_COPY((data + offset), &(p_list[idx].checksum), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_list[idx].index), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_list[idx].type), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_list[idx].reserved_1), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_list[idx].file_tag), offset, PROMO_LONG);
        PROMO_COPY((data + offset), (p_list[idx].poster_url),
            offset, PROMO_BYTE * f_promo_info->file_header->url_size);
        PROMO_COPY((data + offset), (p_list[idx].portal_url),
            offset, PROMO_BYTE * f_promo_info->file_header->url_size);

        p_list[idx].checksum = (p_list[idx].checksum & INUSE_BIT) | CheckSum(data+chsum_offset,
            (USHORT)(offset-chsum_offset));
        PROMO_COPY((data + chsum_offset), &(p_list[idx].checksum), chsum_offset, PROMO_BYTE);
    }
}


static void ServicePromoHeaderToBuffer(_in_ SERVICE_PROMO_HEADER  *srv_p_hdr,
    _out_ UBYTE *data)
{
    USHORT offset = 0;

    PROMO_COPY((data + offset), &(srv_p_hdr->checksum), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(srv_p_hdr->reserved_1), offset, PROMO_BYTE);
    PROMO_COPY((data + offset), &(srv_p_hdr->num_stored_services), offset, PROMO_SHORT);
    PROMO_COPY((data + offset), &(srv_p_hdr->num_stored_urls), offset, PROMO_SHORT);
    PROMO_COPY((data + offset), &(srv_p_hdr->first_free_slot), offset, PROMO_SHORT);
    PROMO_COPY((data + offset), &(srv_p_hdr->reserved_2), offset, PROMO_LONG);

    srv_p_hdr->checksum = (srv_p_hdr->checksum & INUSE_BIT) | CheckSum(data, offset);
    offset = 0;
    PROMO_COPY((data + offset), &(srv_p_hdr->checksum), offset, PROMO_BYTE);
}


static void ServicePromoToBuffer(_in_ SERVICE_PROMO  *p_srv_promo,
    _out_ UBYTE *data)
{
    USHORT offset = 0;
    USHORT chsum_offset = 0;
    USHORT idx = 0;

    for (idx = 0; idx < f_promo_info->file_header->srv_promo_count; ++idx)
    {
        chsum_offset = offset;
        PROMO_COPY((data + offset), &(p_srv_promo[idx].checksum), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_srv_promo[idx].reserved_1), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_srv_promo[idx].service_id), offset, PROMO_SHORT);
        PROMO_COPY((data + offset), &(p_srv_promo[idx].ntwk_id), offset, PROMO_SHORT);
        PROMO_COPY((data + offset), &(p_srv_promo[idx].url_index), offset, PROMO_SHORT);
        PROMO_COPY((data + offset), &(p_srv_promo[idx].ts_id), offset, PROMO_SHORT);
        PROMO_COPY((data + offset), &(p_srv_promo[idx].reserved_2), offset, PROMO_SHORT);

        p_srv_promo[idx].checksum = (p_srv_promo[idx].checksum & INUSE_BIT) |
            CheckSum(data+chsum_offset, (USHORT)(offset-chsum_offset));
        PROMO_COPY((data + chsum_offset), &(p_srv_promo[idx].checksum), chsum_offset, PROMO_BYTE);
    }
}


static void ServicePromoURLToBuffer(_in_ SERVICE_PROMO_URL  *p_srvpromo_url,
    _out_ UBYTE *data)
{
    USHORT offset = 0;
    USHORT chsum_offset = 0;
    USHORT idx = 0;

    for (idx = 0; idx < f_promo_info->file_header->srv_promo_count; ++idx)
    {
        chsum_offset = offset;
        PROMO_COPY((data + offset), &(p_srvpromo_url[idx].checksum), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_srvpromo_url[idx].reserved_1), offset, PROMO_BYTE);
        PROMO_COPY((data + offset), &(p_srvpromo_url[idx].reserved_2), offset, PROMO_SHORT);
        PROMO_COPY((data + offset), &(p_srvpromo_url[idx].usage_services), offset, PROMO_SHORT);
        PROMO_COPY((data + offset), &(p_srvpromo_url[idx].reserved_3), offset, PROMO_SHORT);
        PROMO_COPY((data + offset), (p_srvpromo_url[idx].url), offset,
            PROMO_BYTE * f_promo_info->file_header->url_size);

        p_srvpromo_url[idx].checksum = (p_srvpromo_url[idx].checksum & INUSE_BIT) |
            CheckSum(data+chsum_offset, (USHORT)(offset-chsum_offset));
        PROMO_COPY((data + chsum_offset), &(p_srvpromo_url[idx].checksum), chsum_offset, PROMO_BYTE);
    }
}


static STATUS ResetPromoInfoCache(_in_ PROMO_INFO *p_info)
{
    STATUS ret = ERROR;

    EPGE_DBG(("ResetPromoInfoCache"));
    InitPromoInfoCache(p_info);
    ret = PROMOSTORE_WritePromoInfoCache(p_info, P_TAG_ALL);

    return ret;
}

static BOOLEAN ValidateCheckSum(_in_ UBYTE *data,_in_ PROMO_RECORD_TAG tag)
{
    BOOLEAN pass = FALSE;
    USHORT size = GetStorageSizeByTag(tag);

    switch (tag)
    {
    case P_TAG_FILE_HDR:
        pass = ((((PROMO_FILE_HEADER *)data)->checksum & 0x7f)
                == CheckSum(data, size)) ? TRUE : FALSE;
        break;
    case P_TAG_GLB_URL:
        pass = ((((PROMO_GLOBAL_PORTAL_URL *)data)->checksum & 0x7f)
                == CheckSum(data, size)) ? TRUE : FALSE;
        break;
    case P_TAG_EPG_PROMO_LIST_HDR:
        pass = ((((PROMO_LIST_HEADER *)data)->checksum & 0x7f)
                == CheckSum(data, size)) ? TRUE : FALSE;
        break;
    case P_TAG_EPG_PROMO_LIST:
        pass = ((((PROMO_LIST *)data)->checksum & 0x7f)
            == CheckSum(data,
            (USHORT)(PROMO_LIST_FIXED_SZ + f_promo_info->file_header->url_size +
            f_promo_info->file_header->url_size))) ? TRUE : FALSE;
        break;
    case P_TAG_SERVICE_PROMO_HDR:
        pass = ((((SERVICE_PROMO_HEADER *)data)->checksum & 0x7f)
                == CheckSum(data, size)) ? TRUE : FALSE;
        break;
    case P_TAG_SERVICE_PROMO:
        pass = ((((SERVICE_PROMO *)data)->checksum & 0x7f)
            == CheckSum(data, SERVICE_PROMO_SZ)) ? TRUE : FALSE;
        break;
    case P_TAG_SERVICE_PROMO_URL:
        pass = ((((SERVICE_PROMO_URL *)data)->checksum & 0x7f)
                == CheckSum(data, (USHORT)(SERVICE_PROMO_URL_FIXED_SZ +
                f_promo_info->file_header->url_size))) ? TRUE : FALSE;
        break;
    default:
        break;
    }

    EPGE_DBG(("ValidateCheckSum: tag[0x%x] pass[%d]", tag, pass));

    return pass;
}

static USHORT GetStorageSizeByTag(_in_ PROMO_RECORD_TAG tag)
{
    USHORT size = 0;
    PROMO_INFO *p_info = f_promo_info;

    switch (tag)
    {
    case P_TAG_FILE_HDR:
        size = PROMO_FILE_HEADER_SZ;
        break;
    case P_TAG_GLB_URL:
        size = PROMO_GLOBAL_PORTAL_URL_FIXED_SZ + p_info->file_header->url_size;
        break;
    case P_TAG_EPG_PROMO_LIST_HDR:
        size = PROMO_LIST_HEADER_SZ;
        break;
    case P_TAG_EPG_PROMO_LIST:
        size = (PROMO_LIST_FIXED_SZ + p_info->file_header->url_size + p_info->file_header->url_size) *
            p_info->file_header->epg_promo_count;
        break;
    case P_TAG_SERVICE_PROMO_HDR:
        size = SERVICE_PROMO_HEADER_SZ;
        break;
    case P_TAG_SERVICE_PROMO:
        size = SERVICE_PROMO_SZ * p_info->file_header->srv_promo_count;
        break;
    case P_TAG_SERVICE_PROMO_URL:
        size = (SERVICE_PROMO_URL_FIXED_SZ + p_info->file_header->url_size) *
            p_info->file_header->srv_promo_count;
        break;
    default:
    break;
    }

    return size;
}

static STATUS CreateFileName(_in_ UBYTE *poster_url, _in_ UBYTE promo_idx, _in_ UBYTE promo_type, _out_ UBYTE *file_name)
{
    UBYTE str_extn[MAX_EXTN_LEN]= {0};
    STATUS  status = ERROR;

    status = RetreiveFileExtnFromURL(poster_url, str_extn);
    if (OK == status)
    {
        EPGE_DBG(("CreateFileName ::type[%d] idx[%d] extn[%s]", promo_type,
            promo_idx, str_extn));
        sprintf((char *)file_name, "EPG_PROMO_%d_%d.%s", promo_type, promo_idx, str_extn);
        EPGE_DBG(("CreateFileName :: %s status[%d]", file_name, status));
    }
    else
    {
         EPGE_DBG(("CreateFileName failed:: status[%d] extn[%s]", status,
            str_extn));
    }

    return status;
}

#if 0
static STATUS RetreiveFileNameFromURL(_in_ UBYTE *poster_url,  _out_ UBYTE *file_name)
{
    STATUS status = ERROR;
    USHORT  url_len = 0;

    APIStrLen((const UBYTE *)poster_url, &url_len);
    for(url_len--; url_len > 0; url_len--)
    {
        if (poster_url[url_len] == '/')
        {
            APIStrCpy(file_name, (const UBYTE *)&poster_url[url_len+1]);
            status = OK;
            break;
        }
    }
    return status;
}
#endif

static STATUS RetreiveFileExtnFromURL(_in_ UBYTE *poster_url,  _out_ UBYTE *extn)
{
    STATUS status = ERROR;
    USHORT  url_len = 0;

    APIStrLen((const UBYTE *)poster_url, &url_len);
    for(url_len--; url_len > 0; url_len--)
    {
        if (poster_url[url_len] == '.')
        {
            APIStrCpy(extn, (const UBYTE *)&poster_url[url_len+1]);
            status = OK;
            break;
        }
    }
    EPGE_DBG(("RetreiveFileExtnFromURL :: %s", extn));
    return status;
}

/*Mapper function to handle Service Promo URL*/
static void ExecuteMapper(void)
{
    STATUS status = ERROR;
    ULONG file_id = 0;
    ULONG file_size = 0;
    UBYTE url[MAX_PROMO_URL_LEN_STORED_INC_NULL] = {0};
    USHORT url_len;
    FFS_ERROR ffs_status = FFS_ERR_OK;
    PROMO_INFO_MAPPER_REASON reason = PROMO_MAPPER_NO_CHANGE;

    EPGE_DBG(("ExecuteMapper"));
    file_size = GetPromoInfoFileSize();

    status = ReadPromoCacheFromFFS(f_promo_info, P_TAG_FILE_HDR);
    EPGE_DBG(("ExecuteMapper: version:%d, status:%d", f_promo_info->file_header->file_version, status));
    if (status != OK)
    {
        EPGE_DBG(("ExecuteMapper: FFS Read Failed."));
        return;
    }

    if (f_promo_info->file_header->file_version != FFS_PROMO_INFO_FILE_VERSION)
        reason = PROMO_MAPPER_VERSION_CHANGE;

    if (f_promo_info->file_header->epg_promo_count !=  EPGE_MAX_NUM_PROMO_EVENT)
        reason |= PROMO_MAPPER_EPG_PROMO_COUNT_CHANGE;

    if (f_promo_info->file_header->srv_promo_count != EPGE_MAX_NUM_PROMO_SERVICE)
        reason |= PROMO_MAPPER_SRV_PROMO_COUNT_CHANGE;

    if (f_promo_info->file_header->url_size != EPGE_MAX_PROMO_URL_LEN_STORED)
        reason |= PROMO_MAPPER_URL_LENGTH_CHANGE;

    if (reason == PROMO_MAPPER_NO_CHANGE)
    {
        EPGE_DBG(("ExecuteMapper: No Mapper required."));
        return;
    }

    EPGE_DBG(("ExecuteMapper: Mapper required:0x%x", reason));

    if (f_promo_info->file_header->file_version == 1)
    {
        switch (FFS_PROMO_INFO_FILE_VERSION)
        {
        case 2:
            f_promo_info->file_header->url_size = MAX_URL_SIZE_VERSION_1;
            ReadPromoCacheFromFFS(f_promo_info, P_TAG_GLB_URL);
            memcpy(url, (const UBYTE *)f_promo_info->glb_url->url, EPGE_MAX_PROMO_URL_LEN_STORED);
            url_len = strlen((const char *)url);
            EPGE_DBG(("ExecuteMapper: URL [%s] Size[%d]", url, url_len));

            ENGAPIStorageDeleteFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME);

            ffs_status = ENGAPIStorageGetFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME, O_WRONLY,
                file_size, TRUE, &file_id);

            if (ffs_status == FFS_ERR_OK)
            {
                EPGE_DBG(("ExecuteMapper: created new File [%s] file_size[%lu]",
                    FFS_PROMO_INFO_FILE_NAME, file_size));
                ENGAPIStorageCloseFile(file_id);

                InitPromoInfoCache(f_promo_info);
                if (url_len)
                {
                    /* First byte of URL is junk */
                    APIStrCpy(f_promo_info->glb_url->url, url+1);
                }
                ReadWriteCacheByTags(f_promo_info, P_TAG_ALL, FFS_WRITE);

                if (status != OK)
                {
                    EPGE_FATAL_DBG(("ExecuteMapper: Failed to write file in FFS. "
                        "file_size[%lu]", file_size));
                }
            }
            break;

        default:
            break;
        }
    }
    else if (f_promo_info->file_header->file_version == 2)
    {
        USHORT idx = 0;
        PROMO_INFO p_info = {0};

        /* Allocate Memory for promo info to read data from FFS. */

        p_info.file_header = (PROMO_FILE_HEADER *)APIMalloc(sizeof(PROMO_FILE_HEADER));
        memcpy(p_info.file_header, f_promo_info->file_header, sizeof(PROMO_FILE_HEADER));

        p_info.glb_url = (PROMO_GLOBAL_PORTAL_URL *)APIMalloc(sizeof(PROMO_GLOBAL_PORTAL_URL));
        p_info.glb_url->url = (UBYTE *)APIMalloc(p_info.file_header->url_size);

        p_info.event_header = (PROMO_LIST_HEADER *)APIMalloc(sizeof(PROMO_LIST_HEADER));
        p_info.promo_event = (PROMO_LIST *)APIMalloc(sizeof(PROMO_LIST) *
            p_info.file_header->epg_promo_count);
        for (idx = 0; idx < p_info.file_header->epg_promo_count; idx++)
        {
            p_info.promo_event[idx].poster_url = (UBYTE *)APIMalloc(p_info.file_header->url_size);
            p_info.promo_event[idx].portal_url = (UBYTE *)APIMalloc(p_info.file_header->url_size);
        }

        p_info.serv_promo_header = (SERVICE_PROMO_HEADER *)APIMalloc(sizeof(SERVICE_PROMO_HEADER));
        p_info.serv_promo_info = (SERVICE_PROMO *)APIMalloc(sizeof(SERVICE_PROMO)
            * p_info.file_header->srv_promo_count);
        p_info.serv_promo_url = (SERVICE_PROMO_URL *)APIMalloc(sizeof(SERVICE_PROMO_URL)
            * p_info.file_header->srv_promo_count);
        for (idx = 0; idx < p_info.file_header->srv_promo_count; idx++)
        {
            p_info.serv_promo_url[idx].url = (UBYTE *)APIMalloc(p_info.file_header->url_size);
        }

        ReadWriteCacheByTags(&p_info, P_TAG_ALL, FFS_READ);

        if (reason & PROMO_MAPPER_URL_LENGTH_CHANGE)
        {
            USHORT min_url = p_info.file_header->url_size > EPGE_MAX_PROMO_URL_LEN_STORED ?
                EPGE_MAX_PROMO_URL_LEN_STORED : p_info.file_header->url_size;

            InitPromoInfoCache(f_promo_info);
            file_size = GetPromoInfoFileSize();

            memcpy(f_promo_info->glb_url->url, p_info.glb_url->url, min_url);

            memcpy((void *)f_promo_info->event_header, (void *)p_info.event_header, sizeof(PROMO_LIST_HEADER));
            for (idx = 0; idx < p_info.file_header->epg_promo_count; idx++)
            {
                f_promo_info->promo_event[idx].index = p_info.promo_event[idx].index;
                f_promo_info->promo_event[idx].file_tag = p_info.promo_event[idx].file_tag;
                memcpy(f_promo_info->promo_event[idx].poster_url, p_info.promo_event[idx].poster_url, min_url);
                memcpy(f_promo_info->promo_event[idx].portal_url, p_info.promo_event[idx].portal_url, min_url);
            }

            memcpy((void *)f_promo_info->serv_promo_header, (void *)p_info.serv_promo_header, sizeof(SERVICE_PROMO_HEADER));
            memcpy((void *)f_promo_info->serv_promo_info, (void *)p_info.serv_promo_info,
                sizeof(SERVICE_PROMO) * p_info.file_header->srv_promo_count);
            for (idx = 0; idx < p_info.file_header->srv_promo_count; idx++)
            {
                f_promo_info->serv_promo_url[idx].usage_services = p_info.serv_promo_url[idx].usage_services;
                memcpy(f_promo_info->serv_promo_url[idx].url, p_info.serv_promo_url[idx].url, min_url);
            }

            ENGAPIStorageDeleteFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME);
            ffs_status = ENGAPIStorageGetFile((UBYTE*)FFS_PROMO_INFO_FILE_NAME, O_WRONLY,
                file_size, TRUE, &file_id);

            if (ffs_status == FFS_ERR_OK)
            {
                EPGE_DBG(("ExecuteMapper: created new File [%s] file_size[%lu]",
                    FFS_PROMO_INFO_FILE_NAME, file_size));
                ENGAPIStorageCloseFile(file_id);

                ReadWriteCacheByTags(f_promo_info, P_TAG_ALL, FFS_WRITE);
            }
            else
            {
                EPGE_FATAL_DBG(("ExecuteMapper: Could not create FFS File: %s. ",
                    FFS_PROMO_INFO_FILE_NAME));
            }
        }

        /* Free entire structure */
        for (idx = 0; idx < p_info.file_header->srv_promo_count; idx++)
        {
             APIFree(p_info.serv_promo_url[idx].url);
        }
        APIFree((UBYTE *)p_info.serv_promo_url);
        APIFree(p_info.serv_promo_info);
        APIFree(p_info.serv_promo_header);

        for (idx = 0; idx < p_info.file_header->epg_promo_count; idx++)
        {
            APIFree(p_info.promo_event[idx].poster_url);
            APIFree(p_info.promo_event[idx].portal_url);
        }
        APIFree(p_info.promo_event);
        APIFree(p_info.event_header);
        APIFree(p_info.glb_url->url);
        APIFree(p_info.glb_url);
        APIFree(p_info.file_header);
    }
}
/*Function to print f_promo_info */
void PROMOSTORE_PrintPromos(void)
{
    USHORT idx;

    if (!f_promo_info)
        return;

    EPGE_DBG(("GLOBAL URL"));
    EPGE_DBG(("url[%d]: %s", strlen(f_promo_info->glb_url->url), f_promo_info->glb_url->url));
    EPGE_DBG((""));

    EPGE_DBG(("SERVICE SPECIFIC PROMOS"));
    EPGE_DBG(("Promo Services:%d, Total URLs:%d",
        f_promo_info->serv_promo_header->num_stored_services,
        f_promo_info->serv_promo_header->num_stored_urls));

    EPGE_DBG(("SERVICE SPECIFIC PROMOS DETAILS"));
    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_SERVICE; idx++)
    {
        EPGE_DBG(("Index:%d, NwID:%d, SrvID:%d, Ts ID: %d,URL[%d]:%s", idx,
            f_promo_info->serv_promo_info[idx].ntwk_id,
            f_promo_info->serv_promo_info[idx].service_id,
            f_promo_info->serv_promo_info[idx].ts_id,
            strlen(f_promo_info->serv_promo_url[f_promo_info->serv_promo_info[idx].url_index].url),
            f_promo_info->serv_promo_url[f_promo_info->serv_promo_info[idx].url_index].url));
    }

    EPGE_DBG(("SERVICE SPECIFIC URL DETAILS"));
    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_SERVICE; idx++)
    {
        EPGE_DBG(("Index:%d, UsageCount:%d, URL[%d]:%s", idx,
            f_promo_info->serv_promo_url[idx].usage_services,
            strlen(f_promo_info->serv_promo_url[idx].url),
            f_promo_info->serv_promo_url[idx].url));
    }
    EPGE_DBG(("HOME SCREEN PROMOS"));
    EPGE_DBG(("Available Home Screens:%d ",
        f_promo_info->event_header->num_stored_events));

    EPGE_DBG(("HOME SCREEN URL DETAILS"));
    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_EVENT; idx++)
    {
        EPGE_DBG(("Index:%d, Poster Index:%d, Poster Type:%d Poster URL[%d]:%s Portel URL[%d]:%s", idx,
            f_promo_info->promo_event[idx].index,
            f_promo_info->promo_event[idx].type,
            strlen(f_promo_info->promo_event[idx].poster_url),
            f_promo_info->promo_event[idx].poster_url,
            strlen(f_promo_info->promo_event[idx].portal_url),
            f_promo_info->promo_event[idx].portal_url));
    }
     EPGE_DBG(("PROMO URL END"));
}

#endif /*FEATURE_PROMO_EX_SUPPORT*/


