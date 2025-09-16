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

/** @addtogroup ms_esp_proxy ms_esp_proxy
 * @{
 */
/**
 * 
 * @file   ms_esp_proxy.h
 * @author Keren Tal
 * @date   Mon Mar 21 20:13:43 2011
 * 
 * @brief  ES Processor Proxy API
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ms_esp_proxy.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef MS_ESP_PROXY_H
#define MS_ESP_PROXY_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "ms_types.h"
#include "ioctl_debug.h"

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
/** 
 * @brief callback when process from/until was satisfied
 * @pre process from or process until was called on the device
 * 
 * @param notificationID notification id that is raised
 * @param triggerPTS the PTS value that actually trigered the notification
 * 
 * @return void.
 * 
 * @temporal synchronous, short 
 * @sa MS_ESP_PROXY_VideoESPProcessFrom, MS_ESP_PROXY_VideoESPProcessUntil
 */
typedef void (*MS_ESP_PROXY_CALLBACK)(uint32_t   notificationID, 
				      PTS        triggerPTS);

typedef enum _MS_ESP_PROXY_TRIGGER_TYPE
{
    MS_ESP_PROXY_TRIGGER_TYPE_INVALID       = 0,
    MS_ESP_PROXY_TRIGGER_TYPE_PTS           = 1,
    MS_ESP_PROXY_TRIGGER_TYPE_IMMEDIATE     = 2,
    MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY = 3,
    MS_ESP_PROXY_TRIGGER_TYPE_LAST          = 4
} MS_ESP_PROXY_TRIGGER_TYPE;

typedef struct _MS_ESP_PROXY_TRIGGER_DATA
{
    MS_ESP_PROXY_TRIGGER_TYPE type;
    XI64                      trigger_pts;
    uint32_t                  pts_tolerance;
    XULONG                    notification_id;
    MS_ESP_PROXY_CALLBACK     p_notification_func;
} MS_ESP_PROXY_TRIGGER_DATA;

/** 
 * @brief set out-point boundary on a specific trigger
 * @pre ES Processor device is opened and source is selected.
 * 
 * @param connection_handle connection handle (mainly for MPM)
 * @param has_video should set condition on video ESP
 * @param has_audio should set condition on audio ESP
 * @param trigger_data CDI structure that holds the trigger data
 * 
 * @return 0 for success, -1 for error.
 * 
 * @temporal asynchronous, long 
 * @sa ESP_PROXY_ESPProcessFrom, ESP_PROXY_ESPSelectSource
 */
int ESP_PROXY_ESPProcessUntil(XCONNECTION               connection_handle,
			      XBOOL                     has_video,
			      XBOOL                     has_audio,			      
			      const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data);

/** 
 * @brief Set initial boundary on a specific trigger
 * @pre ES Processor device is opened and source is selected.
 * 
 * @param connection_handle connection handle (mainly for MPM)
 * @param has_video should set condition on video ESP
 * @param has_audio should set condition on audio ESP
 * @param trigger_data CDI structure that holds the trigger data
 * 
 * @return 0 for success, -1 for error.
 * 
 * @temporal asynchronous, long 
 * @sa ESP_PROXY_ESPProcessUntil, ESP_PROXY_ESPSelectSource
 */
int ESP_PROXY_ESPProcessFrom(XCONNECTION               connection_handle,
			     XBOOL                     has_video,
			     XBOOL                     has_audio,			      
			     const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data);

/** 
 * @brief select the active ES filter 
 * @pre ES Processor device is opened and attached
 * 
 * @param connection_handle connection handle (mainly for MPM)
 * @param has_video should handle video ESP
 * @param has_audio should handle audio ESP
 *
 * @return 0 for success, -1 for error.
 * 
 * @temporal synchronous, immediate
 */
int ESP_PROXY_ESPSelectSource(XCONNECTION connection_handle,
			      XBOOL        has_video,
			      XBOOL        has_audio);

/** 
 * @brief reset all previous ESP conditions, and flush all notifications.
 *        note that in order to use the device again, the client must 
 *        call select_source again on the device to move it to "processing" state.
 * 
 * @param connection_handle connection handle (mainly for MPM)
 * @param has_video should handle video ESP
 * @param has_audio should handle audio ESP
 *
 * @return 0 for success, -1 for error.
 * 
 * @temporal synchronous, immediate
 */
int ESP_PROXY_ESPReset(XCONNECTION connection_handle,
		       XBOOL        has_video,
		       XBOOL        has_audio);


/** 
 * @brief Notifies to MPM about a change in the PTS offset of the displayed asset from the 
 *        main asset. 
 * 
 * @param connection_handle the connection of the main asset. 
 * @param offset the offset of the PTS of the displayed item from  the main asset.
 *
 * @return 0 for success, -1 for error.
 * 
 * @temporal synchronous, immediate
 */

int ESP_PROXY_MPMNotifyOffset(XCONNECTION connection_handle,
			      XI64  offset); 

/** 
 * @brief Notifies to MPM about joining Live after a substitution. Needed in MPM to 
 *        apply possible SCI changes on main occured during the ad.
 * 
 * @param connection_handle the connection of the main asset. 
 * @param offset the offset of the PTS of the displayed item from  the main asset.
 *
 * @return 0 for success, -1 for error.
 * 
 * @temporal synchronous, immediate
 */
int ESP_PROXY_MPMNotifySubstitutionComplete(XCONNECTION connection_handle);
/** 
 * @brief Notifies to MPM about joining Live after a substitution. Needed in MPM to 
 *        permit decoders [restart and] flush.
 * 
 * @param connection_handle the connection of the main asset. 
 * @param offset the offset of the PTS of the displayed item from  the main asset.
 *
 * @return 0 for success, -1 for error.
 * 
 * @temporal synchronous, immediate
 */

int ESP_PROXY_MPMNotifySubstitutionAborted(XCONNECTION connection_handle);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef MS_IOCTL_DEBUG
#define MS_ESP_PROXY_ESPProcessUntil(connection, has_video, has_audio, p_trigger_data) \
        PrintESP_PROXY_ESPProcessUntil(connection, has_video, has_audio, p_trigger_data, __FILE__,__LINE__)
#define MS_ESP_PROXY_ESPProcessFrom(connection, has_video, has_audio, p_trigger_data) \
        PrintESP_PROXY_ESPProcessFrom(connection, has_video, has_audio, p_trigger_data, __FILE__,__LINE__)
#define MS_ESP_PROXY_ESPSelectSource(connection, has_video, has_audio) \
        PrintESP_PROXY_ESPSelectSource(connection, has_video, has_audio, __FILE__,__LINE__)
#define MS_ESP_PROXY_ESPReset(connection, has_video, has_audio) \
        PrintESP_PROXY_ESPReset(connection, has_video, has_audio, __FILE__,__LINE__)
#define MS_ESP_PROXY_MPMNotifyOffset(connection_handle, offset) \
        PrintESP_PROXY_MPMNotifyOffset(connection_handle, offset)
#define MS_ESP_PROXY_MPMNotifySubstitutionComplete(connection_handle) \
        PrintESP_PROXY_MPMNotifySubstitutionComplete(connection_handle)
#define MS_ESP_PROXY_MPMNotifySubstitutionAborted(connection_handle) \
        PrintESP_PROXY_MPMNotifySubstitutionAborted(connection_handle)
#else /* no MS_IOCTL_DEBUG */
#define MS_ESP_PROXY_ESPProcessUntil(connection, has_video, has_audio, p_trigger_data) \
    ESP_PROXY_ESPProcessUntil((connection), (has_video), (has_audio), (p_trigger_data))
#define MS_ESP_PROXY_ESPProcessFrom(connection, has_video, has_audio, p_trigger_data) \
    ESP_PROXY_ESPProcessFrom((connection), (has_video), (has_audio), (p_trigger_data))
#define MS_ESP_PROXY_ESPSelectSource(connection, has_video, has_audio) \
    ESP_PROXY_ESPSelectSource((connection), (has_video), (has_audio))
#define MS_ESP_PROXY_ESPReset(connection, has_video, has_audio) \
    ESP_PROXY_ESPReset((connection), (has_video), (has_audio))
#define MS_ESP_PROXY_MPMNotifyOffset(connection_handle, offset) \
    ESP_PROXY_MPMNotifyOffset((connection_handle), (offset))
#define MS_ESP_PROXY_MPMNotifySubstitutionComplete(connection_handle) \
        ESP_PROXY_MPMNotifySubstitutionComplete(connection_handle)
#define MS_ESP_PROXY_MPMNotifySubstitutionAborted(connection_handle) \
        ESP_PROXY_MPMNotifySubstitutionAborted(connection_handle)
#endif /* MS_IOCTL_DEBUG */

#endif /* MS_ESP_PROXY_H */

/** @} end addtogroup ms_esp_proxy
 */

