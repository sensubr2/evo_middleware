/****************************************************************************
 *     Copyright (c) 2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: diagout.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1 $
 * $brcm_Date: 6/12/09 3:57p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/base/diagout.c $
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   6/12/09 3:57p cnovak
 * CSP236445: Remove references to balcore
 * 
****************************************************************************/

#include "ucos.h"    /* OS calls */
#include "bstd.h"
#include "bkni.h"
#include "burt.h"
#include "hditaskpriority.h"

/* Nexus includes */
#include "priv/nexus_core.h" /* Magnum handles */

#include "diagout.h"

#define BUFFER_SIZE (128 * 1024)

static BKNI_EventHandle hEventDataAdded;
static BKNI_EventHandle hEventBufferNotFull;
static BKNI_MutexHandle hMutexAdd;
static char acBuffer[BUFFER_SIZE];
static uint32_t uQueued;
static uint32_t uInOffset;
static uint32_t uOutOffset;

static BURT_ChannelHandle hChannelHandle;
static bool bDiagOutException;

static void
DiagOutTransmit(void)
{
    while (uQueued) {
        uint32_t uCanSend;
        uCanSend = BURT_GetAvailTxFifoCnt(hChannelHandle);
        if (uCanSend == 0) {
            // must be busy....
            // wait for right to transmit
            if (bDiagOutException) {
                continue;
            }
#ifdef INTMODE
            BKNI_WaitForEvent(hTxEventHandle, BKNI_INFINITE);
#else
            OSSched();
#endif
            continue;
        }
        BKNI_EnterCriticalSection();
        if (uCanSend > uQueued) {
            uCanSend = uQueued;
        }
        if (uOutOffset + uCanSend > BUFFER_SIZE) {
            uCanSend = BUFFER_SIZE - uOutOffset;
        }
        BKNI_LeaveCriticalSection();
        BURT_Write(hChannelHandle, acBuffer + uOutOffset, uCanSend);
        BKNI_EnterCriticalSection();
        uOutOffset += uCanSend;
        if (uOutOffset >= BUFFER_SIZE) {
            uOutOffset = 0;
        }
        uQueued -= uCanSend;
        BKNI_LeaveCriticalSection();
        BKNI_SetEvent(hEventBufferNotFull);
    }
}

static void
DiagAdd(char *data, int n, bool bBlocking, bool bCritSec)
{
    bool bKick = false;
    uint32_t uToDo = n;
    uint32_t uThresh = bBlocking ? BUFFER_SIZE / 2 : BUFFER_SIZE;

    for (;;) {
        if (!bCritSec) {
            BKNI_EnterCriticalSection();
        }
        while (uToDo && uQueued < uThresh) {
            uint32_t uCanWrite = uThresh - uQueued;
            if (uCanWrite > BUFFER_SIZE - uInOffset) {
                uCanWrite = BUFFER_SIZE - uInOffset;
            }
            if (uCanWrite > uToDo) {
                uCanWrite = uToDo;
            }
            BKNI_Memcpy(acBuffer + uInOffset, data, uCanWrite);
            bKick = true;
            uQueued += uCanWrite;
            uInOffset += uCanWrite;
            if (uInOffset >= BUFFER_SIZE) {
                uInOffset = 0;
            }
            data += uCanWrite;
            uToDo -= uCanWrite;
        }
        if (!bCritSec) {
            BKNI_LeaveCriticalSection();
        }
        if (uToDo == 0 || !bBlocking || bCritSec) {
            break;
        }
        BKNI_WaitForEvent(hEventBufferNotFull, BKNI_INFINITE);
    }
    if (bKick) {
        BKNI_SetEvent(hEventDataAdded);
    }
}

static int
DiagOutDivert(int fd, char *data, int n, int bBlocking, int bCritSec)
{
    int done = n;

    if (bBlocking && !bCritSec) {
        BKNI_AcquireMutex(hMutexAdd);
    }

    while (n > 0) {
        char *rp = BKNI_Memchr(data, '\n', n);
        if (rp) {
            int o = rp - data;
            DiagAdd(data, o, bBlocking, bCritSec);
            DiagAdd("\r\n", 2, bBlocking, bCritSec);
            n -= o + 1;
            data += o + 1;
        }
        else {
            DiagAdd(data, n, bBlocking, bCritSec);
            n = 0;
        }
    }

    if (bBlocking && !bCritSec) {
        while (uQueued > 0) {
            BKNI_WaitForEvent(hEventBufferNotFull, BKNI_INFINITE);
        }
        BKNI_ReleaseMutex(hMutexAdd);
    }

    if (bDiagOutException) {
        DiagOutTransmit();
    }
    return done;
}

static int
DiagInDivert(int fd, char *data, int n)
{
    uint32_t uiActuallyRead;
    BURT_RxError eRxError;
    // ugh
    for (;;) {
        BURT_Read(hChannelHandle, data, n, &uiActuallyRead, &eRxError);
        if (uiActuallyRead) {
            break;
        }
        OSTimeDly(1);
    }
    return uiActuallyRead;
}

extern int (*writedivert)(int fd, char *data, int n, int bBlocking, int bCritSec);
extern int (*readdivert)(int fd, char *data, int n);

static int
DiagOutTask(BKNI_TaskHandle hHandle, void *pArg)
{
    /* Initialise BURT */
    BERR_Code ec;
    BURT_Settings sDefaults;
    BURT_Handle hBurtHandle;
    BURT_ChannelSettings sChannelDefaults;
    BKNI_EventHandle hTxEventHandle;

    BURT_GetDefaultSettings(&sDefaults, g_NEXUS_pCoreHandles->chp);
    ec = BURT_Open(&hBurtHandle, g_NEXUS_pCoreHandles->chp, g_NEXUS_pCoreHandles->reg, g_NEXUS_pCoreHandles->bint, &sDefaults);
    if (ec != BERR_SUCCESS) {
        return ec;
    }

    BURT_GetChannelDefaultSettings(hBurtHandle, 1, &sChannelDefaults);
#ifndef INTMODE
    sChannelDefaults.txIntMode = false;
    sChannelDefaults.rxIntMode = false;
#endif
    ec = BURT_OpenChannel(hBurtHandle, &hChannelHandle, 1, &sChannelDefaults);
    if (ec != BERR_SUCCESS) {
        return ec;
    }

#ifndef INTMODE
    ec = BURT_GetTxEventHandle(hChannelHandle, &hTxEventHandle);
    if (ec != BERR_SUCCESS) {
        return ec;
    }
#endif

    writedivert = DiagOutDivert;
    readdivert = DiagInDivert;

    for (;;) {
        // wait for data to transmit
        BKNI_WaitForEvent(hEventDataAdded, BKNI_INFINITE);
        DiagOutTransmit();
    }
}

void
DiagOutException(void)
{
    /* Stub the public interface for this module. We're not using it right
       now and removing it from the build would be a bigger pain
    */
    return;

    bDiagOutException = true;
    DiagOutTransmit();
}

BERR_Code
DiagOutInit(void)
{
    BERR_Code ec;
    BKNI_TaskHandle hTaskHandle;

    /* Stub the public interface for this module. We're not using it right
       now and removing it from the build would be a bigger pain
    */
    return BERR_SUCCESS;
    

    ec = BKNI_CreateEvent(&hEventDataAdded);
    if (ec != BERR_SUCCESS) {
        return ec;
    }

    ec = BKNI_CreateEvent(&hEventBufferNotFull);
    if (ec != BERR_SUCCESS) {
        return ec;
    }

    ec = BKNI_CreateMutex(&hMutexAdd);
    if (ec != BERR_SUCCESS) {
        return ec;
    }

    BKNI_SetEvent(hEventBufferNotFull);

    return BKNI_AddTask(&hTaskHandle, DiagOutTask, eTASKP_DIAGOUT, 0);
}
