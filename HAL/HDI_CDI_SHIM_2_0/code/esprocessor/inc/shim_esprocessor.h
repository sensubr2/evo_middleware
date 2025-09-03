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
 *  File Name           :  shim_esprocessor.h
 *  Author              :  
 *  Originated          :  12/12/2019
 *
 *  Description         :  Headers of SHIM CDI Elementary Stream Processing device
 *
 ******************************************************************************
 *  Modification History
 *  ----------------------------------------------------------------
 *  Revision:   1.0  Author:                           Date:
 ******************************************************************************/


#ifndef __SHIM_ESPROCESSOR_H__
#define __SHIM_ESPROCESSOR_H__

/*************************** INCLUDES & MACROCS *******************************/

/* Gerneral Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include <errno.h>
#include <fcntl.h>

/* HDI Includes */
#include "hditype.h"

/* CDI Includes */
#include "esprocessor.h"

/* Internal Includes */
#include "drvesprocessor.h"

#ifndef INVALID
#define INVALID     -1
#endif /* ! INVALID */

/* ES Processing max no of Xconnection*/
#define SHIM_ESP_MAX_DECODER_XCONNECTION           2

/********************************** ENUMS *************************************/

/*!< @brief ES Processor state enum */
typedef enum _shim_esprocessor_state_enum
{
    SHIM_ESPROCESSOR_STATE_CLOSED,
    SHIM_ESPROCESSOR_STATE_OPENED,
    SHIM_ESPROCESSOR_STATE_ATTACHED,
    SHIM_ESPROCESSOR_STATE_CONFIGURED,
    SHIM_ESPROCESSOR_STATE_PROCESS_NOT_SET,
    SHIM_ESPROCESSOR_STATE_PROCESS_UNTIL,
    SHIM_ESPROCESSOR_STATE_PROCESS_FROM,
    SHIM_ESPROCESSOR_STATE_LAST
} SHIM_ESPROCESSOR_STATE_T;

typedef enum _shim_esprocessor_list_presence
{
    SHIM_ESP_PRESENCE_UNDEF,
    SHIM_ESP_PRESENCE_DISCOVERED
} SHIM_ESPROCESSOR_LIST_PRESENCE;


/******************************* STRUCTURES ***********************************/

/*!< @brief ES Processor PTS notification struct */
typedef struct t_SHIM_ESPROCESSOR_PTS_NOTIFICATION
{
    uint32_t                    id;                             /*!< @brief Id of this PTS notification */
    SHIM_ESPROCESSOR_CALLBACK   callback;                       /*!< @brief Function to call when matching notification received */
} SHIM_ESPROCESSOR_PTS_NOTIFICATION;

/*!< @brief ES Processor struct */
typedef struct shim_esprocessor_device_struct
{
    char                                name[NDS_MAX_DEV_LENGTH];   /*!< @brief ESP Device name */
    int32_t                             fd;                         /*!< @brief File handle for the device */
    int32_t                             instance;                   /*!< @brief esprocessor device index */
    SHIM_ESPROCESSOR_STATE_T            state;                      /*!< @brief Assignment status for the device */
    SHIM_ESPROCESSOR_PES_TYPE           pes_type;                   /*!< @brief Type of this decoder: audio or video */
    EsProcessorCapsEx                   capsEx;                     /*!< @brief ESP device capability struct */
    EsProcessorCapsV0                   capsV0;                     /*!< @brief ESP device capability V0 struct */
    uint32_t                            max_notifications;          /*!< @brief Maximum number of PTS notifications */
    int32_t                             eventMask;                  /*!< @brief To store subscribed ESP device event mask */
    SHIM_ESPROCESSOR_PTS_NOTIFICATION  *notifications;              /*!< @brief List of PTS notifications */
} SHIM_ESPROCESSOR_DEVICE;

typedef struct shim_esprocessor_Decoder_info_struct
{
    XCONNECTION                 XconNum;
    int32_t                     esfilterdevinst;
    int32_t                     EsFilterFd;
} SHIM_ESPROCESSOR_XCON_ESFILTER_INFO;

/*!< @brief ESP device instance context struct */
typedef struct shim_esp_device_instance_struct
{
    SHIM_ESPROCESSOR_DEVICE             device;                 /*!< @brief esprocessor device info */
    SHIM_ESPROCESSOR_XCON_ESFILTER_INFO esp_esfilter[SHIM_ESP_MAX_DECODER_XCONNECTION];            /*!< @brief attached decoder device info */
    SHIM_ESPROCESSOR_CALLBACK           from_callback;          /*!< @brief Function to be called for From notification */
    SHIM_ESPROCESSOR_CALLBACK           until_callback;         /*!< @brief Function to be called for Until notification */
    SHIM_ESPROCESSOR_LIST_PRESENCE      isPresence;             /*!< @brief Indicate if the device has been registered / discovered */
    bool                                monitor_set;            /*!< @brief Indicates if a device monitor is currently set */
    bool                                used;                   /*!< @brief Indicates if a device monitor is currently set */
    OS_EVENT                            *sem;                   /*!< @brief Semaphore to lock access to a single thread. */
    char                                DecoderDevName[NDS_MAX_DEV_LENGTH]; /*!< @brief ESP decoder device name . */
    uint32_t                            xcon_index;              /*!< @brief last xconnection  stored index */
} SHIM_ESP_INSTANCE;

/***************************** FUNCTION PROTOTYPES ****************************/

HDI_STATUS  SHIM_ESProcessor_Init                   ( void );

#endif /* !__SHIM_ESPROCESSOR_H__ */

