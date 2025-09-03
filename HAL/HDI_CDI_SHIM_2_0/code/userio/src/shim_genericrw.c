/*****************************************************************************
 *  Copyright (c) 2017  : Cisco Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DBS
 *  Task/Module Name    :  GenericRW device related functionality
 *  File Name           :  shim_genericrw.c
 *  Author              :  Uvaraja Pandian
 *  Originated          :
 *
 *  Description         :  Implementation of GenericRW (RF) Device support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:  16-02-2017   $
 *******************************************************************************/
/* STD library support */
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stropts.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <poll.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>


/* CDI Headers */
#include <common.h>
#include <userinput.h>
#include <rf4cecommon.h>
#include <rf4cecontrol.h>
#include <rf4cegenericrw.h>


/* HDI Headers */
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"

/* SHIM Headers */
#include "shim_proc_hndlr.h"
#include "shim_usrio_priv.h"
#include "hdishim_common.h"
#include "shim_debug.h"
#include "hdishim_rf4ce.h"
#include "shim_genericrw.h"
#include "hdishim_genericrw.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(GENERICRW_SHIM)
XDEBUG_DEFINE_FILE("shim_genericrw.c", GENERICRW_SHIM)
static const char *shim_ver = "HDMI_SHIM 2.0";
SHIM_XDebugLog(userio,GENERICRW_SHIM)
#endif

/****************************************************************************/
/* Definitions */
/****************************************************************************/

/*Generic RW device Path*/
#define RF4CE_GENERIC_RW_DEVICE_PATH "/dev/nds/rf4ce/genericrw"

/* GenericRW task Poll */
#define MAX_GENERICRW_TASK_POLL 2

/****************************************************************************/
/* PUBLIC VARIABLES */
/****************************************************************************/
/* Genric RW device related members*/
SHIM_RF_GENERICRW grw_device;


/****************************************************************************/
/* PRIVATE VARIABLES */
/****************************************************************************/


/****************************************************************************/
/* PRIVATE FUNCTION PROTOTYPES */
/****************************************************************************/
static HDI_STATUS openGenericRWDevice(SHIM_RF_GENERICRW *genrw_device);
static HDI_STATUS configureGenericRWDevice(SHIM_RF_GENERICRW *genrw_device);
static HDI_STATUS closeGenericRWDevice(SHIM_RF_GENERICRW *genrw_device);
static HDI_STATUS isExtendedTransferFeatureSupported(SHIM_RF_GENERICRW *genrw_device, BOOLEAN *featureSupported);
static int32_t openFifo(char *filename,int32_t *read_fd, int32_t *write_fd);
static HDI_STATUS createFiFoForGenericRW(SHIM_RF_GENERICRW *genrw_device);
static HDI_STATUS readFifo (SHIM_RF_GENERICRW *genrw_device, HDISHIM_RF4CE_GENERICRW_DATA *data, int32_t *bytes_read);
static HDI_STATUS writeFifo (SHIM_RF_GENERICRW *genrw_device, HDISHIM_RF4CE_GENERICRW_DATA *data, int32_t *bytes_write);
static void GenericRWTask(void *pdata);
static void readGenericRWDevice(void);
static SHIM_POLL_MODE writeGenericRWDevice(void);
HDI_STATUS SHIM_RF_GenericRWReadData(HDISHIM_RF4CE_GENERICRW_DATA * read_data);


/****************************************************************************/
/* PUBLIC FUNCTIONS */
/****************************************************************************/
/*****************************************************************************
* Function Name :   SHIM_RF_GenericRW_OpenDevice
* Description   :   This method is used for open and configure the GenericRW device
* Parameters    :   None
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not available or capability is not proper
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRW_OpenDevice()
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    retval = openGenericRWDevice(&grw_device);

    if(retval != OK)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Open failed, retval=0x%X", retval);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"Open Success");
        retval = configureGenericRWDevice(&grw_device);
        if(retval != OK)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Configure failed, retval=0x%X", retval);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"Configure Success");
            retval = createFiFoForGenericRW(&grw_device);
            if(retval != OK)
            {
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"FiFo creation failed, retval=0x%X", retval);
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"FiFo creation Success");
                retval = OK; /*To avoid warnings*/
            }
        }
    }
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"return value - %d",retval);

    return retval;
}

/*****************************************************************************
* Function Name :   SHIM_RF_GenericRW_CloseDevice
* Description   :   This method is used for close the GenericRW device
* Parameters    :   None
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or driver doesn't closed properly
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRW_CloseDevice()
{
    HDI_STATUS retval = NOT_OK;
#ifdef    SHIM_CONFIG_POWER_HELPER_SUPPORT
    UBYTE err;
#endif /*SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT*/
    
	USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");
	
    SHIM_RF_GenericRW_WriteFifo(SHIM_POLL_SUSPEND);

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
    OSSemPend(power_sem,OS_NO_TIMEOUT,&err);
    if(err != OS_NO_ERR)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
        return NOT_OK;
    }
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/

    retval = closeGenericRWDevice(&grw_device);

    if(retval != OK)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Close failed, retval=0x%X", retval);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"Close Success");
        retval = OK;
    }
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"");

    return retval;
}

/*****************************************************************************
* Function Name :   SHIM_RF_GenericRW_CreateTask
* Description   :   This method will create a task for read/write from the genericrw device
* Parameters    :   <IN> task_priority - SHIM_RF4CE_GENERIC_RW_PRIORITY
*                   <IN> stack_size - RF4CE_GENERIC_RW_STACK_SIZE
*                   <IN> stack_base_ptr - Stack base pointer
* Changes       :
* Returns       :   OK - If all ok.
*                   NOT_OK - If the task is not created
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRW_CreateTask(uint32_t task_priority, uint32_t stack_size, uint32_t *stack_base_ptr)
{
    HDI_STATUS retval = NOT_OK;
    UBYTE os_err;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    os_err = OSAddTask(GenericRWTask, task_priority, (ULONG *)stack_base_ptr, stack_size);

    /* Create task to monitor key press events */
    if( os_err != OS_NO_ERR)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_ERROR,"Can't create GenericRWTask() task os_err = %d", os_err);
        retval = NOT_OK;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"GenericRWTask() Create Success");
        retval = OK;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"");

    return retval;
}

/*****************************************************************************
* Function Name :   HDISHIM_RF_GenericRWWriteData
* Description   :   This method is used for write the data to the GenericRW device with the payload size.
* Parameters    :   write_data - HDISHIM_RF4CE_GENERICRW_DATA
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or invalid paramter
*****************************************************************************/
HDI_STATUS HDISHIM_RF_GenericRWWriteData(HDISHIM_RF4CE_GENERICRW_DATA * write_data)
{
    HDI_STATUS retval = NOT_OK;
    int32_t bytes_write = 0;
    BOOLEAN featureSupported = FALSE;
    BOOLEAN isValid = FALSE;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    if(write_data != NULL)
    {
        retval = isExtendedTransferFeatureSupported(&grw_device, &featureSupported);
        if(retval != OK)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"isExtendedTransferFeatureSupported, retval=0x%X", retval);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"isExtendedTransferFeatureSupported Success featureSupported:%d", featureSupported);
            if((featureSupported == TRUE) && (write_data->feature == HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER))
            {
                isValid = TRUE;
            }
            else if((featureSupported == FALSE) && (write_data->feature == HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER))
            {
                isValid = TRUE;
            }
            else
            {
                isValid = FALSE;
            }
        }

        if(isValid == TRUE)
        {
            retval = writeFifo(&grw_device, write_data, &bytes_write);
            if(retval != OK)
            {
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"writeFifo, retval=0x%X", retval);
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"writeFifo Success bytes_write:%d", bytes_write);
                retval = OK;
            }
        }
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"");

    return retval;
}

/*****************************************************************************
* Function Name :   HDISHIM_RF_GenericRW_GetCapability
* Description   :   This method is used for write the data to the GenericRW device with the payload size.
* Parameters    :   feature_support - HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or invalid paramter
*****************************************************************************/

HDI_STATUS HDISHIM_RF_GenericRW_GetCapability(HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE *transfer_support)
{
    HDI_STATUS retval = NOT_OK;
    BOOLEAN isSupported = FALSE;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    if(transfer_support != NULL)
    {
        *transfer_support = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;

        retval = isExtendedTransferFeatureSupported(&grw_device, &isSupported);
        if(retval != OK)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"ExtendedTransfer, retval=0x%X", retval);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"ExtendedTransfer Success");
            if(isSupported == TRUE)
            {
                *transfer_support = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
            }
            else
            {
                *transfer_support = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;
            }
        }

        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"ExtendedTransfer TransferSupport[0x%X] isSupported[%d] retval[0x%X]", *transfer_support, isSupported, retval);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"GetCapability, Param Error retval=0x%X", retval);
    }


    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"");
    return retval;
}

/*****************************************************************************
* Function Name :   SHIM_RF_GenericRWReadData
* Description   :   This method is used for write the data to the GenericRW device with the payload size.
* Parameters    :   write_data - HDISHIM_RF4CE_GENERICRW_DATA
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or invalid paramter
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRWReadData(HDISHIM_RF4CE_GENERICRW_DATA * read_data)
{
    HDI_STATUS retval = NOT_OK;
    USHORT core_status = NOT_OK,
            os_status = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    core_status = CoreRF4CEGenericRWData(read_data);
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," CoreRF4CEGenericRWData core_status=0x%X", core_status);

    if(core_status == OK)
    {
        os_status = OSQPostToCore(HDISHIM_EV_RF4CE_GENERICRW_DEVICE_DATA, NULL, 0);
        if (os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR," OSQPostToCore Failed os_status=0x%X", os_status);
            retval = NOT_OK;
        }
        else
        {
            retval = OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," CoreRF4CEGenericRWData core_status=0x%X os_status=0x%X", core_status, os_status);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"");

    return retval;
}

/*****************************************************************************
* Function Name :   SHIM_RF_GenericRW_WriteFifo
* Description   :   This method is used for write the data to the writefifo device 
* Parameters    :   write_data - char
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or invalid paramter
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRW_WriteFifo(char fifo_buf[])
{
    HDI_STATUS retval = NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA data = { 0 };
    int32_t bytes_write = 0;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_ENTRY,"");

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"SHIM_RF_GenericRW_WriteFifo fifo_buf[%s] Len:%d", fifo_buf, strlen(fifo_buf));

    HDISHIM_RF_GenericRW_GetCapability(&data.feature);

    memcpy(data.data.rf4ce_generic_access, fifo_buf, strlen(fifo_buf));

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"SHIM_RF_GenericRW_WriteFifo rf4ce_generic_access[%s] Feature:%d", data.data.rf4ce_generic_access, data.feature);

    retval = writeFifo(&grw_device, &data, &bytes_write);

    if(retval != OK)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"SHIM_RF_GenericRW_WriteFifo, retval=0x%X", retval);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"SHIM_RF_GenericRW_WriteFifo Success bytes_write:%d", bytes_write);
        retval = OK;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERFACE_EXIT,"");

    return retval;
}

/****************************************************************************/
/* PRIVATE FUNCTIONS*/
/****************************************************************************/

static HDI_STATUS openGenericRWDevice(SHIM_RF_GENERICRW *genrw_device)
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    genrw_device->fd = USERIO_RF_KEY_OPEN(RF4CE_GENERIC_RW_DEVICE_PATH, O_RDWR);
    if (genrw_device->fd == CDI_INVALID_HANDLE)
    {
        retval = NOT_OK;
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Opening GenericRW Device failed, errno = %d ", errno);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Opening GenericRW Device Success ");
        retval = OK;
        genrw_device->readGRWFifoFD = CDI_INVALID_HANDLE;
        genrw_device->writeGRWFifoFD = CDI_INVALID_HANDLE;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);

    return retval;
}

static HDI_STATUS configureGenericRWDevice(SHIM_RF_GENERICRW *genrw_device)
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = -1;
    RF4CEGenericRWCapsEx capEx = {0};

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    rval = USERIO_RF_KEYS_IOCTL(genrw_device->fd, RF4CE_GENERIC_RW_GET_CAPS_EX_VERSIONS, &genrw_device->capability.capabilityVersion);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"GET_CAPS_EX_VERSIONS fd:0x%X versions=%d rval=0x%X", genrw_device->fd, genrw_device->capability.capabilityVersion, rval);

    if(rval == CDI_OK)
    {
        switch(genrw_device->capability.capabilityVersion)
        {
            case RF4CE_GENERIC_RW_CAP_V0:
            {

                capEx.version = genrw_device->capability.capabilityVersion;
                capEx.capability = &genrw_device->capability.caps.capV0;
                capEx.capabilitySize = sizeof(RF4CEGenericRWCapsV0);

                rval = USERIO_RF_KEYS_IOCTL (genrw_device->fd, RF4CE_GENERIC_RW_GET_CAPS_EX, &capEx);
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"GET_CAPS_EX rval=0x%X Feature=0x%X", rval, genrw_device->capability.caps.capV0.features);

                if(rval == CDI_OK)
                {
                    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"GET_CAPS_EX rval=0x%X Feature=0x%X", rval, genrw_device->capability.caps.capV0.features);
                    retval = OK;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"GET_CAPS_EX rval=0x%X errno=0x%X", rval, errno);

                    retval = NOT_OK;
                }
            }
            break;

            default:
            {
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"RF4CE_GENERIC_RW_CAP NOT Supported rval=0x%X", rval);
                retval = NOT_OK;
            }
            break;
        }
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"GET_CAPS_EX_VERSION, errno = %d ", errno);
        retval = NOT_OK;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);

    return retval;
}
static int USERIO_Close(int fd)
{
    return USERIO_RF_KEY_CLOSE(fd);
}

static int USERIO_write (int fd, void* buffer, int size)
{
    return write(fd, buffer, size); 
}
static HDI_STATUS closeGenericRWDevice(SHIM_RF_GENERICRW *genrw_device)
{
    HDI_STATUS retval = NOT_OK;
    int32_t rval = -1;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"GENERICRW_CLOSE fd=0x%X", genrw_device->fd);

    if ( genrw_device->fd != CDI_INVALID_HANDLE)
    {
        rval = USERIO_Close(genrw_device->fd);
        
        if(rval == CDI_OK)
        {
            genrw_device->fd = CDI_INVALID_HANDLE;
            retval = OK;

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"GENERICRW_CLOSE Success");
        }
    }

    if(retval != OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"RF GenericRW Device close Failed. errno = %d ", errno);

        retval = NOT_OK;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);

    return retval;
}

static HDI_STATUS createFiFoForGenericRW(SHIM_RF_GENERICRW *genrw_device)
{
    HDI_STATUS retVal = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"  ");

    if( ( CDI_INVALID_HANDLE == genrw_device->readGRWFifoFD ) && (CDI_INVALID_HANDLE == genrw_device->writeGRWFifoFD ) )
    {
        if((openFifo("/fifo/genericrwfifo", &genrw_device->readGRWFifoFD, &genrw_device->writeGRWFifoFD)) == CDI_INVALID_HANDLE)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_ERROR,"Could not create the Fifo used in selecting the GenericRW ");
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"fifo opened, readGRWFifoFD = %d, WriteGRWFifoFD = %d ", genrw_device->readGRWFifoFD, genrw_device->writeGRWFifoFD);
            retVal = OK;
        }
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"fifo opened, readGRWFifoFD = %d, WriteGRWFifoFD = %d ", genrw_device->readGRWFifoFD, genrw_device->writeGRWFifoFD);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"  ");

    return retVal;
}

static HDI_STATUS isExtendedTransferFeatureSupported(SHIM_RF_GENERICRW *genrw_device, BOOLEAN *featureSupported)
{
    HDI_STATUS retval = NOT_OK;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    *featureSupported = FALSE;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," fd=0x%X Ver=%d", genrw_device->fd, genrw_device->capability.capabilityVersion);

    if(genrw_device->capability.capabilityVersion == RF4CE_GENERIC_RW_CAP_V0)
    {
#ifndef CDI_VER_SUPPORTED_RF4CE_GENERICRW_DATA_TRANSFER_ONLY_BASIC
        if((genrw_device->capability.caps.capV0.features & RF4CE_GENERIC_RW_FEATURE_EXTENDED_DATA_TRANSFER) == RF4CE_GENERIC_RW_FEATURE_EXTENDED_DATA_TRANSFER)
        {
            *featureSupported = TRUE;
        }
#endif /* !CDI_VER_SUPPORTED_RF4CE_GENERICRW_DATA_TRANSFER_ONLY_BASIC */

        retval = OK;
    }
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Supported=%d retval=0x%X", *featureSupported, retval);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"return value - %d",retval);

    return retval;
}

static void GenericRWTask(void *pdata)
{
    int32_t rval;
    int32_t numFdsToPoll=0;
    int32_t poll_timer= POLL_UNTIL_KEY_PRESSED;
    struct pollfd pollfds[MAX_GENERICRW_TASK_POLL];
    UBYTE os_err;
    SHIM_POLL_MODE UserioPollState = POLL_NORMAL;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH," Thread Started");

    while (TRUE)
    {
        if(grw_device.fd != CDI_INVALID_HANDLE)
        {
            numFdsToPoll = 0;
            memset(&pollfds[0],0,(MAX_GENERICRW_TASK_POLL * sizeof(struct pollfd)));

            if( POLL_SUSPEND == UserioPollState )
            {
                pollfds[0].fd = grw_device.readGRWFifoFD;
                pollfds[0].events = POLLIN |POLLNVAL;
                pollfds[0].revents = 0;
                poll_timer = POLL_UNTIL_KEY_PRESSED; /* Infinite Timeout */
                numFdsToPoll = 1;
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
                OSSemPost(power_sem); /*TODO: Need to check this */
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"<Suspend> GenericRWTask");
            }
            else
            {
                pollfds[numFdsToPoll].fd = grw_device.readGRWFifoFD;
                pollfds[numFdsToPoll].events = POLLIN |POLLNVAL;
                pollfds[numFdsToPoll].revents = 0;
                numFdsToPoll++;

                pollfds[numFdsToPoll].fd = grw_device.fd;
                pollfds[numFdsToPoll].events = POLLIN;
                pollfds[numFdsToPoll].revents = 0;
                numFdsToPoll++;
            }

            rval = poll(pollfds, numFdsToPoll, poll_timer);

            if(rval == CDI_RETURN_FAILED)
            {
                /* Poll returned error */
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"GENERIC_RW POLL() returned failure, errno = %d ",errno);
                continue;
            }

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"[0] Revent=0x%X FD=0x%X", pollfds[0].revents, grw_device.fd);

            if(pollfds[1].revents & POLLIN)
            {
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Recvd GenericRW Event for READ operation");
                readGenericRWDevice();
            }

            if(pollfds[0].revents & POLLIN)
            {
                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Recvd GenericRW Event for WRITE operation");
                UserioPollState = writeGenericRWDevice();
            }
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Device not initialized");
            OSTimeDly(100);
        }
    }
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");
}

static void readGenericRWDevice(void)
{
    int32_t bytesRead = CDI_INVALID_ID;
    HDI_STATUS retVal = NOT_OK;
    BOOLEAN featureSupported = FALSE;
    HDISHIM_RF4CE_GENERICRW_DATA read_data;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY," ");
    
    retVal = isExtendedTransferFeatureSupported(&grw_device, &featureSupported);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"retVal=%d featureSupported=%d", retVal, featureSupported);

    if((retVal == OK) && (featureSupported == TRUE))
    {
#ifndef CDI_VER_SUPPORTED_RF4CE_GENERICRW_DATA_TRANSFER_ONLY_BASIC
        bytesRead = read(grw_device.fd, &read_data.data.rf4ce_data_ex, sizeof(RF4CEGenericRWDataEx));
#endif /* !CDI_VER_SUPPORTED_RF4CE_GENERICRW_DATA_TRANSFER_ONLY_BASIC */

        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"DataEx bytesRead=%d", bytesRead);

        if (bytesRead < 0)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Return no data read");
            return;
        }

        read_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    }
    else
    {
        bytesRead = read(grw_device.fd, &read_data.data.rf4ce_data, sizeof(RF4CEGenericRWData));

        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Data bytesRead=%d", bytesRead);

        if (bytesRead < 0)
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Return no data read");
            return;
        }
        OSTimeDly(100);

        read_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;
    }

    retVal = SHIM_RF_GenericRWReadData(&read_data);

    if(retVal != OK)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"ReadData Failed, retval=0x%X", retVal);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_LOW,"ReadData Success");
        retVal = OK;
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");

    return;
}

static SHIM_POLL_MODE writeGenericRWDevice(void)
{
    int32_t bytesWrite = CDI_INVALID_ID;
    HDI_STATUS retVal = NOT_OK;
    BOOLEAN featureSupported = FALSE;
    int32_t bytes_read = 0;
    HDISHIM_RF4CE_GENERICRW_DATA generic_write;
    SHIM_POLL_MODE pollState = POLL_NORMAL;
#ifdef ENABLE_DRIVER_SYNC
    UBYTE os_err;
#endif /* ENABLE_DRIVER_SYNC */

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    retVal = readFifo(&grw_device, &generic_write, &bytes_read);
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"readFifo retVal=0x%X bytes_read=%d", retVal, bytes_read);

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    if(0 == strcmp(generic_write.data.rf4ce_generic_access, SHIM_POLL_SUSPEND))
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"GENERICRW POLL SUSPEND");
        pollState = POLL_SUSPEND;
    }
    else if(0 == strcmp(generic_write.data.rf4ce_generic_access, SHIM_POLL_RE_START))
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"GENERICRW POLL RE-START");
        pollState = POLL_NORMAL;
#ifdef ENABLE_DRIVER_SYNC
        OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
        OSSemPost(driver_sync_sem);
#endif /* #ifdef ENABLE_DRIVER_SYNC */
    }
    else
#endif /*defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT)*/
    {
        pollState = POLL_NORMAL;

        retVal = isExtendedTransferFeatureSupported(&grw_device, &featureSupported);

        USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"retVal=%d featureSupported=%d", retVal, featureSupported);


        if((retVal == OK) && (featureSupported == TRUE))
        {

            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"DataEx retVal=0x%X bytes_read=%d", retVal, bytes_read);

            if(retVal == OK)
            {
#ifndef CDI_VER_SUPPORTED_RF4CE_GENERICRW_DATA_TRANSFER_ONLY_BASIC
                bytesWrite = write(grw_device.fd, &generic_write.data.rf4ce_data_ex, sizeof(RF4CEGenericRWDataEx));
#endif /* !CDI_VER_SUPPORTED_RF4CE_GENERICRW_DATA_TRANSFER_ONLY_BASIC */

                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"DataEx bytesWrite=%d", bytesWrite);

                if (bytesWrite < 0)
                {
                    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Return no data write Error message :: %s (errno = %d)", strerror(errno),errno);
                    return pollState;
                }
            }
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Data retVal=0x%X bytes_read=%d", retVal, bytes_read);

            if(retVal == OK)
            {
                bytesWrite = write(grw_device.fd, &generic_write.data.rf4ce_data, sizeof(RF4CEGenericRWData));

                USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"Data bytesRead=%d", bytesWrite);

                if (bytesWrite < 0)
                {
                    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_ERROR,"Return no data write");
                    return pollState;
                }
            }
        }
    }
    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT," ");

    return pollState;
}

static int32_t openFifo(char *filename,int32_t *read_fd, int32_t *write_fd)
{
    int32_t  rv = CDI_INVALID_HANDLE;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"  ");

    rv = mkfifo(filename, S_IRWXU);
    if (rv != 0)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,LOG_ERROR,"Unable to create fifo %s",filename);
        return rv;
    }

    *read_fd = open(filename, O_NONBLOCK|O_RDONLY);
    *write_fd = open(filename, O_WRONLY);
    if ((*read_fd <0 ) || (*write_fd < 0))
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,LOG_ERROR,"Opening %s failed for reading or Writing, ReadFd: %d Write fd : %d ", filename,*read_fd,*write_fd);
        rv = CDI_INVALID_HANDLE;
    }

    unlink(filename);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"  ");
    return (rv);
}

static HDI_STATUS writeFifo (SHIM_RF_GENERICRW *genrw_device, HDISHIM_RF4CE_GENERICRW_DATA *data, int32_t *bytes_write)
{
    HDI_STATUS retVal=NOT_OK;
    int32_t iRetVal = CDI_INVALID_HANDLE;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    if(data->feature == HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER)
    {
        iRetVal = USERIO_write (genrw_device->writeGRWFifoFD, &data->data.rf4ce_data_ex, sizeof(SHIM_RF4CE_GENERICRW_DATA_EX));
    }
    else
    {
        iRetVal = USERIO_write (genrw_device->writeGRWFifoFD, &data->data.rf4ce_data, sizeof(SHIM_RF4CE_GENERICRW_DATA));
    }

    if (iRetVal > 0)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"%d bytes written", iRetVal);
        retVal=OK;
        *bytes_write = iRetVal;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_ERROR," No data was written, Error message :: %s (errno = %d) ",iRetVal, strerror(errno),errno);
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"");

    return retVal;
}

static HDI_STATUS readFifo (SHIM_RF_GENERICRW *genrw_device, HDISHIM_RF4CE_GENERICRW_DATA *gen_write, int32_t *bytes_read)
{
    HDI_STATUS retVal = NOT_OK;
    int32_t noOfBytesRead = CDI_INVALID_HANDLE;
    BOOLEAN featureSupported = FALSE;

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_ENTRY,"");

    retVal = isExtendedTransferFeatureSupported(&grw_device, &featureSupported);

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW, SHIM_LOG_DEBUG_HIGH,"retVal=%d featureSupported=%d", retVal, featureSupported);

    if((retVal == OK) && (featureSupported == TRUE))
    {
        gen_write->feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
        noOfBytesRead = read (genrw_device->readGRWFifoFD, &gen_write->data.rf4ce_data_ex, sizeof(SHIM_RF4CE_GENERICRW_DATA_EX));
    }
    else
    {
        gen_write->feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;
        noOfBytesRead = read (genrw_device->readGRWFifoFD, &gen_write->data.rf4ce_data, sizeof(SHIM_RF4CE_GENERICRW_DATA));
    }

    if (noOfBytesRead > 0)
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_DEBUG_HIGH,"%d bytes read", noOfBytesRead);
        *bytes_read = noOfBytesRead;
        retVal=OK;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_ERROR," Read failed and retval :%d Error message :: %s (errno = %d) ",noOfBytesRead,strerror(errno),errno);
    }

    USERIO_DBG(FEATURE_USERIO_GENERIC_RW,SHIM_LOG_INTERNAL_EXIT,"");

    return retVal;
}



