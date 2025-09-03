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
 *  File Name           :  shim_esprocessor.c
 *  Author              :  
 *  Originated          :  12/12/2019
 *
 *  Description         :  SHIM CDI device - Elementary Stream Processing
 *
 ******************************************************************************
 *  Modification History
 *  ----------------------------------------------------------------
 *  Revision:   1.0  Author:                           Date:
 ******************************************************************************/


/*************************** INCLUDES & MACROCS *******************************/

/* General Includes */
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <semaphore.h>
#include <pthread.h>
#include <poll.h>
#include <unistd.h>
#include <sys/select.h>     /* for mkfifo */
#include <sys/types.h>      /* for mkfifo */
#include <sys/stat.h>       /* for mkfifo */

/* Internal Includes */
#include "shim_debug.h"
#include "swconfig.h"
#include "ucos.h"
#include "shim_esprocessor.h"
#include "demuxelementaryfilter.h"

//#include "drvinit.h" /* This creates conflicts of 'PTS' type definition between HDI and CDI headers */

#ifndef DRIVER_BASE
#define DRIVER_BASE                         "/dev/nds/"
#endif /* !DRIVER_BASE */

/* ES Processing device */
#ifndef ESPROCESSOR_DEVICE_X
#define ESPROCESSOR_DEVICE_X                DRIVER_BASE"esprocessor"
#endif /* !ESPROCESSOR_DEVICE_X */

#ifndef MAX_NO_ES_PROCESSOR
#define MAX_NO_ES_PROCESSOR                 (2) /* Not defined projects device count 2 assinged for Audio and Video*/
#endif /* !MAX_NO_ES_PROCESSOR */

#define SHIM_ES_PROCESS_TASK_PRIORITY       (130) /* As same pritity as PES Data task */

#define SHIM_ESP_FIFO_NAME                  "/fifo/shim_esp_fifo"
#define SHIM_ESP_FIFO_MAX_FDS               (2)
#define SHIM_ESP_FIFO_READ_FD               (0)
#define SHIM_ESP_FIFO_WRITE_FD              (1)
#define SHIM_ESP_FIFO_MAX_CREATE_RETRIES    (5)
#define SHIM_ESP_DEFAULT_POLL_NFDS          (1)
#define SHIM_ESP_MAX_POLL_NFDS              (31 + SHIM_ESP_DEFAULT_POLL_NFDS)

/********************************** ENUMS *************************************/
/*!< @brief ES Processor Monitor action enum */
typedef enum shim_esp_monitor_action_enum
{
    SHIM_ESP_MONITOR_ACTION_REMOVE,
    SHIM_ESP_MONITOR_ACTION_ADD,
    SHIM_ESP_MONITOR_ACTION_TERMINATE,
    SHIM_ESP_MONITOR_ACTION_LAST
} SHIM_ESP_MONITOR_ACTION;

/****************************** STRUCTURES  ***********************************/

/*!< @brief ESP Monitor task message struct */
typedef struct shim_esp_monitor_task_msg_struct
{
    SHIM_ESP_MONITOR_ACTION     action;                 /*!< @brief ESP Monitor action */
    SHIM_ESP_INSTANCE           espInstance;            /*!< @brief ESP Instance */
} SHIM_ESP_MONITOR_TASK_MSG;

/**************************** GLOBAL VARIABLES  *******************************/

/*!< @brief Array of esprocessor devices sized by g_SHIM_esprocessor */
SHIM_ESP_INSTANCE           g_SHIM_esprocessor[MAX_NO_ES_PROCESSOR];
static bool                 g_SHIM_ESP_ProcessTaskKill = 0;

/*!< @brief To store ESP fifo read and write fd */
static int32_t              g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_MAX_FDS] = {(-1),(-1)};

/***************************** FUNCTION PROTOTYPES ****************************/

static HDI_STATUS   SHIM_ESProcessor_DeviceDiscovery            (void);
static int32_t      SHIM_ESProcessor_GetFreeInstanceID          (void);
static int32_t      SHIM_ESProcessor_GetInstanceByDecodername  (const char *Decodername);
static HDI_STATUS   SHIM_ESProcessor_CreateFifo                 (void);
static HDI_STATUS   SHIM_ESProcessor_CloseFifo                  (void);
static HDI_STATUS   SHIM_ESProcessor_SendActionMsgToMonitor     (SHIM_ESP_INSTANCE        *pEspInstance,
                                                                 SHIM_ESP_MONITOR_ACTION  action );
static void         SHIM_ESProcessor_EventMonitorTask           (void *data);
static int32_t      SHIM_ESProcessor_GetDeviceIdandXconIndex    (XCONNECTION XconNum,
                                                                 SHIM_ESPROCESSOR_PES_TYPE pes_type,
                                                                 int32_t *xcon_index);
static int32_t      SHIM_ESProcessor_GetXconNumIndexByDeviceID   (XCONNECTION XconNum,
                                                                       int32_t device_id );
static int32_t      SHIM_ESProcessor_GetDeviceIdByPesType       (SHIM_ESPROCESSOR_PES_TYPE pes_type);
static int32_t      SHIM_ESProcessor_GetDeviceIdByDeviceFD      (int32_t Devicefd);
static HDI_STATUS   SHIM_ESProcessor_LockDevice                 (OS_EVENT *sem);
static HDI_STATUS   SHIM_ESProcessor_UnLockDevice               (OS_EVENT *sem);
static uint32_t     SHIM_ESProcessor_GetNumOfActiveDevices      (void);
static int32_t      SHIM_ESProcessor_ReadNotificationEvent      (int32_t event_fd);
static int32_t      SHIM_ESProcessor_open                       (SHIM_ESPROCESSOR_DEVICE *pESprocessor);
static int32_t      SHIM_ESProcessor_Close                      (int32_t  DeviceFd);
static int32_t      SHIM_ESProcessor_DecoderAttachSink          (SHIM_ESP_INSTANCE *pESprocessorDev);
static int32_t      SHIM_ESProcessor_SetTrigger                 (SHIM_ESP_INSTANCE *p_esprocessorDev,
                                                                 const SHIM_ESPROCESSOR_TRIGGER *ptrigger,
                                                                 int32_t                        action,
                                                                 int32_t                        xcon_index);
static int32_t      SHIM_ESProcessor_SetNotification            ( XCONNECTION                XconNum,
                                                                  SHIM_ESPROCESSOR_PES_TYPE  pes_type,
                                                                  SHIM_ESPROCESSOR_TRIGGER   trigger);

/*************************** FUNCTION DEFINITIONS *****************************/

/*******************************************************************************
 * Function     :   SHIM_ESProcessor_Init()
 * Inputs       :   None
 * Ouputs       :   None
 * Returns      :   HDI_STATUS
 *                    OK/NOT_OK
 * Description  :   This function will initialize the ES Processor devices
 ******************************************************************************/
HDI_STATUS SHIM_ESProcessor_Init (void)
{
    HDI_STATUS ret;

    if((ret = SHIM_ESProcessor_DeviceDiscovery()) != OK)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Failed to discover ESP Process device entries!!");
    }

    if((ret = (UBYTE)OSAddTask(SHIM_ESProcessor_EventMonitorTask, SHIM_ES_PROCESS_TASK_PRIORITY, NULL, 0)) != OS_NO_ERR)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Unable to create ESP Process task!!");
    }

    return ret;
}

/*******************************************************************************
 * Function     :   SHIM_ESProcessor_DeviceDiscovery()
 * Inputs       :   None
 * Ouputs       :   None
 * Returns      :   HDI_STATUS
 *                  OK/NOT_OK
 * Description  :   This function will perform ES processor device discovery
 ******************************************************************************/
static HDI_STATUS SHIM_ESProcessor_DeviceDiscovery (void)
{
    HDI_STATUS  ret = OK;
    int32_t     retval=OK;
    uint32_t    instance;
    char        devName[NDS_MAX_DEV_LENGTH];
    int32_t     open_fd;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");
    memset((char *)g_SHIM_esprocessor, 0, (MAX_NO_ES_PROCESSOR * sizeof(SHIM_ESP_INSTANCE)));
    
    for(instance = 0; instance < MAX_NO_ES_PROCESSOR; instance++)
    {   
        memset(devName, 0, NDS_MAX_DEV_LENGTH);
        sprintf(devName, "%s%d", ESPROCESSOR_DEVICE_X, instance);
        open_fd = ESPROCESSOR_OPEN(devName, O_RDWR);
        if(open_fd < 0)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Device[%s] open fails with errno=[%d, %s]",devName,errno,strerror(errno));
            ret = NOT_OK;
        }
        else
        {
            retval = ESPROCESSOR_IOCTL(open_fd, ESPROCESSOR_GET_CAPS_EX_VERSIONS, &g_SHIM_esprocessor[instance].device.capsEx.version);
            if(retval != OK)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_GET_CAPS_EX_VERSIONS failed errno=[%d, %s]",errno,strerror(errno));
                ret = NOT_OK;
            }
            
            switch(g_SHIM_esprocessor[instance].device.capsEx.version)
            {
                case ESPROCESSOR_CAP_V0:
                {
                    g_SHIM_esprocessor[instance].device.capsEx.capability      = (void *)&g_SHIM_esprocessor[instance].device.capsV0;
                    g_SHIM_esprocessor[instance].device.capsEx.capabilitySize  = sizeof(g_SHIM_esprocessor[instance].device.capsV0);
    
                    retval = ESPROCESSOR_IOCTL(open_fd, ESPROCESSOR_GET_CAPS_EX, &g_SHIM_esprocessor[instance].device.capsEx);
                    if((retval != OK))
                    {
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_GET_CAPS_EX fail with errno=[%d, %s]",errno,strerror(errno));
                        ret = NOT_OK;
                    }
                    else
                    {
                            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Device[%s] capEx[ESPROCESSOR_CAP_V0] numEsFilterConnectionsMax[%u] numNotificationBlocksMax[%u]",
                                        devName,g_SHIM_esprocessor[instance].device.capsV0.numEsFilterConnectionsMax,
                                        g_SHIM_esprocessor[instance].device.capsV0.numNotificationBlocksMax);
    
                        g_SHIM_esprocessor[instance].device.instance            = instance;
                        memset((char *)g_SHIM_esprocessor[instance].device.name, 0, NDS_MAX_DEV_LENGTH);
                        strcpy((char *)g_SHIM_esprocessor[instance].device.name, devName);
                        g_SHIM_esprocessor[instance].device.max_notifications   = g_SHIM_esprocessor[instance].device.capsV0.numNotificationBlocksMax;
                        g_SHIM_esprocessor[instance].device.notifications       = NULL;
                    }
                }
                break;
                default:
                {
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_GET_CAPS_EX_VERSIONS unsupported version[%d]",g_SHIM_esprocessor[instance].device.capsEx.version);
                    ret = NOT_OK;
                }
            }

            retval=ESPROCESSOR_CLOSE (open_fd);
            if(retval != 0)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"Device close fail with errno=[%d, %s]",errno,strerror(errno));
                ret = NOT_OK;
            }
            else
            {
                g_SHIM_esprocessor[instance].device.state    = SHIM_ESPROCESSOR_STATE_CLOSED;
                g_SHIM_esprocessor[instance].device.pes_type = SHIM_ESPROCESSOR_PES_TYPE_UNDEF;
            }
        }

        g_SHIM_esprocessor[instance].from_callback  = NULL;
        g_SHIM_esprocessor[instance].until_callback = NULL;
        g_SHIM_esprocessor[instance].monitor_set    = FALSE;
        g_SHIM_esprocessor[instance].used           = FALSE;
        g_SHIM_esprocessor[instance].isPresence     = SHIM_ESP_PRESENCE_DISCOVERED;
        g_SHIM_esprocessor[instance].sem            = OSSemCreate(1);
        if(!g_SHIM_esprocessor[instance].sem)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ESprocessor sem creation failed!!");
            ret= NOT_OK;
        }
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status = %d", ret);
    return ret;
}

/*******************************************************************************
 * Function     :   SHIM_ESProcessor_GetFreeInstanceID()
 * Inputs       :   None
 * Ouputs       :   None
 * Returns      :   Free device instance slot ID of ESP device
 * Description  :   This function will find and return first available free ESP device instance slot
 ******************************************************************************/
static int32_t SHIM_ESProcessor_GetFreeInstanceID (void)
{
    uint32_t device_id;
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    for(device_id=0; device_id < MAX_NO_ES_PROCESSOR; device_id++)
    {
        if((SHIM_ESP_PRESENCE_DISCOVERED == g_SHIM_esprocessor[device_id].isPresence) \
             && (FALSE == g_SHIM_esprocessor[device_id].used))
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR, SHIM_LOG_DEBUG_MED, "ES processor DeviceID[%d]",device_id);
            break;
        }
    }

    if(device_id == MAX_NO_ES_PROCESSOR)
    {
        device_id = INVALID;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "No free ES processor device is available");
    }
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "device id= %d", device_id);
    return device_id;
}

/*******************************************************************************
 * Function     :   SHIM_ESProcessor_GetInstanceByDecodername()
 * Inputs       :   ESP device name
 * Ouputs       :   None
 * Returns      :   device instance slot ID of ESP device
 * Description  :   This function will find and return given ESP device name instance slot
 ******************************************************************************/
static int32_t SHIM_ESProcessor_GetInstanceByDecodername (const char *Decodername)
{
    uint32_t device_id;
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    for(device_id=0; device_id < MAX_NO_ES_PROCESSOR; device_id++)
    {
        if((TRUE == g_SHIM_esprocessor[device_id].used) \
             && ((strcmp(Decodername, g_SHIM_esprocessor[device_id].DecoderDevName) == 0)))
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR, SHIM_LOG_DEBUG_MED, "Decoder name[%s] device_id[%d]",Decodername,device_id);
            break;
        }
    }

    if(device_id == MAX_NO_ES_PROCESSOR)
    {
        device_id = INVALID;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Decoder name Not present");
    }
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "device id= %d", device_id);
    return device_id;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_CreateFifo()
 * Inputs       :  None
 * Ouputs       :  None
 * Returns      :  HDI_STATUS
 *                 OK/NOT_OK
 * Description  :  This function will Create Fifo mechanisum for ES processor
 *                 device functions where the poll in the task will be waked-up,
 *                 when ever there are specific request coming to the device
 ******************************************************************************/
static HDI_STATUS SHIM_ESProcessor_CreateFifo (void)
{
    HDI_STATUS  ret = NOT_OK;
    int32_t     file_id = 0;
    char        file_name[32] = SHIM_ESP_FIFO_NAME;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD]  = -1;
    g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD] = -1;
    
    /* Create fifo */
    while((ret = mkfifo(file_name, (mode_t)(S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP)) < 0) \
        && (errno == EEXIST) && (file_id < SHIM_ESP_FIFO_MAX_CREATE_RETRIES)) /* while it fails because of existing file */
    {
        file_id++;
        /* create new file name */
        sprintf(file_name, "%s%d", SHIM_ESP_FIFO_NAME, file_id);
    }

    if(ret == 0)
    {
        /* Open Fifo in read only mode */
        g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD] = open(file_name, (O_RDONLY | O_NONBLOCK));
        if(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD] == -1)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "open(%s) with read mode failed errno=[%d, %s]",file_name,errno,strerror(errno));
        }
        else
        {
            /* Remove the o_nonblock flag */
            ret = fcntl(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD], F_SETFL, O_RDONLY);
            if(ret < 0)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "fcntl read cal failed errno=[%d, %s]",errno,strerror(errno));
            }
            else
            {
                /* Open same fifo in write mode */
                g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD] = open(file_name, (O_WRONLY | O_NONBLOCK));
                if(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD] == -1)
                {
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "open(%s) with write mode failed errno=[%d, %s]",file_name,errno,strerror(errno));
                }
                else
                {
                    /* Remove the o_nonblock flag */
                    ret = fcntl(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD], F_SETFL, O_WRONLY);
                    if(ret < 0)
                    {
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "fcntl write call failed errno=[%d, %s]",errno,strerror(errno));
                    }
                    else
                    {
                        /* unlink the file */
                        ret = unlink(file_name);
                        if(ret < 0)
                        {
                            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "unlink(%s) failed errno=[%d, %s]",file_name,errno,strerror(errno));
                        }
                    }
                }
            }
        }

        /* in case of an error close opend fd's */
        if(ret < 0)
        {
            SHIM_ESProcessor_CloseFifo();
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Failed to create fifo");
            ret = NOT_OK;
        }
        else
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_LOW, "SHIM ESP FIFO created with RW mode!");
            ret = OK;
        }
    }
    else
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "mkfifo failed errno[%d, %s]",errno,strerror(errno));
        ret = NOT_OK;
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status = %d", ret);
    return ret;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_CloseFifo()
 * Inputs       :  None
 * Ouputs       :  None
 * Returns      :  HDI_STATUS
 *                 OK/NOT_OK
 * Description  :  This function will close Fifo Fds which are opened!
 ******************************************************************************/
static HDI_STATUS SHIM_ESProcessor_CloseFifo (void)
{
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    if(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD] > 0)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_LOW, "Write Internal Fifo Fd[%d] closed!", g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD]);
        close(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD]);
        g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD] = -1;
    }
    if(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD] > 0)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_LOW, "Read Internal Fifo Fd[%d] closed!", g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD]);
        close(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD]);
        g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD] = -1;
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "OK");
    return OK;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_GetDeviceIdByXconnection()
 * Inputs       :  XconNum - Xconnection Number
 * Ouputs       :  int32_t *xcon_index 
 * Returns      :  Device Instance ID of ESP device
 * Description  :  This function will check and returns ESP device instance id 
 *                 based on given Xconnection number.
 ******************************************************************************/
static int32_t SHIM_ESProcessor_GetDeviceIdandXconIndex (XCONNECTION XconNum,
                                                 SHIM_ESPROCESSOR_PES_TYPE pes_type,
                                                 int32_t *xcon_index)
{
    int32_t device_id = 0;
    int32_t Xconid = 0;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    *xcon_index = INVALID ;
    
    for(device_id = 0; device_id < MAX_NO_ES_PROCESSOR; device_id++)
    {
        if((TRUE == g_SHIM_esprocessor[device_id].used) \
            && (pes_type == g_SHIM_esprocessor[device_id].device.pes_type)) 
        {
           for(Xconid = 0; Xconid < SHIM_ESP_MAX_DECODER_XCONNECTION; Xconid++)
           {
               if(XconNum == g_SHIM_esprocessor[device_id].esp_esfilter[Xconid].XconNum)
               {
                   *xcon_index = Xconid;
                   break;
               }
            } 
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "XconNum[%u] XconIndex[%d] DeviceID [%d]",XconNum,*xcon_index,device_id);
        }
        if(*xcon_index != INVALID)
        {
            break;
        }
    }

    if(device_id == MAX_NO_ES_PROCESSOR)
    {
        device_id = INVALID;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Invalid device_id Xcon[%u] not present in list",XconNum);
    }
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "device id= %d", device_id);
    
    return device_id;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_GetXconNumIndexByDeviceID()
 * Inputs       :  XconNum - Xconnection Number
 * Inputs       :  device_id - Device Instance ID
 * Returns      :  Index Xcon for the device id  
 * Description  :  This function will check and returns Index Xcon  
 *                 based on given Xconnection number and device_id.
 ******************************************************************************/
static int32_t SHIM_ESProcessor_GetXconNumIndexByDeviceID(XCONNECTION XconNum,
                                                     int32_t device_id)
{
    int32_t xcon_index = 0;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    for(xcon_index = 0; xcon_index < SHIM_ESP_MAX_DECODER_XCONNECTION; xcon_index++)
    {
        if(XconNum == g_SHIM_esprocessor[device_id].esp_esfilter[xcon_index].XconNum)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "XconNum[%u] presented in XconIndex[%d] DeviceID [%d]",XconNum,xcon_index,device_id);
            break;
        }
    }

    if(xcon_index == SHIM_ESP_MAX_DECODER_XCONNECTION)
    {
        xcon_index = g_SHIM_esprocessor[device_id].xcon_index;
        g_SHIM_esprocessor[device_id].xcon_index = ( xcon_index + 1 ) % SHIM_ESP_MAX_DECODER_XCONNECTION; 
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "XconNum[%u] Assigned to XconIndex[%d] DeviceID [%d]",XconNum,xcon_index,device_id);
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "XconNum Index = %d", xcon_index);
    
    return xcon_index;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_GetDeviceIdByPesType()
 * Inputs       :  pes_type - ESP device pes type
 * Ouputs       :  None
 * Returns      :  Device Instance ID of ESP device
 * Description  :  This function will check and returns ESP device instance id 
 *                 based on given pes type.
 ******************************************************************************/
static int32_t SHIM_ESProcessor_GetDeviceIdByPesType (SHIM_ESPROCESSOR_PES_TYPE pes_type)
{
    int32_t device_id;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    for(device_id = 0; device_id < MAX_NO_ES_PROCESSOR; device_id++)
    {
        if((TRUE == g_SHIM_esprocessor[device_id].used) \
             && (pes_type == g_SHIM_esprocessor[device_id].device.pes_type))
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "PES type[%u] DeviceID[%d]",pes_type,device_id);
            break;
        }
    }

    if(device_id == MAX_NO_ES_PROCESSOR)
    {
        device_id = INVALID;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Invalid device_id PES type[%u] not present in list",pes_type);
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "device id= %d", device_id);
    return device_id;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_GetDeviceIdByDeviceFD()
 * Inputs       :  Devicefd - ESP device fd
 * Ouputs       :  None
 * Returns      :  Device Instance ID of ESP device
 * Description  :  This function will check and returns ESP device instance id 
 *                 based on given device fd.
 ******************************************************************************/
static int32_t SHIM_ESProcessor_GetDeviceIdByDeviceFD (int32_t Devicefd)
{
    int32_t device_id = 0;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    for (device_id = 0; device_id < MAX_NO_ES_PROCESSOR; device_id++)
    {
        if((TRUE == g_SHIM_esprocessor[device_id].used) \
             && (Devicefd == g_SHIM_esprocessor[device_id].device.fd))
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ES processor DeviceFd[%u] DeviceID [%d]",Devicefd,device_id);
            break;
        }
    }
    if(device_id == MAX_NO_ES_PROCESSOR)
    {
        device_id = INVALID;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Invalid device_id DeviceFd[%u] not present in list",Devicefd);
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "device id= %d", device_id);
    return device_id;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_LockDevice()
 * Inputs       :  ESP device semaphore handle
 * Ouputs       :  None
 * Returns      :  HDI_STATUS
 *                 OK/NOT_OK
 * Description  :  This function will call sem_pend() of given ESP device instance semaphore
 ******************************************************************************/
static HDI_STATUS SHIM_ESProcessor_LockDevice (OS_EVENT *sem)
{
    HDI_STATUS  retval = OK;
    UBYTE       os_err;
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    if(sem == NULL)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Invalid semaphore handle %u",sem);
        retval = NOT_OK;
    }
    else
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_LOW, "ES processor device semaphore handle %u", sem);
        OSSemPend(sem, 0, &os_err);
        if(os_err != OS_NO_ERR)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Pend on the semaphore failed");
            retval = NOT_OK;
        }
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_UnLockDevice()
 * Inputs       :  ESP device semaphore handle
 * Ouputs       :  None
 * Returns      :  HDI_STATUS
 *                 OK/NOT_OK
 * Description  :  This function will call sem_post() of given ESP device instance semaphore
 ******************************************************************************/
static HDI_STATUS SHIM_ESProcessor_UnLockDevice (OS_EVENT *sem)
{
    HDI_STATUS  retval = OK;
    OS_STATUS   os_ret;
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    if(sem == NULL)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Invalid semaphore handle %u",sem);
        retval = NOT_OK;
    }
    else
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_LOW, "ES processor device semaphore handle %u", sem);
        os_ret = OSSemPost(sem);
        if(os_ret != OS_NO_ERR)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Posting on the semaphore failed");
            retval = NOT_OK;
        }
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_SendActionMsgToMonitor()
 * Inputs       :  pEspInstance - Pointing to ESP Instance structure
 *                 action       - Message Action Type
 * Ouputs       :  None
 * Returns      :  HDI_STATUS
 *                 OK/NOT_OK
 * Description  :  This function will post action message to Monitor task
 ******************************************************************************/
static HDI_STATUS SHIM_ESProcessor_SendActionMsgToMonitor (SHIM_ESP_INSTANCE        *pEspInstance,
                                                           SHIM_ESP_MONITOR_ACTION  action)
{
    SHIM_ESP_MONITOR_TASK_MSG   msg;
    uint32_t                    writelen;
    int32_t                     wrote;
    int32_t                     retval;
    
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");
    writelen = sizeof(SHIM_ESP_MONITOR_TASK_MSG);

    /* Initalise the message struct */
    memset((UBYTE *)&msg, 0, writelen);
    
    /* Copy ESP instance info */
    msg.action = action;
    memcpy((UBYTE *)&msg.espInstance, (UBYTE *)pEspInstance,sizeof(SHIM_ESP_INSTANCE));
    
    /* Send ESP instance messge to the task */
    wrote = write(g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_WRITE_FD], &msg, writelen);

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"Action[%d] request to ESP device[%s fd:%d] monitoring task! wrote:%d", 
                action,msg.espInstance.device.name, msg.espInstance.device.fd,wrote);

    retval = ((writelen == wrote)? OK : NOT_OK);
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*******************************************************************************
 * Function     :  SHIM_ESProcessor_EventMonitorTask()
 * Inputs       :  data - void pointer
 * Ouputs       :  None
 * Returns      :  None
 * Description  :  SHIM ES processor device event poll handler task
 ******************************************************************************/
static void SHIM_ESProcessor_EventMonitorTask (void *data)
{
    int32_t                     ret = -1;
    int32_t                     pos = 0, count = 0, idx;
    struct pollfd               poll_list[SHIM_ESP_MAX_POLL_NFDS];
    nfds_t                      nfds;
    int32_t                     poll_retval=0;
    uint32_t                    readlen = 0;
    SHIM_ESP_MONITOR_TASK_MSG   fifomsg[SHIM_ESP_MAX_POLL_NFDS];
    UBYTE                       fifoMsgCount = 0;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"data = %p", data);

    if((g_SHIM_ESP_ProcessTaskKill = SHIM_ESProcessor_CreateFifo()) != OK)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Failed to discover ESP Processor fifo!!");
    }
    else
    {
        memset((UBYTE *)&poll_list, 0, sizeof(poll_list));
        memset((UBYTE *)&fifomsg, 0, sizeof(fifomsg));
        
        poll_list[SHIM_ESP_FIFO_READ_FD].fd         = g_SHIM_ESP_fifoFd[SHIM_ESP_FIFO_READ_FD];
        poll_list[SHIM_ESP_FIFO_READ_FD].events     = (short) ((uint16_t)POLLIN | (uint16_t)POLLPRI);
        poll_list[SHIM_ESP_FIFO_READ_FD].revents    = 0;
        nfds = SHIM_ESP_DEFAULT_POLL_NFDS;
    }    

    while(g_SHIM_ESP_ProcessTaskKill == 0)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_LOW,"Num of poll_list to poll = %d", nfds);
        if(nfds > 0)
        {
            pos=0;
            /* Start an infinite poll for events */
            poll_retval = poll(poll_list, nfds, -1);
            if(poll_retval < 0)
            {
                /* poll error */
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"poll failed errno=[%d, %s]",errno,strerror(errno));
            }
            else
            {
                if((uint16_t)poll_list[SHIM_ESP_FIFO_READ_FD].revents & ((uint16_t)POLLHUP | (uint16_t)POLLERR | (uint16_t)POLLNVAL))
                {
                    /* Problem with the request */
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"Error on file descriptor revents 0x%x fd %d", poll_list[pos].revents, poll_list[pos].fd);
                }

                if((uint16_t)(poll_list[SHIM_ESP_FIFO_READ_FD].revents) & ((uint16_t)POLLIN | (uint16_t)POLLPRI))
                {
                    readlen = read(poll_list[SHIM_ESP_FIFO_READ_FD].fd, &fifomsg[fifoMsgCount], sizeof(SHIM_ESP_MONITOR_TASK_MSG));
                    if(readlen == (uint32_t)sizeof(SHIM_ESP_MONITOR_TASK_MSG))
                    {
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"Action[%d] msg rxd ESP device[%s fd:%d] read:%d",
                        fifomsg[fifoMsgCount].action,fifomsg[fifoMsgCount].espInstance.device.name, fifomsg[fifoMsgCount].espInstance.device.fd,readlen);
                        fifoMsgCount++;
                    }
                    poll_retval--;
                    /* Clear the received events field */
                    poll_list[SHIM_ESP_FIFO_READ_FD].revents = 0;

                }

                if(poll_retval > 0)
                {
                    for(pos = SHIM_ESP_DEFAULT_POLL_NFDS; pos < nfds; pos++)
                    {
                        if((uint16_t)poll_list[pos].revents & ((uint16_t)POLLHUP | (uint16_t)POLLERR | (uint16_t)POLLNVAL))
                        {
                            /* Problem with the request */
                            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"Error on file descriptor revents 0x%x fd %d", poll_list[pos].revents, poll_list[pos].fd);
                        }
                    
                        if((uint16_t)(poll_list[pos].revents) & ((uint16_t)POLLIN | (uint16_t)POLLPRI))
                        {
                            ret = SHIM_ESProcessor_ReadNotificationEvent(poll_list[pos].fd);
                            if(ret == OK)
                            {
                                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"ESP fd %d notified! nfds:%d", poll_list[pos].fd, nfds);
                                nfds--;
                                for (idx = pos; idx < nfds; idx++)
                                {
                                    memcpy((UBYTE *)&poll_list[idx], (UBYTE *)&poll_list[idx + 1],sizeof(struct pollfd));
                                }
                                memset((UBYTE *)&poll_list[idx], 0,sizeof(struct pollfd));
                            }
                            poll_retval--;
                        }

                        /* Clear the received events field */
                        poll_list[pos].revents = 0;
                    }
                }

                for(count = (fifoMsgCount - 1); count >= 0; count--)
                {
                    switch(fifomsg[count].action)
                    {
                        case SHIM_ESP_MONITOR_ACTION_ADD:
                        {
                            for(pos = 0; pos < nfds; pos++)
                            {
                                if(poll_list[pos].fd == fifomsg[count].espInstance.device.fd)
                                {
                                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"ESP device[%s fd:%d] already exist -> Ignored! nfds:%d", 
                                                    fifomsg[count].espInstance.device.name,
                                                    fifomsg[count].espInstance.device.fd, nfds);
                                    /* Already exist */
                                    break;
                                }
                            }
                            
                            if(pos == nfds)
                            {
                                poll_list[nfds].fd         = fifomsg[count].espInstance.device.fd;
                                poll_list[nfds].events     = (short)((uint16_t)POLLIN | (uint16_t)POLLPRI);
                                poll_list[nfds].revents    = 0;
                                nfds++;
                                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"ESP device[%s fd:%d] added to monitor! nfds:%d", 
                                                fifomsg[count].espInstance.device.name,
                                                fifomsg[count].espInstance.device.fd, nfds);
                            }
                        }
                        break;

                        case SHIM_ESP_MONITOR_ACTION_REMOVE:
                        {
                            for(pos = SHIM_ESP_DEFAULT_POLL_NFDS; pos < nfds; pos++)
                            {
                                if(poll_list[pos].fd == fifomsg[count].espInstance.device.fd)
                                {
                                    nfds--;
                                    for (idx = pos; idx < nfds; idx++)
                                    {
                                        memcpy((UBYTE *)&poll_list[idx], (UBYTE *)&poll_list[idx + 1],sizeof(struct pollfd));
                                    }
                                    memset((UBYTE *)&poll_list[idx], 0,sizeof(struct pollfd));
                                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"ESP device[%s fd:%d] removed from monitor! nfds:%d", 
                                                    fifomsg[count].espInstance.device.name,
                                                    fifomsg[count].espInstance.device.fd, nfds);
                                }           
                            }
                        }
                        break;

                        default:
                        {
                            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"Unkown action[%d] ESP fd:%d nfds:%d", fifomsg[count].action,poll_list[nfds].fd, nfds);
                        }
                        break;
                    }
                }
                fifoMsgCount = 0;
            }
        }
        else
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"No fd to poll.. Sleep for 5Secs!");
            /* Sleep for 5 secs */
            OSTimeDly(500);
        }
    }

    SHIM_ESProcessor_CloseFifo();
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT,"Task Terminated!");

    return;
}

/*===========================================================================*/
static int32_t SHIM_ESProcessor_open (SHIM_ESPROCESSOR_DEVICE *pESprocessor)
{
   int32_t             open_fd=INVALID;
   int32_t             retval = OK;

   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    if( pESprocessor != NULL)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"ES processor Device Name[%s]",pESprocessor->name);
        open_fd  = ESPROCESSOR_OPEN(pESprocessor->name, O_RDWR);
        if(open_fd < 0)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Open of ES processor FAILED with errno=[%d, %s]",errno,strerror(errno));
            retval = NOT_OK;
        }
        else
        {
            pESprocessor->fd = open_fd;
            pESprocessor->state= SHIM_ESPROCESSOR_STATE_OPENED;
        }
    }
    else
    {
      retval = NOT_OK;
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
static int32_t SHIM_ESProcessor_Close (int32_t  DeviceFd)
{
   int32_t             retval = OK;
   int32_t             device_id;
   SHIM_ESPROCESSOR_DEVICE    *pESprocessor = NULL;
   SHIM_ESP_INSTANCE   *pESprocessorDev = NULL;

   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id = SHIM_ESProcessor_GetDeviceIdByDeviceFD(DeviceFd);
    if( device_id != INVALID)
    {
        pESprocessor = &g_SHIM_esprocessor[device_id].device;
        pESprocessorDev = &g_SHIM_esprocessor[device_id];

        retval  = ESPROCESSOR_CLOSE(pESprocessor->fd);
        if(retval != 0)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"Device close fail with errno=[%d, %s]",errno,strerror(errno));
        }
        else
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"Device [%s] Moved to Closed state ",pESprocessor->name);
            pESprocessor->fd = INVALID;
            pESprocessor->state= SHIM_ESPROCESSOR_STATE_CLOSED;
            pESprocessor->pes_type= SHIM_ESPROCESSOR_PES_TYPE_UNDEF;
            if(pESprocessor->notifications != NULL)
            {
                (void)free(pESprocessor->notifications);
            }
            pESprocessorDev->used = FALSE;
            memset(pESprocessorDev->DecoderDevName, 0,NDS_MAX_DEV_LENGTH);
            pESprocessorDev->xcon_index=0;
        }
    }
    else
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "device_id [%d] not matched",device_id);
        retval = NOT_OK;
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
static int32_t SHIM_ESProcessor_DecoderAttachSink( SHIM_ESP_INSTANCE    *pESprocessorDev)
{
    int32_t     retval = OK;
    DeviceName  decoder_name;
    SHIM_ESPROCESSOR_DEVICE *pESprocessor = NULL;
    int32_t     i = 0;
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    if( pESprocessorDev != NULL)
    {
        pESprocessor = &pESprocessorDev->device; 

        decoder_name.name = pESprocessorDev->DecoderDevName;
        decoder_name.length = strlen(pESprocessorDev->DecoderDevName) +1;

        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_ATTACH_SINK ESP[%s,fd:%d] PesType[%d] Decoder[%s]",pESprocessor->name,pESprocessor->fd,pESprocessor->pes_type,decoder_name.name);

        retval = ESPROCESSOR_IOCTL(pESprocessor->fd, ESPROCESSOR_ATTACH_SINK, &decoder_name);
        if(retval != OK)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_ATTACH_SINK failed errno=[%d, %s]",errno,strerror(errno));
        }
        else
        {
            pESprocessor->state= SHIM_ESPROCESSOR_STATE_ATTACHED;
            pESprocessor->notifications = malloc(sizeof(*(pESprocessor->notifications)) * pESprocessor->max_notifications);
            if(pESprocessor->notifications == NULL)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Failed to allocate memory for %u notifications",
                                pESprocessor->max_notifications);
            }
            else
            {
                for (i = 0U; i < pESprocessor->max_notifications; i++)
                {
                    pESprocessor->notifications[i].callback = NULL;
                }
            }
        }
    }
    else
    {
        retval = NOT_OK;
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
char* SHIM_ESProcessor_DeviceSetup (SHIM_ESPROCESSOR_DEVICE_SETUP Devicesetup)
{
    int32_t      retval  = OK;
    int32_t      device_id = INVALID;
    SHIM_ESPROCESSOR_DEVICE    *pESprocessor = NULL;
    SHIM_ESP_INSTANCE   *pESprocessorDev = NULL;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id =  SHIM_ESProcessor_GetInstanceByDecodername ( Devicesetup.consumer_devname );
    if(device_id == INVALID)
    {
        device_id = SHIM_ESProcessor_GetFreeInstanceID();
        if(device_id != INVALID)
        {
            pESprocessorDev = &g_SHIM_esprocessor[device_id];
            pESprocessor    = &g_SHIM_esprocessor[device_id].device;
            pESprocessorDev->device.pes_type = Devicesetup.ESF_ConsumerType;

            retval = SHIM_ESProcessor_open(pESprocessor);
            if(retval != OK)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ES processor FAILED to open");
            }
            else
            {
                memset(pESprocessorDev->DecoderDevName, 0,NDS_MAX_DEV_LENGTH);
                strncpy(pESprocessorDev->DecoderDevName,Devicesetup.consumer_devname,strlen(Devicesetup.consumer_devname));
 
                retval = SHIM_ESProcessor_DecoderAttachSink(pESprocessorDev);
                if(retval != OK)
                {
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ES processor FAILED to AttachSink");
                }
                else
                {
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"ioctl DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE PesType[%u],EsFilterFd[%d],EsFilterIdx[%d]",
                                                                              Devicesetup.ESF_ConsumerType,Devicesetup.EsFilterFd,pESprocessorDev->xcon_index);
                    retval = ESPROCESSOR_IOCTL(Devicesetup.EsFilterFd, DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE,&pESprocessorDev->esp_esfilter[pESprocessorDev->xcon_index].esfilterdevinst);
                    if(retval != OK)
                    {
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"ioctl DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE FAILED with errno=[%d, %s]",errno,strerror(errno));
                    }
                    else
                    {
                        pESprocessorDev->esp_esfilter[pESprocessorDev->xcon_index].EsFilterFd = Devicesetup.EsFilterFd;
                        pESprocessorDev->used = TRUE;
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"EsFilter DeviceInstance[%d]",pESprocessorDev->esp_esfilter[pESprocessorDev->xcon_index].esfilterdevinst);
                    }
                }
                if (retval != OK)
                {
                     retval=ESPROCESSOR_CLOSE (pESprocessor->fd);
                     if(retval != OK)
                     {
                          ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"Device close fail with errno=[%d, %s]",errno,strerror(errno));
                     }
                     pESprocessor->state= SHIM_ESPROCESSOR_STATE_CLOSED;
                     pESprocessorDev->device.pes_type = SHIM_ESPROCESSOR_PES_TYPE_UNDEF;
                     pESprocessor->fd=0;
                }
            }
       }
       else
       {
           ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "No free ES processor available!");
       } 
    }
    else
    {
        pESprocessorDev = &g_SHIM_esprocessor[device_id];
        pESprocessor    = &g_SHIM_esprocessor[device_id].device;

        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"ioctl DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE PesType[%u],EsFilterFd[%d],EsFilterIdx[%d]",
                                                                              Devicesetup.ESF_ConsumerType,Devicesetup.EsFilterFd,pESprocessorDev->xcon_index);
        retval = ESPROCESSOR_IOCTL(Devicesetup.EsFilterFd, DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE,&pESprocessorDev->esp_esfilter[pESprocessorDev->xcon_index].esfilterdevinst);
        if(retval != OK)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"ioctl DEMUX_ELEMENTARYFILTER_GET_DEVICE_INSTANCE FAILED with errno=[%d, %s]",errno,strerror(errno));
        }
        else
        {
            pESprocessorDev->esp_esfilter[pESprocessorDev->xcon_index].EsFilterFd = Devicesetup.EsFilterFd;
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"EsFilter DeviceInstance[%d]",pESprocessorDev->esp_esfilter[pESprocessorDev->xcon_index].esfilterdevinst);
        }
    }

   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT,  "ES Filter output device name[%s]",pESprocessor->name);
   return (pESprocessor->name);
}

/*===========================================================================*/
int32_t  SHIM_ESProcessor_SelectSource      ( XCONNECTION               XconNum,
                                                 SHIM_ESPROCESSOR_PES_TYPE pes_type)
{
   int32_t      retval = OK;
   int32_t      device_id=0;
   SHIM_ESPROCESSOR_DEVICE    *pESprocessor = NULL;
   int32_t events = 0;
   int32_t xcon_index = 0;
   SHIM_ESP_INSTANCE   *pESprocessorDev = NULL;

   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id = SHIM_ESProcessor_GetDeviceIdByPesType(pes_type);
    if(device_id != INVALID)
    {
        pESprocessor = &g_SHIM_esprocessor[device_id].device;
        pESprocessorDev = &g_SHIM_esprocessor[device_id];

        if (OK == SHIM_ESProcessor_LockDevice(pESprocessorDev->sem))
        {   
            xcon_index = SHIM_ESProcessor_GetXconNumIndexByDeviceID(XconNum,device_id);
            pESprocessorDev->esp_esfilter[xcon_index].XconNum = XconNum;

            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_SELECT_SOURCE ESP[%s,fd:%d],PesType[%d],XconNum[%d],esfilterdevinst[%d]",
                                                                        pESprocessor->name,pESprocessor->fd,
                                                                        pESprocessor->pes_type,XconNum,
                                                                        pESprocessorDev->esp_esfilter[xcon_index].esfilterdevinst);

            retval = ESPROCESSOR_IOCTL(pESprocessor->fd, ESPROCESSOR_SELECT_SOURCE,&pESprocessorDev->esp_esfilter[xcon_index].esfilterdevinst);
            if(retval != OK)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_SELECT_SOURCE failed errno=[%d, %s]",errno,strerror(errno));
            }
            else
            {
                if (FALSE == pESprocessorDev->monitor_set)
                {
                    pESprocessor->state= SHIM_ESPROCESSOR_STATE_CONFIGURED;
                    events = (ESPROCESSOR_EVENT_NOTIFICATION | ESPROCESSOR_EVENT_NOTIFICATION_OVERFLOW);
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_SUBSCRIBE_EVENTS events[%0x]",events);

                    retval = ESPROCESSOR_IOCTL(pESprocessor->fd, ESPROCESSOR_SUBSCRIBE_EVENTS, events);
                    if(retval != OK)
                    {
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_SUBSCRIBE_EVENTS failed errno=[%d, %s]",errno,strerror(errno));
                        pESprocessor->eventMask = 0;
                    }
                    else
                    {
                        pESprocessor->eventMask = events;
    
                        retval = SHIM_ESProcessor_SendActionMsgToMonitor(pESprocessorDev, SHIM_ESP_MONITOR_ACTION_ADD);
                        if(retval != OK)
                        {
                            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"ESP write fifo errno=[%d, %s]",errno,strerror(errno));
                        }
                        else 
                        {
                            pESprocessorDev->monitor_set = TRUE;
                        }
                    }
                }
            }
            retval = SHIM_ESProcessor_UnLockDevice(pESprocessorDev->sem);
        }
    }
    else
    {
        retval = NOT_OK;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "device_id [%d] not matched",device_id);
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
int32_t SHIM_ESProcessor_ProcessFrom ( XCONNECTION                 XconNum,
                                        SHIM_ESPROCESSOR_PES_TYPE   pes_type,
                                        SHIM_ESPROCESSOR_TRIGGER    trigger)
{

    int32_t retval     = OK;
    int32_t device_id  = 0;
    int32_t xcon_index = 0;
 
    SHIM_ESP_INSTANCE    *pESprocessorDev = NULL;
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id = SHIM_ESProcessor_GetDeviceIdandXconIndex (XconNum,pes_type,&xcon_index);

   if(device_id != INVALID)
   {
        pESprocessorDev = &g_SHIM_esprocessor[device_id];

        if (OK == SHIM_ESProcessor_LockDevice(pESprocessorDev->sem))
        {
             if((trigger.triggerType != SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL) &&
                 (pESprocessorDev->from_callback != NULL))
             {
                 ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Process From callback already set for pes_type");
                 retval = NOT_OK;
             }
             else if((trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL) &&
                      (pESprocessorDev->from_callback == NULL))
             {
                 ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Process From Attempt to cancel when no callback set for pes_type");
                 retval = NOT_OK;
             }
             else
             {
                 /* Everything is OK. Set the callback */
                 pESprocessorDev->from_callback = (trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL) ? NULL : trigger.callback;

                 ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_PROCESS_FROM ESP[%s,fd:%d],PesType[%d],XconNum[%d]",
                                                                            pESprocessorDev->device.name,pESprocessorDev->device.fd,pes_type,XconNum);

                 retval = SHIM_ESProcessor_SetTrigger(pESprocessorDev , &trigger, ESPROCESSOR_PROCESS_FROM,xcon_index);
                 if(retval != OK)
                 {
                     ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Error setting trigger type [%d] for pes_type [%d]",trigger.triggerType,pes_type);
                 }
                 else if(trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL)
                 {
                     ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Process FROM trigger CANCELLED for pes_type [%d]",pes_type);
                     pESprocessorDev->device.state= SHIM_ESPROCESSOR_STATE_PROCESS_NOT_SET;
                 }
                 else
                 {
                     ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Process FROM trigger SET for pes_type [%d]",pes_type);
                     pESprocessorDev->device.state= SHIM_ESPROCESSOR_STATE_PROCESS_FROM;
                 }
             }
             retval = SHIM_ESProcessor_UnLockDevice(pESprocessorDev->sem);
        }
    }
    else
    {
        retval = NOT_OK;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "device_id [%d] not matched",device_id);
    }
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
int32_t SHIM_ESProcessor_ProcessUntil ( XCONNECTION                XconNum,
                        			     SHIM_ESPROCESSOR_PES_TYPE  pes_type,
                        			     SHIM_ESPROCESSOR_TRIGGER   trigger)
{

    int32_t      retval = OK;
    int32_t      device_id = 0;
    SHIM_ESP_INSTANCE    *pESprocessorDev = NULL;
    int32_t xcon_index = 0;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id = SHIM_ESProcessor_GetDeviceIdandXconIndex (XconNum,pes_type,&xcon_index);

    if(device_id != INVALID)
    {
        pESprocessorDev = &g_SHIM_esprocessor[device_id];

        if (OK == SHIM_ESProcessor_LockDevice(pESprocessorDev->sem))
        {
            if((trigger.triggerType != SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL) &&
                (pESprocessorDev->until_callback != NULL))
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Process Until callback already set for pes_type");
                retval = NOT_OK;
            }
            else if((trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL) &&
                     (pESprocessorDev->until_callback == NULL))
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Process Until Attempt to cancel when no callback set for pes_type");
                retval = NOT_OK;
            }
            else
            {
                /* Everything is OK. Set the callback */
                pESprocessorDev->until_callback = (trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL) ? NULL : trigger.callback;

                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_PROCESS_UNTIL ESP[%s,fd:%d],PesType[%d],XconNum[%d]",
                                                                            pESprocessorDev->device.name,pESprocessorDev->device.fd,pes_type,XconNum);
                retval = SHIM_ESProcessor_SetTrigger(pESprocessorDev, &trigger, ESPROCESSOR_PROCESS_UNTIL,xcon_index);
                if(retval != OK)
                {
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Error setting trigger type [%d] for pes_type [%d]",trigger.triggerType,pes_type);
                }
                else if(trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL)
                {
                     ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Process Until trigger CANCELLED for pes_type [%d]",pes_type);
                     pESprocessorDev->device.state= SHIM_ESPROCESSOR_STATE_PROCESS_NOT_SET;
                }
                else
                {
                     ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Process Until trigger SET for pes_type [%d]",pes_type);
                     pESprocessorDev->device.state= SHIM_ESPROCESSOR_STATE_PROCESS_UNTIL;
                }
            }
            retval = SHIM_ESProcessor_UnLockDevice(pESprocessorDev->sem);
        }
    }
    else
    {
        retval = NOT_OK;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "device_id [%d] not matched",device_id);
    }
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
static int32_t SHIM_ESProcessor_SetTrigger(SHIM_ESP_INSTANCE     *p_esprocessorDev,
                    const SHIM_ESPROCESSOR_TRIGGER   *ptrigger,
                    int32_t                           action,
                    int32_t        xcon_index)
{
    EsProcessorTriggerDesc  cdi_trigger;
    int32_t      retval = OK;
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    if(p_esprocessorDev != NULL)
    {
        switch (ptrigger->triggerType)
        {
            case SHIM_ESPROCESSOR_TRIGGER_TYPE_IMMEDIATE:
            {
                cdi_trigger.triggerType = (uint32_t)ESPROCESSOR_TRIGGER_TYPE_IMMEDIATE;
            }    
            break;

            case SHIM_ESPROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY:
            {
                cdi_trigger.triggerType = ESPROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY;
            }    
            break;

            case SHIM_ESPROCESSOR_TRIGGER_TYPE_PTS:
            {
                cdi_trigger.triggerType         = ESPROCESSOR_TRIGGER_TYPE_PTS;
                cdi_trigger.triggerPTS.high     = ptrigger->triggerPTS.high;
                cdi_trigger.triggerPTS.low      = ptrigger->triggerPTS.low;
                cdi_trigger.triggerPTSTolerance = ptrigger->triggerPTSTolerance;
            }    
            break;

            case SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL:
            {
                cdi_trigger.triggerType = ESPROCESSOR_TRIGGER_TYPE_CANCEL;
            }    
            break;

            default:
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Invalid trigger type: %d specified",
                                                  ptrigger->triggerType);
                retval =NOT_OK;
            }    
            break;
        }
    }
    else
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Invalid EsProcessor Device");
        retval = NOT_OK;
    }

    if(retval == OK)
    {
        cdi_trigger.notificationID          = ptrigger->notificationID;
        cdi_trigger.sourceElementaryFilter  = p_esprocessorDev->esp_esfilter[xcon_index].esfilterdevinst;

        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "PTS high[%u],Low[%u],Toler[%u],TriggType[%u],NotifId[%u],es_fil_hand[%d]",
                                                                  cdi_trigger.triggerPTS.high,cdi_trigger.triggerPTS.low,
                                                                  cdi_trigger.triggerPTSTolerance,cdi_trigger.triggerType,
                                                                  cdi_trigger.notificationID ,cdi_trigger.sourceElementaryFilter);
        retval = ESPROCESSOR_IOCTL(p_esprocessorDev->device.fd, action, &cdi_trigger);
        if(retval != OK)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_PROCESS failed errno=[%d, %s]",errno,strerror(errno));
        }
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
static int32_t SHIM_ESProcessor_ReadNotificationEvent (int32_t event_fd)
{
    SHIM_ESPROCESSOR_CALLBACK   callback        = NULL;
    EsProcessorReadDataBlocks   read_blocks     = { 0U, NULL, 0U };
    EsProcessorDataBlock        *notification   = NULL;
    SHIM_ESPROCESSOR_DEVICE     *pESprocessor   = NULL;
    SHIM_ESP_INSTANCE           *pESprocessorDev = NULL;
    int32_t                     retval          = OK;
    uint32_t                    i               = 0U;
    uint32_t                    j               = 0U;
    int32_t                     device_id;
    int32_t                     events;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id = SHIM_ESProcessor_GetDeviceIdByDeviceFD(event_fd);
    if(device_id != INVALID)
    {
        events = 0;
        pESprocessorDev = &g_SHIM_esprocessor[device_id];
        pESprocessor    = &g_SHIM_esprocessor[device_id].device;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_GET_EVENTS ESP[%s,fd:%d],PesType[%d]",
                                                                   pESprocessor->name,pESprocessor->fd,pESprocessor->pes_type);

        retval = ESPROCESSOR_IOCTL(pESprocessor->fd, ESPROCESSOR_GET_EVENTS, &events);
        if(retval != OK)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_GET_EVENTS failed errno=[%d, %s]",errno,strerror(errno));
        }
        else if(events & pESprocessor->eventMask) 
        {
            if (OK == SHIM_ESProcessor_LockDevice(pESprocessorDev->sem))
            {
               if(SHIM_ESPROCESSOR_STATE_CONFIGURED < pESprocessor->state)
               {
                   read_blocks.dataBlocks = (EsProcessorDataBlock*)malloc( sizeof(*(read_blocks.dataBlocks)) *
                                                                    pESprocessor->max_notifications);
                   if(read_blocks.dataBlocks != NULL)
                   {
                       read_blocks.numDataBlocksToRead = pESprocessor->max_notifications;

                       retval = ESPROCESSOR_IOCTL(pESprocessor->fd, ESPROCESSOR_READ_NOTIFICATIONS,
                                                           &read_blocks);
                       if(retval != OK)
                       {
                           ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_READ_NOTIFICATIONS failed errno=[%d, %s]",errno,strerror(errno));
                       }
                       else
                       {
                           ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_READ_NOTIFICATIONS read_blocks.numDataBlocksReturned [%d]",read_blocks.numDataBlocksReturned);

                           for (i = 0U; i < read_blocks.numDataBlocksReturned; i++)
                           {
                               notification = &read_blocks.dataBlocks[i];

                               if(notification->notificationType == ESPROCESSOR_NOTIFICATION_TYPE_PROCESS_FROM)
                               {
                                   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "events recived for ESPROCESSOR_NOTIFICATION_TYPE_PROCESS_FROM");
                                   callback = pESprocessorDev->from_callback;
                                   pESprocessorDev->from_callback = NULL;
                               }
                               else if(notification->notificationType == ESPROCESSOR_NOTIFICATION_TYPE_PROCESS_UNTIL)
                               {
                                   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "events recived for ESPROCESSOR_NOTIFICATION_TYPE_PROCESS_UNTIL");
                                   callback = pESprocessorDev->until_callback;
                                   pESprocessorDev->until_callback = NULL;
                               }
                               else
                               {
                                   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "events recived for ESPROCESSOR_NOTIFICATION_TYPE_PTS");
                                   if (pESprocessor->notifications)
                                   {
                                       for (j = 0U; j < pESprocessor->max_notifications; j++)
                                       {
                                           if(notification->notificationID == pESprocessor->notifications[j].id)
                                           {
                                               callback = pESprocessor->notifications[j].callback;
                                               pESprocessor->notifications[j].callback = NULL;
                                               break;
                                           }
                                       }
                                   }
                               }
                               if(callback == NULL)
                               {
                                   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Failed to find callback for notificationID: %u",
                                                                     notification->notificationID);
                                   retval = NOT_OK;
                               }
                               else
                               {
                                   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Calling callback for notification ID: %u, Notiftype: %u, PTS: high <%u> low <%u>",
                                                  notification->notificationID, notification->notificationType,
                                                  notification->notifyingPTS.high, notification->notifyingPTS.low);
                                   /*callback to MSM*/
                                   callback(notification->notificationID, notification->notifyingPTS);
                                   pESprocessorDev->monitor_set = FALSE;
                               }
                           }
                       }
                       (void)free(read_blocks.dataBlocks);
                   }
                   else
                   {
                       ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Failed to allocate memory for notifications");
                       retval = NOT_OK;
                   }
               }
               else
               {
                  ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Device State[%d] Notifications no longer available for ES Processor",pESprocessor->state);
               }
               retval = SHIM_ESProcessor_UnLockDevice(g_SHIM_esprocessor[device_id].sem);
           }
        }
        else
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ESPROCESSOR_GET_EVENTS: unknown events[%X]!",events);
        }
    }
    else
    {
        retval = NOT_OK;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "device_id [%d] not matched",device_id);
    }
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

/*===========================================================================*/
int32_t SHIM_ESProcessor_ResetSource (XCONNECTION               XconNum,
                                                 SHIM_ESPROCESSOR_PES_TYPE pes_type,
                                                 bool        esp_dev_resetflag)
{
    int32_t      retval  = OK;
    int32_t      device_id = INVALID;
    SHIM_ESPROCESSOR_DEVICE    *pESprocessor = NULL;
    SHIM_ESP_INSTANCE   *pESprocessorDev = NULL;
    int32_t xcon_index = 0;
    int32_t      i  = 0;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id = SHIM_ESProcessor_GetDeviceIdandXconIndex (XconNum,pes_type,&xcon_index);
    if(device_id != INVALID)
    {
        pESprocessorDev = &g_SHIM_esprocessor[device_id];
        pESprocessor    = &g_SHIM_esprocessor[device_id].device;
        
        if (OK == SHIM_ESProcessor_LockDevice(pESprocessorDev->sem))
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_RESET ESP[%s,fd:%d],PesType[%d],XconNum[%d],ResetType[%d]",
                                                                       pESprocessor->name,pESprocessor->fd,
                                                                       pes_type,XconNum,esp_dev_resetflag);

            retval = ESPROCESSOR_IOCTL(pESprocessor->fd, ESPROCESSOR_RESET,NULL);
            if(retval != OK)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_RESET failed errno=[%d, %s]",errno,strerror(errno));
            }
            else
            {     
                 if (TRUE == esp_dev_resetflag)
                 {
                     pESprocessor->state    = SHIM_ESPROCESSOR_STATE_ATTACHED;
                     pESprocessorDev->xcon_index=0;
                     memset(&pESprocessorDev->esp_esfilter, 0, sizeof(pESprocessorDev->esp_esfilter));
                     retval = SHIM_ESProcessor_SendActionMsgToMonitor(pESprocessorDev, SHIM_ESP_MONITOR_ACTION_REMOVE);
                     if(retval != OK)
                     {
                         ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"ESP write fifo errno=[%d, %s]",errno,strerror(errno));
                     }
                     pESprocessorDev->monitor_set = FALSE;
                 }
                 else
                 {
                     pESprocessorDev->until_callback=NULL;
                     pESprocessorDev->from_callback=NULL;
                     if ( pESprocessor->notifications )
                     {
                         for (i = 0U; i < pESprocessor->max_notifications; i++)
                         {
                             pESprocessor->notifications[i].callback = NULL;
                         }
                     }
                 }
            }
            retval = SHIM_ESProcessor_UnLockDevice(pESprocessorDev->sem);
        }
    }
    else
    {
        retval=NOT_OK;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "Invalid Xcon[%u] handle",XconNum);
    } 
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT,  "status= %d", retval);
    return retval;
}

/*===========================================================================*/
static uint32_t SHIM_ESProcessor_GetNumOfActiveDevices(void)
{
    uint32_t    device_count = 0;
    int32_t     device_id = 0;

   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    for(device_id=0; device_id < MAX_NO_ES_PROCESSOR; device_id++)
    {
        if(TRUE == g_SHIM_esprocessor[device_id].used)
        {
            device_count++;
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ES processor DeviceID[%d]",device_id);
        }
    }
    if(device_count == 0)
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "Still No ESprocessor deviced Used");
    }
    else
    {
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ES processor used count= %u", device_count);
    }

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "device count= %u", device_count);
    return device_count;
}

/*===========================================================================*/

static int32_t SHIM_ESProcessor_SetNotification ( XCONNECTION                XconNum,
                                                   SHIM_ESPROCESSOR_PES_TYPE  pes_type,
                                                   SHIM_ESPROCESSOR_TRIGGER   trigger)
{

    int32_t      retval = OK;
    int32_t      device_id = 0;
    SHIM_ESPROCESSOR_DEVICE    *pESprocessor = NULL;
    EsProcessorNotification cdi_notification ={0};
    int32_t Loop =0 ;
    int32_t xcon_index = 0;

    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_ENTRY,"");

    device_id = SHIM_ESProcessor_GetDeviceIdandXconIndex (XconNum,pes_type,&xcon_index);

    if(device_id != INVALID)
    {
        pESprocessor    = &g_SHIM_esprocessor[device_id].device;

        if (OK == SHIM_ESProcessor_LockDevice(g_SHIM_esprocessor[device_id].sem))
        {
            cdi_notification.notificationID = trigger.notificationID;
    
            if (trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_PTS)
            {
                for (Loop = 0U; Loop < pESprocessor->max_notifications; Loop++)
                {
                    if (pESprocessor->notifications[Loop].callback == NULL)
                    {
                        pESprocessor->notifications[Loop].callback   = trigger.callback;
                        pESprocessor->notifications[Loop].id         = trigger.notificationID;
    
                        cdi_notification.notificationType       = (uint32_t)ESPROCESSOR_NOTIFICATION_TYPE_PTS;
                        cdi_notification.notificationPTS.high   = trigger.triggerPTS.high;
                        cdi_notification.notificationPTS.low    = trigger.triggerPTS.low;
                        cdi_notification.PTSTolerance           = trigger.triggerPTSTolerance;
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "PTS high[%u],Low[%u],Toler[%u],TriggType[%u],NotifId[%u] NotifLoop[%d]",
                                                                  trigger.triggerPTS.high,trigger.triggerPTS.low,
                                                                  trigger.triggerPTSTolerance,trigger.triggerType,
                                                                  trigger.notificationID,Loop);
                        break;
                    }
                }
    
                if (Loop == pESprocessor->max_notifications)
                {
                    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, 
                                  "XconNum[%u] Max notifications[%d]pes_type[%d]",
                                    XconNum,
                                    pESprocessor->max_notifications,
                                    pes_type);
                    retval = NOT_OK;
                }
            }
            else if (trigger.triggerType == SHIM_ESPROCESSOR_TRIGGER_TYPE_CANCEL)
            {
                for (Loop = 0U; Loop < pESprocessor->max_notifications; Loop++)
                {
                    if ((pESprocessor->notifications[Loop].id == cdi_notification.notificationID) &&
                        (pESprocessor->notifications[Loop].callback != NULL))
                    {
                        pESprocessor->notifications[Loop].callback = NULL;
    
                        cdi_notification.notificationType = ESPROCESSOR_NOTIFICATION_TYPE_CANCEL;
    
                        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED,"Clearing NotifId[%u] NotifLoop[%d]",cdi_notification.notificationID,Loop);
                        break;
                    }
                }
    
                if (Loop == pESprocessor->max_notifications)
                {
                   ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, 
                                  "XconNum[%u] Max notifications[%d]pes_type[%d]",
                                    XconNum,
                                    pESprocessor->max_notifications,
                                    pes_type);
                    retval = NOT_OK;
                }
            }
            else
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR,"Invalid notification type: %d specified",
                                                  cdi_notification.notificationType);
                retval = NOT_OK;
            }
            retval = SHIM_ESProcessor_UnLockDevice(g_SHIM_esprocessor[device_id].sem);
        }
        if (retval == OK)
        {
            ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_DEBUG_MED, "ioctl ESPROCESSOR_SET_NOTIFICATION ESP[%s,fd:%d],PesType[%d],XconNum[%d]",
                                                               pESprocessor->name,pESprocessor->fd,
                                                               pes_type,XconNum);

            retval = ESPROCESSOR_IOCTL(pESprocessor->fd, ESPROCESSOR_SET_NOTIFICATION, &cdi_notification);
            if(retval != OK)
            {
                ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "ioctl ESPROCESSOR_SET_NOTIFICATION failed errno=[%d, %s]",errno,strerror(errno));
            }
        }
    }
    else
    {
        retval = NOT_OK;
        ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_ERROR, "device_id [%d] not matched",device_id);
    }
    ESPROCESSOR_DBG(COMPONENT_ESPROCESSOR,SHIM_LOG_INTERFACE_EXIT, "status= %d", retval);
    return retval;
}

