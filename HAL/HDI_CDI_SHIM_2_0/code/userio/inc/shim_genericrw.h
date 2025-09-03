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
 *  File Name           :  shim_genericrw.h
 *  Author               :
 *
 *  Description         :  Implementation of GenericRW (RF) Device support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:  16-02-2017   $
 *******************************************************************************/
#ifndef _SHIM_GENERIC_RW_H_
#define _SHIM_GENERIC_RW_H_

#include "hdishim_genericrw.h"

/****************************************************************************/
/* Exported Definitions */
/****************************************************************************/

    /****************************************************************************/
    /* Definitions as per spec */
    /****************************************************************************/

#define CDI_INVALID_HANDLE -1
#define CDI_RETURN_FAILED -1
#define CDI_OK 0

/* Capability structure similar to the CDI RF4CEGenericRWCapsV0 */
typedef struct _shim_RF4CE_genericrw_Caps_V0_Tag
{
    uint32_t  features; /* Feature supported by the device*/
} SHIM_RF_GENERICRW_CAP_V0;

typedef struct _shim_rf_capability
{
    uint32_t  capabilityVersion; /* Capability version driver supports*/

    union
    {
        SHIM_RF_GENERICRW_CAP_V0 capV0; /*Struct for version v0 support*/
    } caps;
} SHIM_RF_GENERICRW_CAPABILITY;

    /****************************************************************************/
    /* Definitions as per our need */
    /****************************************************************************/

/* Datatype used to know the capability of the GenericRW device*/
typedef struct _shim_rf_genericrw
{
    int32_t   fd; /*Device file descriptor*/
    SHIM_RF_GENERICRW_CAPABILITY capability; /*Device capability*/
    int32_t readGRWFifoFD;
    int32_t writeGRWFifoFD;
}SHIM_RF_GENERICRW;

/****************************************************************************/
/* Exported Variables */
/****************************************************************************/

/****************************************************************************/
/* Exported Functions*/
/****************************************************************************/

/*****************************************************************************
* Function Name :   SHIM_RF_GenericRW_OpenDevice
* Description   :   This method is used for open and configure the GenericRW device
* Parameters    :   None
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not available or capability is not proper
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRW_OpenDevice(void);

/*****************************************************************************
* Function Name :   SHIM_RF_GenericRW_CloseDevice
* Description   :   This method is used for close the GenericRW device
* Parameters    :   None
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or driver doesn't closed properly
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRW_CloseDevice(void);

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
HDI_STATUS SHIM_RF_GenericRW_CreateTask(uint32_t task_priority, uint32_t stack_size, uint32_t *stack_base_ptr);

/*****************************************************************************
* Function Name :   SHIM_RF_GenericRW_WriteFifo
* Description   :   This method is used for write the data to the writefifo device 
* Parameters    :   write_data - char
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or invalid paramter
*****************************************************************************/
HDI_STATUS SHIM_RF_GenericRW_WriteFifo(char fifo_buf[]);

/****************************************************************************/
/* Imported Definitions */
/****************************************************************************/

/****************************************************************************/
/* Imported Variables */
/****************************************************************************/

/****************************************************************************/
/* Imported Functions Has to be moved to core*/
/****************************************************************************/
/*****************************************************************************
* Function Name :   CoreRF4CEGenericRWData
* Description   :   This method is used to read the data from the GenericRW device with the payload size of 64 bytes.
* Parameters    :   read_data - HDISHIM_RF4CE_GENERICRW_DATA
* Changes       :   None
* Returns       :   OK - If all ok.
*                   NOT_OK - Either the device is not opened or extended transfer feature is supoorted
* Note          :   This method has to be called if SHIM_RF_GenericRW_IsExtendedTransferSupported() returns FALSE
*****************************************************************************/
//STATUS CoreRF4CEGenericRWData(RF4CE_GENERICRW_DATA * read_data);

#endif /* !_SHIM_GENERIC_RW_H_ */

