/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EVO
*  Task/Module Name    :  CDI Device Broker
*  File Name           :  cdidb.h
*  Author              :  Karthik S
*  Originated          :  19/11/2010
*
*  Description         :  Declaration of the data types and functions exported 
*                         by CDI Device Broker
******************************************************************************/


#ifndef __CDIDB_H__
#define __CDIDB_H__

typedef unsigned int uint32_t;
typedef int          int32_t;
typedef unsigned char uint8_t;
typedef uint8_t      BOOL;
typedef uint32_t     CDIDB_ACQUIRE_FLAGS;
typedef uint32_t     CDIDB_STATUS;

/* Acquire flags */
#define CDIDB_ACQUIRE_FLAG_NO_FLAG  (0x00000000)   

/* Error Codes */
#define CDIDB_STATUS_ERR_BASE           (0xCD1DB000)
#define CDIDB_SUCCESS                   (CDIDB_STATUS_ERR_BASE + 0)
#define CDIDB_FAILURE                   (CDIDB_STATUS_ERR_BASE + 1)
#define CDIDB_ENODEV                    (CDIDB_STATUS_ERR_BASE + 2)
#define CDIDB_ENOMEM                    (CDIDB_STATUS_ERR_BASE + 3)
#define CDIDB_ETIMEOUT                  (CDIDB_STATUS_ERR_BASE + 4)
#define CDIDB_INVALID_HANDLE            (CDIDB_STATUS_ERR_BASE + 5)
#define CDIDB_DEVICE_NOT_ACQUIRED       (CDIDB_STATUS_ERR_BASE + 6)
#define CDIDB_INVALID_PARAMETER         (CDIDB_STATUS_ERR_BASE + 7)

typedef void * CDIDeviceState;

struct cdidb_default
{
    char*           device_name;  /* CDI Device name */
    CDIDeviceState* dev_state;    /* default state of the CDI device */
    uint32_t        dev_state_size; /* Size of the device state */
};

typedef struct {
    uint32_t lnbVoltage; /*  Use the CDI definitions for LNB Voltages */
    uint32_t lnbTone;    /* Use the CDI definitions for LNB Tones */
} CDIDB_LNBState;

CDIDB_STATUS CDIDB_Initialize (void);

CDIDB_STATUS CDIDB_OpenDevice(  char *  pcCDIDeviceName,
                                void **  pCDISession);
                                
CDIDB_STATUS CDIDB_AcquireDevice( void *          pCDISession,
                                CDIDB_ACQUIRE_FLAGS flags,
                                int *         p_fd,
                                CDIDeviceState  cdiDeviceState,
                                uint32_t*     pu32sizeOfDeviceState,
                                uint32_t      u32Timeout);
CDIDB_STATUS CDIDB_ReleaseDevice(void    *      pCDISession,
                                CDIDeviceState  cdiDeviceState,
                                uint32_t        u32sizeOfDeviceState );
                                
CDIDB_STATUS    CDIDB_CloseDevice (void *   pCDISession);

CDIDB_STATUS    CDIDB_Terminate (void);

#endif

