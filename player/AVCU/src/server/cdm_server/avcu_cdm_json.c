/*
   Copyright (c) Cisco 2016

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
/* Enable below to print memory used messages on most IPC messages */
/*#define AVCU_CDM_PERFORM_MEMPOOL_CHK */

#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_json.h"
#include "systemutil_tbx.h"
#include "systemutil_tbx_algo.h"
#include "memman_api.h"
#include <sys/mman.h>


#define BOX_SIZE_LENGTH 4
#define BOX_TYPE_OFFSET 4
#define BOX_FLAGS_OFFSET 8
#define BOX_SYSTEM_ID_OFFSET 12
#define BOX_SYSTEM_ID_LENGTH 16
#define BOX_STATIC_LENGTH 32
#define KEY_NUMBER_OFFSET 28
#define FIRST_KEY_OFFSET 32
#define KID_BIN_LENGTH 16
#define TYPE_PSSH 0x70737368

/**
 * System ID for CENC
 */
const uint8_t CencSystemId[] = {
    0x10, 0x77, 0xef, 0xec, 0xc0, 0xb2, 0x4d, 0x02,
    0xac, 0xe3, 0x3c, 0x1e, 0x52, 0xe2, 0xfb, 0x4b };

/**
 * System ID for legacy clearkey
 */
const uint8_t LegacyClearKeySystemId[] = {
    0x58, 0x14, 0x7e, 0xc8, 0x04, 0x23, 0x46, 0x59,
    0x92, 0xe6, 0xf5, 0x2c, 0x5c, 0xe8, 0xc3, 0xcc };


/**
 * System ID for Wildvine
 */
const uint8_t WildvineSystemId[] = {
    0xed, 0xef, 0x8b, 0xa9, 0x79, 0xd6, 0x4a, 0xce,
    0xa3, 0xc8, 0x27, 0xdc, 0xd5, 0x1d, 0x21, 0xed };

/**
 * System ID for legacy Playready
 */
const uint8_t PlayReadySystemId[] = {
    0x9a, 0x04, 0xf0, 0x79, 0x98, 0x40, 0x42, 0x86,
    0xab, 0x92, 0xe6, 0x5b, 0xe0, 0x88, 0x5f, 0x95 };

typedef enum{
    SYSTEM_ID_UNDEF = 0U,
    SYSTEM_ID_CENC,
    SYSTEM_ID_LEGACY_CLEARKEY,
    SYSTEM_ID_PLAYREADY,
    SYSTEM_ID_WILDVINE,
    SYSTEM_ID_LAST
}SYSTEM_ID_TYPE;

typedef struct{
    uint8_t* pdata;
    uint32_t box_length;
    uint8_t version;
    SYSTEM_ID_TYPE system_id;
}pssh_box_t;

/* Typdef and definitions for kid list.*/
typedef struct kid_list_node{
    char* kid;
    struct kid_list_node* next_node;
}kid_list_node_t;

kid_list_node_t* first_node = NULL;
kid_list_node_t* last_node = NULL;


extern uint32_t                 gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId
extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;

/***********************************************************************/
static SYSTEMUTIL_CTX_Context g_json_systemutil_ctx_aligned;
static SYSTEM_STATUS getKeyValue(SYSTEMUTIL_JSON_Item l_json_jwk_array, uint32_t jwk_index, const char *name, char**l_value);
static SYSTEM_ID_TYPE get_system_id(uint8_t* pData);
/*static SYSTEM_STATUS GetSupportedPsshBox(uint8_t* pdata, uint32_t data_length, pssh_box_t* pboxout);*/
static uint32_t extract_cenc_kids(pssh_box_t* pbox);
static uint32_t extract_legacy_kids(pssh_box_t* pbox);
static uint32_t extract_kids(uint8_t* pdata, uint32_t number_kids);
static void list_clear(void);
static void list_clear_content(void);
static SYSTEM_STATUS list_add_kid(char* kid);
static void AVCU_CDM_ConvertBase64ToUrlBase64(char * pInOutBuf);
static void AVCU_CDM_ConvertUrlBase64ToBase64(char * pInOutBuf);

static uint32_t readUint32(uint8_t* data, uint32_t off) {
    uint32_t temp = ((uint32_t)data[off] << 24) |
                    ((uint32_t)data[off + 1] << 16) |
                    ((uint32_t)data[off + 2] <<  8) |
                    ((uint32_t)data[off + 3]);

    return temp;
}

SYSTEM_STATUS AVCU_CDM_JSON_Init(void)
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_OK;
    uint32_t done_init_bmask = 0;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_JSON_CTX,
        DONE_INIT_JSON,
        DONE_INIT_ALGO
    };

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_JSON_Init");

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(l_status,
        SYSTEMUTIL_CTX_ContextCreate(&g_json_systemutil_ctx_aligned, AVCU_CDM_MEM_mallocAligned, AVCU_CDM_MEM_free, NULL, NULL),
        done_init_bmask, DONE_INIT_JSON_CTX,
        ("SYSTEMUTIL_CTX_ContextCreate failed, status=%#x", l_status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(l_status,
        SYSTEMUTIL_JSON_Init(),
        done_init_bmask, DONE_INIT_JSON,
        ("SYSTEMUTIL_JSON_Init failed, status=%#x", l_status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(l_status,
            SYSTEMUTIL_TBX_ALGO_Init(),
        done_init_bmask, DONE_INIT_ALGO,
        ("SYSTEMUTIL_JSON_Init failed, status=%#x", l_status) );

    if( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        /* Cleanup on initialisation failure */
        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_ALGO,
            (void) SYSTEMUTIL_TBX_ALGO_Term() );

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_JSON,
            (void) SYSTEMUTIL_JSON_Term() );

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_JSON_CTX,
            (void) SYSTEMUTIL_CTX_ContextDestroy(g_json_systemutil_ctx_aligned) );

        l_status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        l_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS AVCU_CDM_JSON_Term(void)
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_OK;
    uint32_t err_term_bmask = 0;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
        ERR_TERM_ALGO,
        ERR_TERM_JSON,
        ERR_TERM_JSON_CTX
    };

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_JSON_Term");

    EXECFN_SETFAILBIT_REPORT_ERR(l_status,
        SYSTEMUTIL_TBX_ALGO_Term(),
        err_term_bmask, ERR_TERM_ALGO,
        ("SYSTEMUTIL_JSON_Term failed with status = 0x%x", l_status) );

    EXECFN_SETFAILBIT_REPORT_ERR(l_status,
        SYSTEMUTIL_JSON_Term(),
        err_term_bmask, ERR_TERM_JSON,
        ("SYSTEMUTIL_JSON_Term failed with status = 0x%x", l_status) );

    EXECFN_SETFAILBIT_REPORT_ERR(l_status,
        SYSTEMUTIL_CTX_ContextDestroy(g_json_systemutil_ctx_aligned),
        err_term_bmask, ERR_TERM_JSON,
        ("SYSTEMUTIL_CTX_ContextDestroy failed with status = 0x%x", l_status) );

    if(err_term_bmask)
    {
        l_status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        l_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief Return the created JSON request, the memory is allocated by the call
 * and ownership of the string is transfered to the caller
 *
 * @param[in] pLicenseRequest - License Request Struct.
 * @param[in] request -  Actual JSON request to be returned.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_JSON_CreateLicenseRequest( SYSTEMUTIL_DLIST_List_t KeyTablelist, AVCU_CDM_LICENSE_REQUEST* pLicenseRequest, ACVU_CDM_RAW_DATA* request )
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item l_json_request = NULL;
    SYSTEMUTIL_JSON_Item l_json_item = NULL;
    SYSTEMUTIL_JSON_Item l_json_kids_array = NULL;
    uint32_t idx= 0U;
    uint32_t kidsAdded = 0U;
    AVCU_CDM_KeyTable_Entry *pKeyTblEntry = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_JSON_CreateLicenseRequest");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if((pLicenseRequest == NULL) || (pLicenseRequest->numKids == 0) || (KeyTablelist == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    /* 1. Create empty JSON Object*/
    else if((l_json_request = SYSTEMUTIL_JSON_Item_CreateObject(g_json_systemutil_ctx_aligned)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Item_CreateObject Failed"));
    }
    /* 2. Create and add KIDs array to request object */
    else if((l_json_kids_array = SYSTEMUTIL_JSON_Item_CreateArray(g_json_systemutil_ctx_aligned)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Item_CreateArray Failed"));
    }
    else if((SYSTEMUTIL_JSON_Object_AddItem(l_json_request, "kids", l_json_kids_array)) != SYSTEMUTIL_STATUS_OK)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Object_AddItem Failed"));
    }
    /* 3. Create and Add array elements to the array */
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("pLicenseRequest->numKids=%d", pLicenseRequest->numKids));

        l_status = AVCU_CDM_API_STATUS_OK;

        for(idx= 0U; (idx< pLicenseRequest->numKids) && (l_status == AVCU_CDM_API_STATUS_OK) ; ++idx)
        {
            uint8_t *pPaddedKeyId = NULL;
            uint32_t origLen = 0U;
            uint32_t paddedLen = 0U;
            ACVU_CDM_RAW_DATA kid = {};

            if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetAlignedSizeForBase64((uint8_t *)pLicenseRequest->kids[idx], &origLen, &paddedLen)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetAlignedSizeForBase64 failed"));
                l_status = AVCU_CDM_API_STATUS_ERROR;
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_AllocPadding((uint8_t *)pLicenseRequest->kids[idx], origLen, (paddedLen - origLen), &pPaddedKeyId)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_AllocPadding failed for KID"));
                l_status = AVCU_CDM_API_STATUS_ERROR;
            }
            else if(!SYSTEM_STATUS_IS_OK(AVCU_CDM_GetByteArrayFromBase64((const char *)pPaddedKeyId, &kid)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_GetByteArrayFromBase64 failed KID = '%s'", pLicenseRequest->kids[idx]));
                l_status = AVCU_CDM_API_STATUS_ERROR;
            }
            else if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_KeyTable_Add(KeyTablelist, &kid, NULL, &pKeyTblEntry) ) /* don't have key yet */
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_KeyTable_Add failed KID = '%s'", pLicenseRequest->kids[idx]));
                l_status = AVCU_CDM_API_STATUS_ERROR;
            }
#ifdef AVCU_CDM_DISABLE_KEY_UPDATE
            else if( (pKeyTblEntry!= NULL) && (pKeyTblEntry->key.pData != NULL) )
            {
                /* Returning OK to preserve previous behaviour */
                AVCU_CDM_DIAG_LOG_WARN(("AVCU_CDM_KeyTable_Add: key already exists for KID = '%s'", pLicenseRequest->kids[idx]));
                l_status = AVCU_CDM_API_STATUS_OK;
            }
#endif
            else if((l_json_item = SYSTEMUTIL_JSON_Item_CreateString(pLicenseRequest->kids[idx], g_json_systemutil_ctx_aligned)) == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Item_CreateString Failed"));
                l_status = AVCU_CDM_API_STATUS_ERROR;

                /* Remove kid from key mapping table on error */
                AVCU_CDM_KeyTable_Remove(KeyTablelist, &kid, NULL);
            }
            else if((SYSTEMUTIL_JSON_Array_AddItem(l_json_kids_array, l_json_item) != SYSTEMUTIL_STATUS_OK))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Array_AddItem Failed"));
                l_status = AVCU_CDM_API_STATUS_ERROR;

                /* Remove kid from key mapping table on error */
                AVCU_CDM_KeyTable_Remove(KeyTablelist, &kid, NULL);

                /* Free up memory in case of error */
                SYSTEMUTIL_JSON_Item_Delete(l_json_item);
            }
            else
            {
                kidsAdded++;
                AVCU_CDM_DIAG_LOG_INFO(("KID = '%s' added successfully", pLicenseRequest->kids[idx]));
            }

            /* Cleanup memory */
            if(pPaddedKeyId)
            {
                AVCU_CDM_FreePadding(pPaddedKeyId);
            }

            if(kid.pData)
            {
                AVCU_CDM_MEM_free(kid.pData);
            }
        }
        AVCU_CDM_DIAG_LOG_INFO(("kidsAdded=%d", kidsAdded));
    }

    if((l_status == AVCU_CDM_API_STATUS_OK) && (kidsAdded != 0U))
    {
        l_status = AVCU_CDM_API_STATUS_ERROR;

        /* 4. Create and Add Media Key Session Type to the request object */
        if((l_json_item = SYSTEMUTIL_JSON_Item_CreateUInt32(pLicenseRequest->type, g_json_systemutil_ctx_aligned)) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Item_CreateUInt32 Failed"));
        }
        else if(SYSTEMUTIL_JSON_Object_AddItem(l_json_request, "type", l_json_item) != SYSTEMUTIL_STATUS_OK)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Object_AddItem Failed"));
        }
        /* 5. Create the final license request to be retuned */
        else if((request->pData = (uint8_t *)SYSTEMUTIL_JSON_Print(l_json_request, g_json_systemutil_ctx_aligned)) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Print Failed"));
        }
        else
        {
            /* The size is not used but holds it for completion */
            request->size = strlen((const char *)request->pData) + 1U; /* Assuming the returned string is null terminated */

            AVCU_CDM_DIAG_LOG_INFO(("License Request \n'%s'\n size %u has been created successfully", request->pData, request->size));

            l_status = AVCU_CDM_API_STATUS_OK;
        }
    }

    /* Make sure we are resetting on error */
    if(l_status != AVCU_CDM_API_STATUS_OK)
    {
        request->pData = NULL;
        request->size = 0U;
    }

    /* We are safe here to delete the resources allocated for JSON library */
    if(l_json_request != NULL)
    {
        (void)SYSTEMUTIL_JSON_Item_Delete(l_json_request);
    }

    if(kidsAdded == 0U)
    {
        request->size = 0U;
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief The memory allocated for the AVCU_CDM_INIT_DATA KIDs will either be freed after storing if reallocated
 * in Key mapping table or at the end when the key mapping table is destroyed.
 *
 * @param[in] pInitData - Initialization Data.
 * @param[in] pLicenseRequest - License Request Struct.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_JSON_ParseInitData( ACVU_CDM_RAW_DATA *pInitData, AVCU_CDM_LICENSE_REQUEST* pLicenseRequest )
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item l_json_response = NULL;
    SYSTEMUTIL_JSON_Item l_json_kids_array = NULL;
    SYSTEMUTIL_JSON_Item l_json_array_elem = NULL;
    uint32_t l_numberOfKids = 0U;
    uint32_t idx= 0U;
    uint32_t l_kids_length = 0U;
    char* l_kid = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_JSON_ParseInitData");

    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    if(pInitData == NULL || pLicenseRequest == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else if ((l_json_response = SYSTEMUTIL_JSON_Parse((const char *)pInitData->pData, g_json_systemutil_ctx_aligned)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Parse Failed"));
    }
    else if((l_json_kids_array = SYSTEMUTIL_JSON_Object_GetItem(l_json_response, "kids")) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Object_GetItem Failed"));
    }
    else if((l_numberOfKids = SYSTEMUTIL_JSON_Array_GetSize(l_json_kids_array)) == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetSize returns 0"));
    }
    else if((pLicenseRequest->kids = (char **)AVCU_CDM_MEM_calloc(l_numberOfKids, sizeof(char *))) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Kids array allocation failed"));
    }
    else
    {
        /* Store the number of kids received */
        pLicenseRequest->numKids = l_numberOfKids;

        for(idx= 0U; idx< l_numberOfKids; ++idx)
        {
            l_status = AVCU_CDM_API_STATUS_ERROR;

            if((l_json_array_elem = SYSTEMUTIL_JSON_Array_GetItem(l_json_kids_array, idx)) == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetItem Failed"));
                break;
            }
            else if((l_kid  = (char*)SYSTEMUTIL_JSON_Item_GetString(l_json_array_elem)) == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Item_GetString Failed"));
                break;
            }
            else
            {
                l_kids_length = (uint32_t)strlen(l_kid)+1U;
                AVCU_CDM_DIAG_LOG_INFO(("Kid %d from JSON lib '%s' len %u", idx, l_kid, l_kids_length));

                if((pLicenseRequest->kids[idx] = (char *)AVCU_CDM_MEM_malloc(l_kids_length)) == NULL)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Allocation for kid failed"));
                    break;
                }
                else
                {
                    /* Store the kid value here */
                    memcpy(pLicenseRequest->kids[idx], l_kid, l_kids_length);

                    AVCU_CDM_DIAG_LOG_INFO(("Kid %d: '%s'", idx, pLicenseRequest->kids[idx]));
                    l_status = AVCU_CDM_API_STATUS_OK;
                }
            }
        }
    }

    if(l_status != AVCU_CDM_API_STATUS_OK)
    {
        if(AVCU_CDM_JSON_DestroyLicenseRequest(pLicenseRequest) != AVCU_CDM_API_STATUS_OK)
        {
             AVCU_CDM_DIAG_LOG_ERROR((" AVCU_CDM_JSON_DestroyLicenseRequest Failed"));
        }
    }
    else
    {
        /* Store the Media Key Session type and usually 'temporary' */
        pLicenseRequest->type = AVCU_CDM_MEDIA_KEY_TYPE_TEMPORARY;
    }

    /* Free JSON info from AVCU CDM memory */
    if(l_json_response != NULL)
    {
        (void)SYSTEMUTIL_JSON_Item_Delete(l_json_response);
    }

    AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief Free License Request Object
 *
 * @param[in] pLicenseRequest - License Request Object
 *
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
*/
SYSTEM_STATUS AVCU_CDM_JSON_DestroyLicenseRequest(AVCU_CDM_LICENSE_REQUEST *pLicenseRequest)
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t idx= 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_JSON_DestroyLicenseRequest");

    if(pLicenseRequest == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        if(pLicenseRequest->kids != NULL)
        {
            for(idx= 0U; idx< pLicenseRequest->numKids; ++idx)
            {
                if(pLicenseRequest->kids[idx] != NULL)
                {
                    AVCU_CDM_MEM_free(pLicenseRequest->kids[idx]);
                }
            }

            AVCU_CDM_MEM_free(pLicenseRequest->kids);
            memset(pLicenseRequest, 0U, sizeof(AVCU_CDM_LICENSE_REQUEST));

            l_status = AVCU_CDM_API_STATUS_OK;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}


/**
 * @brief Parse the License Response (JSON Format) and copy it into AVCU_CDM_LICENSE_RESPONSE
 *
 * @param[in] pLicenseResponseRaw - License Response (JSON Format).
 * @param[in] pLicenseResponse - License Response Struct.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_JSON_ParseLicenseResponse( ACVU_CDM_RAW_DATA *pLicenseResponseRaw, AVCU_CDM_LICENSE_RESPONSE *pLicenseResponse )
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item l_json_response = NULL;
    SYSTEMUTIL_JSON_Item l_json_jwk_array = NULL;
    uint32_t l_numberOfJWK = 0U;
    uint32_t jwk_index = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_JSON_ParseLicenseResponse");

    if(pLicenseResponseRaw == NULL || pLicenseResponse == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    /* Retrieve the JSON object from the data */
    else if ((l_json_response = SYSTEMUTIL_JSON_Parse((const char *) pLicenseResponseRaw->pData, g_json_systemutil_ctx_aligned)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Parse Failed"));
    }
    /* Retrieve the array of JWK (JSON Web Key) */
    else if((l_json_jwk_array = SYSTEMUTIL_JSON_Object_GetItem(l_json_response, "keys")) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Object_GetItem Failed"));
    }
    /* Retrieve the number of JWK (JSON Web Key) */
    else if((l_numberOfJWK = SYSTEMUTIL_JSON_Array_GetSize(l_json_jwk_array)) == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetSize returns 0"));
    }
    /* Allocate memoy the list of KIDs */
    else if((pLicenseResponse->kids = (char **)AVCU_CDM_MEM_malloc(l_numberOfJWK * sizeof(char *))) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Kids array allocation failed"));
    }
    /* Allocate memoy the list of keys */
    else if((pLicenseResponse->keys = (char **)AVCU_CDM_MEM_malloc(l_numberOfJWK * sizeof(char *))) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Keys array allocation failed"));
    }
    else
    {
        /* Store the number of kids received */
        pLicenseResponse->numKids = l_numberOfJWK;

        for(jwk_index = 0U; jwk_index < l_numberOfJWK; jwk_index++)
        {
            l_status = AVCU_CDM_API_STATUS_ERROR;

            /* Get the value of KID */
            if(AVCU_CDM_API_STATUS_OK != getKeyValue(l_json_jwk_array, jwk_index, "kid", &(pLicenseResponse->kids[jwk_index])))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("getValue for 'kid' Failed"));
                break;
            }
            /* Get the value of key */
            else if(AVCU_CDM_API_STATUS_OK != getKeyValue(l_json_jwk_array, jwk_index, "k", &(pLicenseResponse->keys[jwk_index])))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("getValue for 'k' Failed"));
                break;
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("%d, Kid: '%s' K: %s", jwk_index, pLicenseResponse->kids[jwk_index], pLicenseResponse->keys[jwk_index]));

                l_status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    if(l_status != AVCU_CDM_API_STATUS_OK)
    {
        /* Deallocate the memory if operation failed */
        AVCU_CDM_JSON_DestroyLicenseResponse(pLicenseResponse);
    }
    else
    {
        /* Store the Media Key Session type and usually 'temporary' */
        pLicenseResponse->type = AVCU_CDM_MEDIA_KEY_TYPE_TEMPORARY;
    }

    /* Free JSON info from AVCU CDM memory */
    if(l_json_response != NULL)
    {
        (void)SYSTEMUTIL_JSON_Item_Delete(l_json_response);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief Free License Response Object
 *
 * @param[in] pLicenseResonse - License Response Object
 *
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
*/
SYSTEM_STATUS AVCU_CDM_JSON_DestroyLicenseResponse(AVCU_CDM_LICENSE_RESPONSE *pLicenseResonse)
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t idx = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_JSON_DestroyLicenseResponse");

    if(pLicenseResonse == NULL || pLicenseResonse->kids == NULL || pLicenseResonse->keys == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        /* Free up the temporary memory allocated for licenseResponse */
        if(pLicenseResonse->kids)
        {
            for(idx = 0U; idx < pLicenseResonse->numKids; idx++)
            {
                if(pLicenseResonse->kids[idx] != NULL)
                {
                   AVCU_CDM_MEM_free(pLicenseResonse->kids[idx]);
                }
            }

            AVCU_CDM_MEM_free(pLicenseResonse->kids);
        }

        if(pLicenseResonse->keys)
        {
            for(idx = 0U; idx < pLicenseResonse->numKids; idx++)
            {
                if(pLicenseResonse->keys[idx] != NULL)
                {
                   AVCU_CDM_MEM_free(pLicenseResonse->keys[idx]);
                }
            }

            AVCU_CDM_MEM_free(pLicenseResonse->keys);
        }

        /* Set it to 0 to avoid anyone using it by mistake */
        memset(pLicenseResonse, 0U, sizeof(AVCU_CDM_LICENSE_RESPONSE));

        l_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS getKeyValue(SYSTEMUTIL_JSON_Item l_json_jwk_array, uint32_t jwk_index, const char *name, char**l_value)
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item l_json_array_elem = NULL;
    SYSTEMUTIL_JSON_Item l_json_element = NULL;
    char* l_element = NULL;
    uint32_t l_element_length = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("getValue");

    if(l_value == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("l_value cannot be NULL"));
    }
    else if((l_json_array_elem = SYSTEMUTIL_JSON_Array_GetItem(l_json_jwk_array, jwk_index)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetItem Failed, name '%s'", name));
    }
    else if((l_json_element = SYSTEMUTIL_JSON_Object_GetItem(l_json_array_elem, name)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Object_GetItem Failed, name '%s'", name));
    }
    else if((l_element = (char*)SYSTEMUTIL_JSON_Item_GetString(l_json_element)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_JSON_Item_GetString Failed, name '%s'", name));
    }
    else if((*l_value = (char *)AVCU_CDM_MEM_malloc((l_element_length = (uint32_t)strlen(l_element) + 1U))) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Allocation for element failed, name '%s'", name));
    }
    else
    {
        /* Store the kid value here */
        memcpy(*l_value, l_element, l_element_length);

        AVCU_CDM_DIAG_LOG_INFO(("'%s': value '%s'", name, *l_value));
        l_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief The memory allocated for the AVCU_CDM_INIT_DATA KIDs will either be freed after storing if reallocated
 * in Key mapping table or at the end when the key mapping table is destroyed.
 *
 * @param[in] pInitData - Initialization Data.
 * @param[in] pLicenseRequest - License Request Struct.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_ParseInitData(ACVU_CDM_RAW_DATA *pInitData, AVCU_CDM_LICENSE_REQUEST* pLicenseRequest)
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;
    uint8_t* pData = (uint8_t*)pInitData->pData;
    uint32_t data_length = pInitData->size;
    uint32_t offset = 0U;
    uint32_t box_length = 0U;
    SYSTEM_ID_TYPE system_id = SYSTEM_ID_UNDEF;
    pssh_box_t pboxout;
    uint32_t l_numberOfKids = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_ParseInitData");

    /* Read each box.*/
    while ((offset + BOX_SIZE_LENGTH) < data_length)
    {
        box_length = readUint32(pData, offset);

        if (box_length == 0U)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Box length is 0. Cannot find other box!!!"));
            break;
        }
        if((box_length + offset) > data_length)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Box length does not seem valid: box_length + offset = %d -- initdata_len = %d", (box_length + offset), data_length));
            break;
        }
        else if(box_length < BOX_STATIC_LENGTH)
        {
            AVCU_CDM_DIAG_LOG_INFO(("This box is too small, keep going."));
            offset += box_length;
        }
        else if (readUint32(pData, offset + BOX_TYPE_OFFSET) != TYPE_PSSH)
        {
            AVCU_CDM_DIAG_LOG_INFO(("This is not a pssh box. Keep going."));
            offset += box_length;
        }
        else
        {
            uint32_t flags = 0U;
            uint8_t version = 0U;

            flags = readUint32(pData, offset + BOX_FLAGS_OFFSET);
            version = flags >> 24;

            system_id = get_system_id(&pData[offset + BOX_SYSTEM_ID_OFFSET]);

            /* We only support SYSTEM_ID_CENC and SYSTEM_ID_LEGACY_CLEARKEY.*/
            if ((system_id != SYSTEM_ID_CENC) && (system_id != SYSTEM_ID_LEGACY_CLEARKEY))
            {
                AVCU_CDM_DIAG_LOG_INFO(("PSSH box not supported. Keep going."));
                offset += box_length;
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("PSSH box supported found!!!"));
                pboxout.pdata = &pData[offset];
                pboxout.box_length = box_length;
                pboxout.system_id = system_id;
                pboxout.version = version;

                if (system_id == SYSTEM_ID_CENC)
                {
                    l_numberOfKids += extract_cenc_kids(&pboxout);
                }
                else if (system_id == SYSTEM_ID_LEGACY_CLEARKEY)
                {
                    l_numberOfKids += extract_legacy_kids(&pboxout);
                }

                offset += box_length;
            }
        }
    }

    if (l_numberOfKids != 0U)
    {
        if((pLicenseRequest->kids = (char **)AVCU_CDM_MEM_calloc(l_numberOfKids, sizeof(char *))) == NULL)
        {
            list_clear_content();
            AVCU_CDM_DIAG_LOG_ERROR(("Kids array allocation failed"));
        }
        else
        {
            /* From here, each kids owner ship is going to be given to pLicenseRequest. Therefore, we must not call
             * list_clear_content() to avoid double free.
             */
            kid_list_node_t* node = first_node;
            uint32_t idx = 0U;

            for (idx = 0U; (idx < l_numberOfKids) && (node != NULL); idx++)
            {
                pLicenseRequest->kids[idx] = node->kid;
                node = node->next_node;
            }

            pLicenseRequest->numKids = l_numberOfKids;
            pLicenseRequest->type = AVCU_CDM_MEDIA_KEY_TYPE_TEMPORARY;
        }

        list_clear();

    }

    if (pLicenseRequest->numKids != 0U)
    {
        l_status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief This function must be called on a pssh box with system ID for cenc.
 *
 * @param[in] pbox - Pointer to the pssh box.
 * @retval number of kids added in kids list.
 */
static uint32_t extract_cenc_kids(pssh_box_t* pbox)
{
    uint32_t number_kids = 0U;
    uint32_t kids_retrieved = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("extract_cenc_keys");

    /* For cenc, we only support version 1.*/
    if( pbox->version == 1)
    {
        /* For cenc system ID, the kid length field is the number of kids.*/
        number_kids = readUint32(pbox->pdata, KEY_NUMBER_OFFSET);

        if (((number_kids * KID_BIN_LENGTH) + BOX_STATIC_LENGTH) > pbox->box_length)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("key size seems invalid number_kids = %d -- pbox->box_length = %d", number_kids,pbox->box_length));
        }
        else
        {
            kids_retrieved = extract_kids(&pbox->pdata[FIRST_KEY_OFFSET], number_kids);
        }
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("CENC version not supported..."));
    }


    AVCU_CDM_DIAG_LOG_FN_EXIT(kids_retrieved);
    return kids_retrieved;
}

/**
 * @brief This function must be called on a pssh box with system ID for legacy.
 *
 * @param[in] pbox - Pointer to the pssh box.
 * @retval number of kids added in kids list.
 */
static uint32_t extract_legacy_kids(pssh_box_t* pbox)
{
    uint32_t number_kids = 0U;
    uint32_t kids_retrieved = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("extract_cenc_keys");

    /* For legacy system ID, the kid length field is the size in bytes of all kids.*/
    number_kids = (readUint32(pbox->pdata, KEY_NUMBER_OFFSET) / 16);

    if (((number_kids * KID_BIN_LENGTH) + BOX_STATIC_LENGTH) > pbox->box_length)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("key size seems invalid number_kids = %d -- pbox->box_length = %d", number_kids,pbox->box_length));
    }
    else
    {
        kids_retrieved = extract_kids(&pbox->pdata[FIRST_KEY_OFFSET], number_kids);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(kids_retrieved);
    return kids_retrieved;
}

/**
 * @brief This function must be called to add all kids in the kid list.
 *
 * @param[in] pdata - Pointer to the first kid.
 * @param[in] number_kids - Number of kids to expect.
 * @retval number of kids added in kids list.
 */
static uint32_t extract_kids(uint8_t* pdata, uint32_t number_kids)
{
    uint32_t l_kids_length = 0U;
    uint32_t kids_retrieved = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("extract_kids");

    /* First get the size needed to encode a 16 bytes binary to base64. */
    if( SYSTEMUTIL_TBX_ALGO_SizeOfBase64ForBin(g_json_systemutil_ctx_aligned, 16, &l_kids_length) != SYSTEMUTIL_STATUS_OK)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_TBX_ALGO_SizeOfBase64ForBin() Failed"));
    }
    else
    {
        uint32_t idx = 0U;
        for(idx= 0U; idx< number_kids; ++idx)
        {
            char* l_pkid = NULL;

            /* For each kid, allocate memory for base64, convert to base64 and add to list.*/
            if((l_pkid = (char *)AVCU_CDM_MEM_malloc(l_kids_length + 1)) == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Allocation for kid failed"));
                break;
            }
            else if (SYSTEMUTIL_TBX_ALGO_BinToBase64(g_json_systemutil_ctx_aligned,
                                                    &pdata[KID_BIN_LENGTH * idx],
                                                    (uint8_t*)l_pkid,
                                                    16,
                                                    l_kids_length) != SYSTEMUTIL_STATUS_OK)
            {
                AVCU_CDM_MEM_free(l_pkid);
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_TBX_ALGO_BinToBase64() failed"));
                break;
            }
            else
            {
                l_pkid[l_kids_length] = 0;
                AVCU_CDM_ConvertBase64ToUrlBase64(l_pkid);
                if(list_add_kid(l_pkid) != AVCU_CDM_API_STATUS_OK)
                {
                    AVCU_CDM_MEM_free(l_pkid);
                    AVCU_CDM_DIAG_LOG_ERROR(("Failed to add kid to list"));
                }
                else
                {
                    kids_retrieved++;
                }
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(kids_retrieved);
    return kids_retrieved;
}

/**
 * @brief This function must be called to identify the type of pssh box.
 *
 * @param[in] pdata - Pointer to the system ID field in the pssh box.
 * @retval SYSTEM_ID_TYPE - System ID type identified.
 */
static SYSTEM_ID_TYPE get_system_id(uint8_t* pData)
{
    SYSTEM_ID_TYPE system_id = SYSTEM_ID_UNDEF;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("get_system_id");

    if (memcmp(pData, CencSystemId, BOX_SYSTEM_ID_LENGTH) == 0U)
    {
        AVCU_CDM_DIAG_LOG_INFO(("PSSH box system ID is CENC!!!"));
        system_id = SYSTEM_ID_CENC;
    }
    else if (memcmp(pData, LegacyClearKeySystemId, BOX_SYSTEM_ID_LENGTH) == 0U)
    {
        AVCU_CDM_DIAG_LOG_INFO(("PSSH box system ID is LegacyClearkey!!!"));
        system_id = SYSTEM_ID_LEGACY_CLEARKEY;
    }
    else if (memcmp(pData, PlayReadySystemId, BOX_SYSTEM_ID_LENGTH) == 0U)
    {
        AVCU_CDM_DIAG_LOG_INFO(("PSSH box system ID is Playready!!!"));
        system_id = SYSTEM_ID_PLAYREADY;
    }
    else if (memcmp(pData, WildvineSystemId, BOX_SYSTEM_ID_LENGTH) == 0U)
    {
        AVCU_CDM_DIAG_LOG_INFO(("PSSH box system ID is WildVine!!!"));
        system_id = SYSTEM_ID_WILDVINE;
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("PSSH box system ID is not recognised!!!"));
        system_id = SYSTEM_ID_UNDEF;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(system_id);
    return system_id;
}


/**
 * @brief This function add a kid to our local kid list.
 *
 * @param[in] kid - kid to be added.
 * @retval AVCU_CDM_API_STATUS_OK if key added otherwise AVCU_CDM_API_STATUS_ERROR.
 */
static SYSTEM_STATUS list_add_kid(char* kid)
{
    SYSTEM_STATUS l_status = AVCU_CDM_API_STATUS_ERROR;

    kid_list_node_t* node = NULL;

    node = AVCU_CDM_MEM_malloc(sizeof(kid_list_node_t));

    if(node != NULL)
    {
        node->kid = kid;
        node->next_node = NULL;
        if (first_node == NULL)
        {
            first_node = node;
        }
        else
        {
            last_node->next_node = node;
        }
        last_node = node;
        l_status = AVCU_CDM_API_STATUS_OK;
    }

    return l_status;
}

/**
 * @brief This function clear the list of all nodes. However, the kids inside each node are not freed.
 *
 * @retval None.
 */
static void list_clear(void)
{
    kid_list_node_t* node = first_node;

    while(node != NULL)
    {
        kid_list_node_t* next_node = node->next_node;
        AVCU_CDM_MEM_free(node);
        node = next_node;
    }

    first_node = NULL;
    last_node = NULL;

    return;
}

/**
 * @brief This function clear the kids inside each node.
 *
 * @retval None.
 */
static void list_clear_content(void)
{
    kid_list_node_t* node = first_node;

    while(node != NULL)
    {
        kid_list_node_t* next_node = node->next_node;
        if (node->kid != NULL)
        {
            AVCU_CDM_MEM_free(node->kid);
        }
        node = next_node;
    }

    return;

}

static void AVCU_CDM_ConvertBase64ToUrlBase64(char * pInOutBuf)
{
    uint32_t idx = 0U;

    while(pInOutBuf[idx] != 0)
    {
        if (pInOutBuf[idx] == '+')
        {
            pInOutBuf[idx] = '-';
        }
        else if (pInOutBuf[idx] == '/')
        {
            pInOutBuf[idx] = '_';
        }
        else
        {
            /* Keep as it is.*/
        }
        idx++;
    }
}

static void AVCU_CDM_ConvertUrlBase64ToBase64(char * pInOutBuf)
{
    uint32_t idx = 0U;

    while(pInOutBuf[idx] != 0)
    {
        if (pInOutBuf[idx] == '-')
        {
            pInOutBuf[idx] = '+';
        }
        else if (pInOutBuf[idx] == '_')
        {
            pInOutBuf[idx] = '/';
        }
        else
        {
            /* Keep as it is.*/
        }
        idx++;
    }
}

/* The byte array allocated will be deleted once comparison is done by the caller
 * @param[in] pInBuf - Input base64 buffer.
 * @param[in] pOutBuf - Output byte Array buffer.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
*/
SYSTEM_STATUS AVCU_CDM_GetByteArrayFromBase64(const char *pInBuf, ACVU_CDM_RAW_DATA *pOutBuf)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    SYSTEM_STATUS byteArrayLength = 0U;
    uint8_t *byteArray = NULL;
    char* pInBuf_temp = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_GetByteArrayFromBase64");

    if(pInBuf == NULL || pOutBuf == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid Params"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO((" pInBuf '%s' length %u", pInBuf, strlen(pInBuf)));
        if((pInBuf_temp = AVCU_CDM_MEM_malloc(strlen(pInBuf) + 1U)) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Allocation failed for pInBuf_temp"));
        }
        else
        {
            memcpy(pInBuf_temp, pInBuf, strlen(pInBuf) + 1U);
            AVCU_CDM_ConvertUrlBase64ToBase64(pInBuf_temp);

            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_ALGO_SizeOfBinFromBase64(g_json_systemutil_ctx_aligned, strlen(pInBuf_temp), (const uint8_t *) pInBuf_temp, &byteArrayLength)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_TBX_ALGO_SizeOfBinFromBase64 failed"));
            }
            else if((byteArray = AVCU_CDM_MEM_malloc(sizeof(uint8_t)*byteArrayLength)) == NULL)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Allocation failed for storing bytes from base64"));
            }
            else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_ALGO_Base64ToBin(g_json_systemutil_ctx_aligned, (const uint8_t *) pInBuf_temp, byteArray, strlen(pInBuf_temp), byteArrayLength)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("SYSTEMUTIL_TBX_ALGO_Base64ToBin failed"));
            }
            else
            {
                pOutBuf->pData = byteArray;
                pOutBuf->size = byteArrayLength;

                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    if (pInBuf_temp != NULL)
    {
        AVCU_CDM_MEM_free(pInBuf_temp);
    }

    /* On failure, free the byte array buffer allocated */
    if(status != AVCU_CDM_API_STATUS_OK)
    {
        if(byteArray)
        {
            AVCU_CDM_MEM_free(byteArray);
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Free the byte array buffer allocated
 * @param[in] pByteArray - Input byte array buffer.
 * @retval AVCU_CDM_API_STATUS_OK on success.
 * @retval AVCU_CDM_API_STATUS_ERROR on failure.
 */
SYSTEM_STATUS AVCU_CDM_FreeByteArray(uint8_t *pByteArray)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_FreeByteArray");

    if(pByteArray == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_INFO(("Freeing byte array %p", pByteArray));
        AVCU_CDM_MEM_free(pByteArray);

        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_GetAlignedSizeForBase64(uint8_t *pBase64, uint32_t *pUnalignedSize, uint32_t *pAlignedSize)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t size = 0U;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_GetAlignedSizeForByteArray");

    if(pBase64 == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        size = strlen((const char *)pBase64);
        if(size % AVCU_CDM_CPU_WORD_SZ == 0U)
        {
            *pAlignedSize = *pUnalignedSize = size;
        }
        else
        {
            *pAlignedSize = AVCU_CDM_WORD_ALIGNED_SZ(size);
            *pUnalignedSize = size;
        }
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}
/* Memory allocated for padding will be freed once comparison is done */
SYSTEM_STATUS AVCU_CDM_AllocPadding(uint8_t *pOrigStr, uint32_t origLen, uint32_t padLen, uint8_t **pPaddedStr)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t idx = 0U;
    uint8_t *pPadStr = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_DoPadding");

    if(pOrigStr == NULL || pPaddedStr == NULL || origLen == 0U)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid params"));
    }
    else
    {
        if((pPadStr = AVCU_CDM_MEM_malloc((origLen + padLen + 1U) * sizeof(uint8_t))) == NULL)
        {
            AVCU_CDM_DIAG_LOG_ERROR(("Allocation failed for pad string"));
        }
        else
        {
            /*copy the original base64 first */
            memcpy(pPadStr, pOrigStr, origLen);

            /* then pad it up */
            for(idx = origLen; idx < origLen + padLen; ++ idx)
            {
                *(pPadStr + idx) = '=';
            }

            *(pPadStr + idx) = '\0';

            *pPaddedStr = pPadStr;

            AVCU_CDM_DIAG_LOG_INFO(("pOrigStr '%s' pPaddedStr '%s' pPaddedStrLen %u", pOrigStr, *pPaddedStr, strlen((const char *) *pPaddedStr)));

            status = AVCU_CDM_API_STATUS_OK;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_FreePadding(uint8_t *pPadding)
{
    return AVCU_CDM_MEM_free(pPadding);
}

