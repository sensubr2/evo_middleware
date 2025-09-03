/*****************************************************************************
 *  Copyright (c) 2019  : Synamedia Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EVO
 *  Task/Module Name    :  Elementary Stream Processing
 *  File Name           :  drvesprocessor.h
 *  Author              :  
 *  Originated          :  12/12/2019
 *
 *  Description         :  Headers of SHIM Elementary Stream Processing
 *
 ******************************************************************************
 *  Modification History
 *  ----------------------------------------------------------------
 *  Revision:   1.0  Author:                           Date:
 ******************************************************************************/


#ifndef __DRVESPROCESSOR_H__
#define __DRVESPROCESSOR_H__

/*************************** INCLUDES & MACROCS *******************************/

/********************************** ENUMS *************************************/

typedef enum shim_esprocessor_pes_type
{
    SHIM_ESPROCESSOR_PES_TYPE_VIDEO,                 /*!< ES Processor PES type Video */ 
    SHIM_ESPROCESSOR_PES_TYPE_AUDIO,                 /*!< ES Processor PES type Audio */
    SHIM_ESPROCESSOR_PES_TYPE_UNDEF                  /*!< ES Processor PES type Undefined */
} SHIM_ESPROCESSOR_PES_TYPE;

/** @brief Specifies the type of point in a stream when an ES Processor
  * should switch between processing and discarding its input */
typedef enum t_SHIM_ESPROCESSOR_TRIGGER_TYPE
{
    SHIM_ESPROCESSOR_TRIGGER_TYPE_UNDEF = 0,
    SHIM_ESPROCESSOR_TRIGGER_TYPE_IMMEDIATE,            /*!< @brief The trigger condition is satisfied immediately */
    SHIM_ESPROCESSOR_TRIGGER_TYPE_PTS,                  /*!< @brief The trigger condition is satisfied when PTS in the range:
                                                           *   triggerPTS <= PTS <= (triggerPTS + triggerPTSTolerance) is reached
                                                           *   (triggerPTS + triggerPTSTolerance) shall be treated as a modular 33 bit number */
    SHIM_ESPROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY, /*!< @brief The trigger condition is satisfied when a splice discontinuity is reached
                                                           *   If SHIM_ESPROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY is set for both Process Until
                                                           *   and Process From, only the request at the head of the queue is satisfied */
    SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL,               /*!< @brief Cancel the current trigger condition */
    SHIM_ESPROCESSOR_TRIGGER_TYPE_LAST_VALUE
} SHIM_ESPROCESSOR_TRIGGER_TYPE;

/** @brief Specifies whether to set or cancel a condition which will result in a notification when it occurs */
typedef enum t_SHIM_ESPROCESSOR_NOTIFICATION_TYPE
{
    SHIM_ESPROCESSOR_NOTIFICATION_TYPE_UNDEF = 0,
    SHIM_ESPROCESSOR_NOTIFICATION_TYPE_PTS,     /*!< @brief Request a notification to occur when PTS in the range:
                                                          *   triggerPTS <= PTS <= (triggerPTS + triggerPTSTolerance) is reached
                                                          *   (triggerPTS + triggerPTSTolerance) shall be treated as a modular 33 bit number */
    SHIM_ESPROCESSOR_NOTIFICATION_TYPE_CANCEL,  /*!< @brief Cancel a notification request */
    SHIM_ESPROCESSOR_NOTIFICATION_TYPE_LAST_VALUE
} SHIM_ESPROCESSOR_NOTIFICATION_TYPE;


/******************************* STRUCTURES ***********************************/

typedef void (*SHIM_ESPROCESSOR_CALLBACK)(uint32_t notificationID, PTS triggerPTS);

/** @brief Structure to specify the exact point in a stream when an ES Processor
  * should switch between processing and discarding its input */
typedef struct shim_esprocessor_trigger_struct
{
    uint32_t                        notificationID;         /*!< @brief Client-supplied unique identifier for this trigger */
    SHIM_ESPROCESSOR_TRIGGER_TYPE   triggerType;            /*!< @brief Specifies the type of trigger */
    PTS                             triggerPTS;             /*!< @brief Trigger PTS value to use. Only valid if trigger type is SHIM_ESPROCESSOR_TRIGGER_TYPE_PTS */
    uint32_t                        triggerPTSTolerance;    /*!< @brief The tolerance to be added to the trigger PTS. Only valid if trigger type is SHIM_ESPROCESSOR_TRIGGER_TYPE_PTS */
    SHIM_ESPROCESSOR_CALLBACK       callback;               /*!< @brief Function to be called when trigger occurs */
} SHIM_ESPROCESSOR_TRIGGER;

/** @brief Structure to specify the exact point in a stream when an ES Processor should
  * raise a PTS notification */
typedef struct shim_esprocessor_notification_struct
{
    uint32_t                            notificationID;         /*!< @brief Client-supplied unique identifier for this notification */
    SHIM_ESPROCESSOR_NOTIFICATION_TYPE  notificationType;       /*!< @brief Specifies whether to set or cancel notification request */
    PTS                                 triggerPTS;             /*!< @brief The PTS that triggers the notification */
    uint32_t                            triggerPTSTolerance;    /*!< @brief The tolerance to be added to the trigger PTS */
    SHIM_ESPROCESSOR_CALLBACK           callback;               /*!< @brief Function to be called when trigger occurs */
} SHIM_ESPROCESSOR_NOTIFICATION;

typedef struct shim_esprocessor_device_setup_struct
{
    char                        consumer_devname[NDS_MAX_DEV_LENGTH];
    XCONNECTION                 XconNum;
    int32_t                     EsFilterFd;
    SHIM_ESPROCESSOR_PES_TYPE   ESF_ConsumerType;
} SHIM_ESPROCESSOR_DEVICE_SETUP;


/***************************** FUNCTION PROTOTYPES ****************************/

char*                   SHIM_ESProcessor_DeviceSetup       ( SHIM_ESPROCESSOR_DEVICE_SETUP Devicesetup);
int32_t                 SHIM_ESProcessor_SelectSource      ( XCONNECTION               XconNum,
                                                              SHIM_ESPROCESSOR_PES_TYPE pes_type);
int32_t                 SHIM_ESProcessor_ProcessUntil      ( XCONNECTION               XconNum,
                                                              SHIM_ESPROCESSOR_PES_TYPE pes_type,
                                            			      SHIM_ESPROCESSOR_TRIGGER  trigger);
int32_t                 SHIM_ESProcessor_ProcessFrom       ( XCONNECTION               XconNum,
                                            			      SHIM_ESPROCESSOR_PES_TYPE pes_type,
                                            			      SHIM_ESPROCESSOR_TRIGGER  trigger);
int32_t                 SHIM_ESProcessor_ResetSource (XCONNECTION               XconNum,
                                                             SHIM_ESPROCESSOR_PES_TYPE pes_type,
                                                             bool        esp_dev_resetflag);
#endif /* !__DRVESPROCESSOR_H__ */

