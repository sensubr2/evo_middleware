/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************

*  File Name           : vwss_sp_ref_ctx_cache.h
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces to cache the ref devies context for async response

*
******************************************************************************/
#ifndef __VWSS_SP_REF_CTX_CACHE__
#define __VWSS_SP_REF_CTX_CACHE__


#define REF_DEVICES_MAX_CTX_CACHE                    20

typedef struct _SP_REF_DEVICES_CONTEXT_CACHE_
{
    VWS_JSON_Context_t json_resp;
    LONG request_id;
    BOOLEAN is_xmpp;
    BOOLEAN in_use;
    SYSTEM_STATUS status;
    union
    {
        UI_DIALOG_ACTION_PAYLOAD ui_diag_payload;
    }data;
} SP_REF_DEVICES_CONTEXT_CACHE;


/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/******************************************************************************
 *  Function Name : VWSS_SP_REF_InitCtxCache
 *****************************************************************************/
 /*!
 *  \brief          This function initializes the vws context cache structure.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Service Provider is initialized.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_REF_InitCtxCache(void);


/******************************************************************************
 *  Function Name : VWSS_SP_REF_GetCtxCache
 *****************************************************************************/
 /*!
 *  \brief          This function provides the cache memory to hold context and epg data.
 *
 *  \param[IN]      pointer to hold the cache memory and index
 *
 *  \param[OUT]     Cache memory data and the index of the cache data
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Service Provider is initialized.
 *
 *****************************************************************************/


SYSTEM_STATUS VWSS_SP_REF_GetCtxCache(SP_REF_DEVICES_CONTEXT_CACHE ** ctx_cache, uint32_t * index);


/******************************************************************************
 *  Function Name : VWSS_SP_REF_GetCtxCacheByRequesId
 *****************************************************************************/
 /*!
 *  \brief          This function provides provides the cache data based on
 *                  the request id
 *
 *  \param[IN]      request id for which cache is created
 *
 *  \param[OUT]     cache memory relative to the request id.
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Service Provider is initialized.
 *
 *****************************************************************************/


SYSTEM_STATUS VWSS_SP_REF_GetCtxCacheByRequesId(SP_REF_DEVICES_CONTEXT_CACHE ** ctx_cache, LONG request_id);

/******************************************************************************
 *  Function Name : VWSS_SP_CopyUIDiaglogActionData
 *****************************************************************************/
 /*!
 *  \brief          This function copies the EPG action data to VWS cache buffer
 *
 *  \param[IN]      request id for which cache is created, action data
 *
 *  \param[OUT]     NIL.
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Service Provider is initialized.
 *
 *****************************************************************************/


SYSTEM_STATUS VWSS_SP_REF_CopyUIDiaglogActionData(LONG request_id, UI_DIALOG_ACTION_PAYLOAD * ui_diaglog_payload);

/******************************************************************************
 *  Function Name : VWSS_SP_REF_ReleaseCtxCacheByIndex
 *****************************************************************************/
 /*!
 *  \brief          This function releases the cached memory
 *
 *  \param[IN]      cache index for which cache is created
 *
 *  \param[OUT]     none
 *
 *  \return         void
 *
 *  \pre            None
 *
 *  \post           Service Provider is initialized.
 *
 *****************************************************************************/

void VWSS_SP_REF_ReleaseCtxCacheByIndex(uint32_t index);


/******************************************************************************
 *  Function Name : VWSS_SP_REF_ReleaseCtxCacheByRequestId
 *****************************************************************************/
    /*!
    *  \brief          This function releases the cached memory
    *
    *  \param[IN]      request id for which cache is created
    *
    *  \param[OUT]     none
    *
    *  \return         void
    *
    *  \pre            None
    *
    *  \post           Service Provider is initialized

 *
 *****************************************************************************/

void VWSS_SP_REF_ReleaseCtxCacheByRequestId(LONG request_id);

/******************************************************************************
 *  Function Name : VWS_SP_REF_GetCtxCacheIndexByRequesId
 *****************************************************************************/
    /*!
    *  \brief          This function gives cache index for request id
    *
    *  \param[IN]      request id for which cache is created
    *
    *  \param[OUT]     cache_index
    *
    *  \return         void
    *
    *  \pre            None
    *
    *  \post           Service Provider is initialized

 *
 *****************************************************************************/

SYSTEM_STATUS VWS_SP_REF_GetCtxCacheIndexByRequesId(uint32_t * cache_index, LONG request_id);

#endif /* __VWSS_SP_REF_CTX_CACHE__ */





