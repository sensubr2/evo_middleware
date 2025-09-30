/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_search_handler.h
 *  \brief On Demand Database Manager module.
 *
 *  Handlers for the interfaces exposed from Database ON-DEMAND Manager Module
 *  that caters ondemand metadata requests.
 *  \author Nagarjuna Emani
 *  \see dbo_search.h, gs_common.h, gsa_common.h
 *
 */
#ifndef _DBO_SEARCH_HANDLER_H_
#define _DBO_SEARCH_HANDLER_H_

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessCreateSearchRequest
 *  Description   : This function is handler for DBO_CreateSearchRequest()
 *                  and this initiates the create search requests to Plugins
 *                  through PluginMgr. If search request is initiated to atleast
 *                  to one plugin, search status will be notified as IN_PROGRESS
 *                  to Client of ODMgr. If failed to initiate request to all
 *                  plugins search status will be notified as FAILED. Client to
 *                  ODMgr is always notified using asynchronous callback, where
 *                  event is passed as DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS.
 *  Parameters    : [in]handler_param - payload to create search request.
 *                  Refer DBO_PL_CREATE_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
extern void DBO_ProcessCreateSearchRequest(void    *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessStopSearchRequest
 *  Description   : This function is handler for DBO_CreateSearchRequest()
 *                  and this initiates the create search requests to Plugins
 *                  through PluginMgr. If search request is initiated to atleast
 *                  to one plugin, search status will be notified as IN_PROGRESS
 *                  to Client of ODMgr. If failed to initiate request to all
 *                  plugins search status will be notified as FAILED. Client to
 *                  ODMgr is always notified using asynchronous callback, where
 *                  event is passed as DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS.
 *  Parameters    : [in]handler_param - payload to create search request.
 *                  Refer DBO_PL_CREATE_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
extern void DBO_ProcessStopSearchRequest(void    *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessPerformSearchRequest
 *  Description   : This function is handler for DBO_PerformSearchRequest()
 *                  and this initiates the perform search requests to Plugins
 *                  through PluginMgr. If failed to initiate perform request to
 *                  all plugins retrieval status will be notified as FAILED.
 *                  Client to ODMgr is always notified using asynchronous callback,
 *                  where event is passed as DBO_SEARCH_ASYNC_EVENT_RETRIEVAL_STATUS.
 *  Parameters    : [in]handler_param - payload to perform search request.
 *                  Refer DBO_PL_PERFORM_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
extern void DBO_ProcessPerformSearchRequest(void   *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessDestroySearchRequest
 *  Description   : This function is handler for DBO_DestroySearchRequest()
 *                  and this initiates the destroy search requests to Plugins
 *                  through PluginMgr. If failed to initiate destroy request to
 *                  atleast one plugin, destroy status will be notified as FAILED.
 *                  Client to ODMgr is always notified using asynchronous callback,
 *                  where event is passed as DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS.
 *  Parameters    : [in]handler_param - payload to destroy search request.
 *                  Refer DBO_PL_DESTROY_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
extern void DBO_ProcessDestroySearchRequest(void   *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessSearchPluginAsyncNotification
 *  Description   : This is the handler for DBO_SearchPluginAsyncNotifyCallback().
 *                  All the asynchrnous events related to search are processed
 *                  in this callback. After processing the respective events
 *                  Client to ODMgr is always notified using asynchronous callback,
 *                  where event passed depends on the event notified by Plugin.
 *  Parameters    : [in]handler_param - payload to plugin async notification.
 *                  Refer DBO_PL_SEARCH_PLUGIN_ASYNC_NOTIFY structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
extern void DBO_ProcessSearchPluginAsyncNotification(void  *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_IsLocalOriginFilterTypeSetForSourceSI
 *  Description   : This method checks whether the ORIGIN_TYPE_LOCAL set
 *                      or not for GSA_SEARCH_SOURCE_SI
 *  Parameters    : [in]origin_filter_list -Origin filter
 *  Changes       :
 *  Returns       : BOOLEAN : -is_origin_local
 *
 ******************************************************************************/
extern BOOLEAN DBO_IsLocalOriginFilterTypeSetForSourceSI(
    _in_ CONTENT_ORIGIN_FILTER_LIST *origin_filter_list);

#endif  /* _DBO_SEARCH_HANDLER_H_ */

