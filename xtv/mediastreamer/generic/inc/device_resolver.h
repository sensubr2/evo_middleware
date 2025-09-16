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
 *
 * @file   device_resolver.h
 * @author Gal Moshitch
 * @date   Mon Aug  7 14:38:59 2006
 *
 * @brief  Resolves the devices for a given connection. Long operations
 *         are guaranteed not to be performed on the caller context. *
 *
 */

#ifndef DEVICE_RESOLVER_H
#define DEVICE_RESOLVER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "common.h" /* for CDI definition of NDS_MAX_DEV_LENGTH */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**
 * @brief Types of devices that can be resolved by the device resolver
 */
typedef enum
{
    E_MS_DEV_TYPE_INVALID,	      /*!< @brief Invalid device type */
    E_MS_DEV_TYPE_VIDEO_DECODER,      /*!< @brief video decoder device type */
    E_MS_DEV_TYPE_AUDIO_DECODER,      /*!< @brief Audio decoder device type */
    E_MS_DEV_TYPE_SUBTITLES_DECODER,  /*!< @brief Subtitles decoder device type */
    E_MS_DEV_TYPE_CLOCK_SYNC,         /*!< @brief clock sync device type */
    E_MS_DEV_TYPE_CHUNK_INPUT,        /*!< @brief Chunk input device type */
    E_MS_DEV_TYPE_DEMUX_OUTPUT,       /*!< @brief Demux output device type */
    E_MS_DEV_TYPE_REMUX,              /*!< @brief Remux device type */
    E_MS_DEV_TYPE_GPDMA_CHANNEL,      /*!< @brief GPDMA channel device type */
    E_MS_DEV_TYPE_GPDMA,              /*!< @brief GPDMA device type */
    E_MS_DEV_TYPE_CMD,                /*!< @brief CMD device type */	
    E_MS_DEV_TYPE_IPTV_INPUT,         /*!< @brief IPTV Input device type */
    E_MS_DEV_TYPE_IP_FRONTEND,        /*!< @brief IP frontend device type */
    E_MS_DEV_TYPE_IP_DGREADER,        /*!< @brief IP datagram reader device */
    E_MS_DEV_TYPE_TRANSCODER,       /*!< @brief Xcode output device type */
    E_MS_DEV_TYPE_MUXER,              /*!< @brief Muxer device type */
    E_MS_DEV_TYPE_VIDEO_ENCODER,      /*!< @brief Video Encoder device type */
    E_MS_DEV_TYPE_AUDIO_ENCODER,      /*!< @brief Audio Encoder device type */
    E_MS_DEV_TYPE_DVB_CI_CONTROLLER,         /*!< @brief DVB CI CAM device type */
    E_MS_DEV_TYPE_LAST	           /*!< @brief Last value for bounds checking */
}
MS_DEVICE_TYPE;

/**
 * @brief Describes the result of a request to resolve a device
 */
typedef struct _RESOLVE_DEVICE_RESULT
{
    MS_DEVICE_TYPE        dev_type; /*!< @brief Type of the resolved device */
    MS_STATUS          resolve_status; /*!< @brief Result of the resolve request */
    char               dev_path[NDS_MAX_DEV_LENGTH]; /*!< @brief Path to the
						       device if the device was
						       resolved successfully */
} RESOLVE_DEVICE_RESULT;


/**
 * @brief Signature of the callback function which is called when a resolve
 *        device request is complete.
 *
 * @param[in] p_user_data  user data which was given on the resolve request
 * @param[in] xconn        xconnection for which the device is resolved
 * @param[in] p_results    Pointer to array of results for all the device that
 *                         the client asked to resolve
 * @param[in] num_results  Number of results in the p_results array
 */
typedef void DEV_RESOLVER_RESOLVE_CB(
    void                  *p_user_data,
    XCONNECTION            xconn,
    RESOLVE_DEVICE_RESULT *p_results,
    int                    num_results);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/**
 * @brief Initializes the device resolver. If calls are made to an
 *
 * @return MS_STATUS_OK on success.
 */
PUBFUNC MS_STATUS DEVRESOLVER_Init(void);


/**
 * @brief Asks the device resolver to resolve the path to a given device type
 *        on the given xconnection. This is an asynchronus funtion.
 *
 * @param xconnection   the xconnection for which a device path should be
 *                      resolved
 * @param p_dev_types   Pointer to an array of devices types to resolve.
 * @param num_dev_types Length of the devices types array.
 * @param p_user_data   user_data which will returned in the callback.
 * @param p_func        The callback function to call when the operation is
 *                      complete
 * @return
 */
PUBFUNC MS_STATUS DEVRESOLVER_ResolveDevice(
    XCONNECTION 	        xconnection,
    const MS_DEVICE_TYPE          *p_dev_types,
    int                         num_dev_types,
    void 		       *p_user_data,
    DEV_RESOLVER_RESOLVE_CB    *p_func);


/**
 * @brief Asks the device resolver to resolve the path to a given device type
 *        on the given xconnection, the result should return immediately
 *        This function will tipically be used if the caller is not running on
 *        the event_mgr thread.
 *        i.e. this is a synchronus function
 *
 * @param xconnection   the xconnection for which a device path should be
 *                      resolved
 * @param dev_type      Devices type to resolve.
 * @param p_dev_path    Will hold path of resolved device.
 * @return
 */
PUBFUNC MS_STATUS DEVRESOLVER_ResolveDeviceImmediate(
    _in_  XCONNECTION 	         xconnection,
    _in_  MS_DEVICE_TYPE         dev_type,
    _out_ char     	        *p_dev_path);

/**
 * @brief Returns a string representation of the given device type
 *
 * @param dev_type The device type to represt in a string
 *
 * @return string representation fo the given device type
 */
PUBFUNC const char* DEVRESOLVER_DevTypeToString(MS_DEVICE_TYPE dev_type);


/**
 * @brief Terminates the device resolver. After terminate returns,
 *        no calls to the device resolver can be made until
 *        #DEVRESOLVER_Init is called again.
 */
PUBFUNC void DEVRESOLVER_Term(void);

#endif /* DEVICE_RESOLVER_H */
