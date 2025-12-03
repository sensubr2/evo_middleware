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
*  File Name           : dai-mw-rnc-mock.c
*  Author              :
*  Originated          :
*  Description         : EVO MW Remote Notification Services releated Mock interface.
*
******************************************************************************/

/* ======================================================================== */
/*                            INCLUDES                                      */
/* ======================================================================== */
#include "deviceman.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static XINIT_MODE_BITMASK f_xinit_mode=XINIT_MODE_FULL_PVR;
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
XSTATUS XINIT_SetCurrentMode(_in_ XINIT_MODE_BITMASK Mode /* \XRPC OUT */) ;
/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

XSTATUS XINIT_RegisterCommandFuncs(_in_ XCHAR* clientName/* \XRPC IN */, _in_ XINIT_COMMAND_FUNCS command_funcs, _in_ XULONG user_data, _out_ XINIT_USER_HANDLE* phXinitUser/* \XRPC OUT */)
{
    return X_OK;
}

XSTATUS XINIT_UnregisterCommandFuncs(XINIT_USER_HANDLE hXinitUser)
{
    return X_OK;
}

XSTATUS XINIT_ClientStoppedDevice(
                    XINIT_USER_HANDLE hXinitUser,
                    XDEVMAN_PHYSICAL_DEVICE_HANDLE stopped_device,
                    XSTATUS stop_status)
{
    return X_OK;
}

XSTATUS XINIT_GetCurrentMode(_out_ XINIT_MODE_BITMASK *pMode /* \XRPC OUT */)
{
    *pMode = f_xinit_mode;
    return X_OK;
}

XSTATUS XINIT_SetCurrentMode(_in_ XINIT_MODE_BITMASK Mode /* \XRPC OUT */)
{
    f_xinit_mode = Mode;
    return X_OK;
}

