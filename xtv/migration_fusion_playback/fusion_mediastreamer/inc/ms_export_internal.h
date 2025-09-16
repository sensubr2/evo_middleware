/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/**
 * @brief Defines function to be used in MediaStreamer only in Fusion Shared Planner for internal purpose
 *
*/

#ifndef MS_EXPORT_INTERNAL_H_
#define MS_EXPORT_INTERNAL_H_

#ifdef __cplusplus
#undef __cplusplus
#define MY__cplusplus
#endif

#include "ms_export_imp.hpp"
#include "item.hpp"
#include "filter.hpp"
#include "ms_export.h"
#include "msm_network.h"

#ifdef MY__cplusplus
#undef MY__cplusplus
#define __cplusplus
#endif /* MY__cplusplus */

///* MS EXPORT Length type */
//typedef XI64 MS_EXPORT_LENGTH;
//
///* MS EXPORT Offset type */
//typedef XI64 MS_EXPORT_OFFSET;
//
//typedef enum _MS_EXPORT_READ_STATUS
//{
//    MS_EXPORT_READ_STATUS_INVALID = 0,          /*!< @brief invalid value (don't use it) */
//
//    MS_EXPORT_READ_STATUS_OK,           /*!< @brief All the available data has been provided */
//    MS_EXPORT_READ_STATUS_CONTINUE,     /*!< @brief All the available data has been provided */
//    MS_EXPORT_READ_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES, /*!< @brief Requested read range crosses the exported file range, data was provided only until the end of the exported file */
//    MS_EXPORT_READ_STATUS_ERROR,        /*!< @brief Data cannot be provided due to error */
//    MS_EXPORT_READ_STATUS_ERROR_IO,     /*!< @brief Data cannot be provided due to I/O error */
//
//    MS_EXPORT_READ_STATUS_LAST          /*!< @brief Last value (don't use it)*/
//} MS_EXPORT_READ_STATUS;
//
//
///********* MS internal function (implemented by buf_dest filter) ******************/
//
///**
// * @brief  cb from the chain to ms_export to notify read is done
// * @pre
// *
// * @param p_item item matching the connection that was handled
// * @param buf_ptr1 pointer to the data, can read from this pointer buf_length1 bytes.
// * @param buf_length1 Number of bytes can be read from buf_ptr1 pointer.
// * @param buf_ptr2 pointer to continued data, can read from this pointer buf_length2 bytes.
// * @param buf_length2 Number of bytes can be read from buf_ptr2 pointer.
// * @param buf_id MS buffer ID.
// * @param ms_export_read_status Result of the request
// *
// * @temporal synchronous, immediate
// * @sa
// */
//typedef void (*MS_EXPORT_READ_DONE) (
//    ITEM            *p_item,
//    char                    *buf_ptr1,
//    MS_EXPORT_LENGTH         buf_length1,
//    char                    *buf_ptr2,
//    MS_EXPORT_LENGTH         buf_length2,
//    uint32_t                     buf_id,
//    MS_EXPORT_READ_STATUS    ms_export_read_status);
//
//
///**
// * @brief function into the chain to read to start reading
// * @pre
// *
// * @param p_filter filter to handle the read opration
// * @param offset The offset in the exported recording file to read from.
// * @param amount The amount of bytes to read.
// * @param cb_func ms_export cb to call when the read action is completed.
// *
// * @temporal synchronous, immediate
// * @sa
// */
//typedef void (*MS_EXPORT_READ_FUNC)(
//    MS_FILTER       *p_filter,
//    MS_EXPORT_OFFSET     offset,
//    MS_EXPORT_LENGTH     amount,
//    MS_EXPORT_READ_DONE  cb_func);
//
///**
// * @brief function into the chain to ask the filter to release buffer
// * @pre
// *
// * @param p_filter filter to handle the release buffer
// * @param buf_id buffer id to release
// *
// * @temporal synchronous/asynchronous, immediate/long
// * @sa
// */
//typedef void (*MS_EXPORT_RELEASE_BUFFER_FUNC)(
//    MS_FILTER       *p_filter,
//    uint32_t             buf_id);



/*===========================================================================*/
/*                              Server side                                  */
/*===========================================================================*/

/*===========================================================================*/
/** 
 * @brief Init the MS_EXPORT singlton object
 * @pre 
 * 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PUBFUNC void MS_EXPORT_Init(void);


/*===========================================================================*/
/**
 * @brief Term the MS_EXPORT singlton object
 * @pre
 *
 *
 * @temporal synchronous, immediate
 * @sa
 */
PUBFUNC void MS_EXPORT_Term(void);

/*===========================================================================*/
/**
 * @brief Declares on the needed memory
 * @pre
 *
 *
 * @temporal synchronous, immediate
 * @sa
 */
PUBFUNC MS_STATUS MS_EXPORT_DeclareMemory(void);


/*===========================================================================*/
/** 
 * @brief register the given filter with it read & release buffer functions
 to handle request for the matching xcon that the given item reffer to.
 * @pre 
 * 
 * @param p_item 
 * @param p_filter register the given filter
 * @param read_func read function to be called when ms_export want to read
 * @param release_buffer_func release buffer function to be called when ms_export want to release buffer
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
PUBFUNC void MS_EXPORT_RegisterHandlerFilter(
    ITEM 				                *p_item,
    MS_FILTER 			                *p_filter,
    MS_EXPORT_READ_FUNC 		        read_func,
    MS_EXPORT_READ_NULL_PACKETS_FUNC    read_null_packets_func,
    MS_EXPORT_RELEASE_BUFFER_FUNC 	 release_buffer_func);


/*===========================================================================*/
/** 
 * @brief unregister the handling filter & function for the given item.
 * @pre 
 * 
 * @param p_item 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PUBFUNC void MS_EXPORT_UnregisterHandlerFilter(ITEM *p_item);


/*===========================================================================*/
/** 
 * @brief Add an entry for the specified h_conn + cm_id, in MS internal object (inside NET_MGR).
 *        This function should be called by ms_fusion.c, from the event_mgr thread, when handling MS_DEVICEMAN_Open,
 *        on the server side.
 * @pre 
 * 
 * @param p_item 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PUBFUNC MS_STATUS MS_EXPORT_AddConnEntry(
    MS_EXPORT_CONN       h_media_connection,
    char               *destination_ip,
    char               *source_ip);

/*===========================================================================*/
/** 
 * @brief The function will close the relevant net_layer instance.
 * @pre 
 * 
 * @param h_media_connection 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PUBFUNC MS_STATUS MS_EXPORT_ReleaseEntryResources(
    MS_EXPORT_CONN  h_media_connection);


/*===========================================================================*/
/** 
 * @brief Remove the entry of the specified h_conn, in MS internal object (inside NET_MGR).
 *        This function should be called by ms_fusion.c, from the event_mgr thread, when handling MS_DEVICEMAN_Close,
 *        on the server side.
 * @pre 
 * 
 * @param p_item 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PUBFUNC MS_STATUS MS_EXPORT_RemoveConnEntry(
    MS_EXPORT_CONN  h_media_connection);


/*===========================================================================*/
/** 
 * msm_network.h api
 * The APIs are implemented in ms_fusion_network.cpp, 
 * which calls ms_export's functions below, if MS_STREAM_IMPORT_FUSION is defined.
*/
PUBFUNC SYSTEM_STATUS MS_EXPORT_MsmNetworkInit(void);

PUBFUNC SYSTEM_STATUS MS_EXPORT_MsmNetworkTerm(void);

PUBFUNC SYSTEM_STATUS MS_EXPORT_NotifyStatus(
        HTTPSERVER_API_Connection_t conn,
        void * cookie,
        SYSTEM_STATUS status);

/*===========================================================================*/
/*                              Client side                                  */
/*===========================================================================*/

/*===========================================================================*/

PUBFUNC MS_STATUS MS_IMPORT_Init(void);

PUBFUNC MS_STATUS MS_IMPORT_Term(void);

PUBFUNC MS_STATUS MS_IMPORT_DeclareMemory(void);

/** 
 * @brief Add an entry for the specified h_conn + url, in MS internal object (inside NET_MGR), and connect to the specified url-address.
 *        This function should be called by ms_fusion.c, from the event_mgr thread, when handling MS_DEVICEMAN_Open, on the client side.
 * @pre 
 * 
 * @param h_media_connection
 * @param url
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PUBFUNC MS_STATUS MS_IMPORT_AddConnEntry(
    MS_EXPORT_CONN       h_media_connection,
    XULONG               cm_connection_id,
    const  char*         url);

/*===========================================================================*/
/** 
 * @brief Remove the entry of the specified h_conn, in MS internal object (inside NET_MGR).
 *        This function should be called by ms_fusion.c, from the event_mgr thread, when handling MS_DEVICEMAN_Close,
 *         on the client side.
 * @pre 
 * 
 * @param h_media_connection 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PUBFUNC MS_STATUS MS_IMPORT_RemoveConnEntry(
    MS_EXPORT_CONN  h_media_connection);

/* @} */

typedef enum _MS_HTTP_REQUEST_TYPE
{
	E_MS_REQUEST_TYPE_INVALID,
	E_MS_REQUEST_TYPE_DLNA,
	E_MS_REQUEST_TYPE_SIDELOADING,
	E_MS_REQUEST_TYPE_NON_DLNA
}MS_HTTP_REQUEST_TYPE;

void MSM_NETWORK_NotifyNewConnection(HTTPSERVER_API_Connection_t conn, void * cookie, MS_HTTP_REQUEST_TYPE request_type);


#endif  /* MS_EXPORT_INTERNAL_H_ */
