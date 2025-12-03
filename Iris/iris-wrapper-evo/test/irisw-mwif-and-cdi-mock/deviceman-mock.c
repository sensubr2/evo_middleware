/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/test
*  File Name           : deviceman-mock
*  Author              :
*  Originated          :
*  Description         : EVO MW deviceman related mock implementation
*
******************************************************************************/

/* ======================================================================== */
/*                            INCLUDES                                      */
/* ======================================================================== */

#include "deviceman.h"
#include "stdlib.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define PACK_NOTIFY_DATA_BYTE(b1, b2, b3, b4)	( ((b1) & 0xff) | (((b2) & 0xff) << 8) | (((b3) & 0xff) << 16) | (((b4) & 0xff) << 24) )
#define PACK_NOTIFY_DATA_SHORT(s1, s2)				( ((s1) & 0xffff) | (((s2) & 0xffff) << 16) )

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static DEVICEMAN_NOTIFY_CALLBACK f_callback;
/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */
XSTATUS NotifyListenerWithState(DEVICEMAN_NOTIFY notify_power_state,DEVICEMAN_POWER_STATE Newpower_state,
DEVICEMAN_POWER_STATE Oldpower_state);

XSTATUS DEVICEMAN_RegisterClient(XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
                                 XULONG notifyDevices,
                                 DEVICEMAN_NOTIFY_CALLBACK notifyFunc        /* \XRPC CALLBACK(10) */ ,
                                 void * clientData                           /* \XRPC IN */ ,
                                 DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ )
{
    f_callback = notifyFunc;
    return X_OK;
}

XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
{
    f_callback = NULL;
    return X_OK;
}

XSTATUS DEVICEMAN_CommandStatusCallback(DEVICEMAN_CLIENT_HANDLE hClient,
                                        XUSHORT commandTag,
                                        DEVICEMAN_COMMAND_STATUS commandStatus)
{
    return X_OK;
}

XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
                                    XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices /* \XRPC OUT */,
                                    XUSHORT* pReturnedDevicesNum /* \XRPC OUT */)
{
    return X_OK;
}

XSTATUS DEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
                                     DEVICEMAN_DEVICE device,
                                     XBOOL isPowerNeeded)
{
    return X_OK;
}

XSTATUS DEVICEMAN_GetPowerState(DEVICEMAN_DEVICE device,
                                DEVICEMAN_POWER_STATE * pPowerState             /* \XRPC OUT */ )
{
    return X_OK;
}

XSTATUS DEVICEMAN_WaitPowerState( DEVICEMAN_DEVICE device,
                                  DEVICEMAN_POWER_STATE powerState)
{
    return X_OK;
}

XSTATUS NotifyListenerWithState(DEVICEMAN_NOTIFY notify_power_state,DEVICEMAN_POWER_STATE Newpower_state,
DEVICEMAN_POWER_STATE Oldpower_state)
{
    XLONG eventData1,eventData2;
    eventData1 = PACK_NOTIFY_DATA_BYTE(notify_power_state, 1, 0, 0); /* for event notify */
    eventData2 = PACK_NOTIFY_DATA_SHORT(Oldpower_state,Newpower_state ); /* save states for event notify */
    if(NULL != f_callback)
    {
        f_callback(NULL,eventData1,eventData2);
    }
    return X_OK;
}
