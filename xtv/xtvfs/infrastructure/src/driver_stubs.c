/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  File System drivers stubs
*  Task/Module Name    :
*  File Name           :
*  Author              :
*
*  Description         :
*                      :
*
******************************************************************************
*
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#undef XTVFS_ERRSIM

#include "xtvdisk.h"
#include "xtvfs.h"
#include "xtvtypes.h"
#include "xtvhd.h"
#include "xtvfs_xdebug.h"

#ifndef __KERNEL__
#include "xtvhdtests.h"
#endif /*__KERNEL__*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("driver_stubs.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifdef XHDDLOWFLUSH_STUB
 const char *xtvfs_xhddlowflush_ver_version_str =
   "@(#)XTVFS: XHddLowFlush is stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;
#endif    /* #ifdef XHDDLOWFLUSH_STUB */


#ifdef XHDDLOWTESTGETINFO_STUB
 const char *xtvfs_xhddlowtestgetinfo_ver_version_str =
   "@(#)XTVFS: XHddLowTestGetInfo is stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;
#endif    /* #ifdef XHDDLOWTESTGETINFO_STUB */


#ifdef XHDDLOWTESTEXECUTEONDISK_STUB
 const char *xtvfs_xhddlowtestexecuteondisk_ver_version_str =
   "@(#)XTVFS: XHddLowTestExecuteOnDisk is stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;
#endif    /* #ifdef XHDDLOWTESTEXECUTEONDISK_STUB */
  



#ifdef XHDDLOWTESTABORT_STUB
 const char *xtvfs_xhddlowtestabort_ver_version_str =
   "@(#)XTVFS: XHddLowTestAbort is stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;
#endif    /* #ifdef XHDDLOWTESTABORT_STUB */


#ifdef XHDDLOWTESTABORTASYNCH_STUB
 const char *xtvfs_xhddlowtestabortasynch_ver_version_str =
   "@(#)XTVFS: XHddLowTestAbortAsynch is stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;

#endif    /* #ifdef XHDDLOWTESTABORTASYNCH_STUB */


#ifdef XHDDLOWDMA_STUB
 const char *xtvfs_xhddlowdmaread_ver_version_str =
   "@(#)XTVFS: XHddLowDmaRead is stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;

 const char *xtvfs_xhddlowdmawrite_ver_version_str =
   "@(#)XTVFS: XHddLowDmaWrite is stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;
#endif    /* #ifdef XHDDLOWDMA_STUB */


#ifdef XHDDLOWPOWERMANAGER_STUB
 const char *xtvfs_xhddlowpowermanager_ver_version_str =
   "@(#)XTVFS: XHddLow Power related functions are stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;

#endif

#ifdef XHDDLOWATA_STUB
  const char *xtvfs_xhddlowata_pass_through_ver_version_str =
   "@(#)XTVFS: XHddLow ATA pass-through related functions are stubbed in XTVFS !!!!! stub ver 2.0 " __DATE__" " __TIME__;
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

 XTVFSSTATUS XtvfsDeletePartition(int ppartno);    /* the function should not be used, so prototype in the c file is OK */
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
#ifdef XHDDLOWFLUSH_STUB
 XSTATUS XHddLowFlush(int driveno)
 {
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("%s\n", xtvfs_xhddlowflush_ver_version_str);
        stub_warning_print = 1;
    }
    return X_OK;
 }
#endif    /* #ifdef XHDDLOWFLUSH_STUB */


/*===========================================================================*/
#ifdef XHDDLOWTESTGETINFO_STUB
 XSTATUS XHddLowTestGetInfo (int driveno, int infoType, void *inParams, void *outParams)
 {
    XHddTest_SupportedInfoTypes* presult = ( XHddTest_SupportedInfoTypes*)outParams;
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("%s\n", xtvfs_xhddlowtestgetinfo_ver_version_str);
        stub_warning_print = 1;
    }

    if (XHDDTEST_TYPES_INFO_SUPPORTED == infoType) {
        presult->Size = sizeof (XHddTest_SupportedInfoTypes);
        presult->SupportedTest = XHDDTEST_TYPES_INFO_SUPPORTED;
        return X_OK;
    }
    else {
        return X_ERROR;
    }
 }
#endif    /* #ifdef XHDDLOWTESTGETINFO_STUB */


/*===========================================================================*/
#ifdef XHDDLOWTESTEXECUTEONDISK_STUB
 XSTATUS XHddLowTestExecuteOnDisk (int driveno, int test_id, void *inParams, void *outParams, XHddLowTestCallback callback)
 {
    XHddTest_SupportedTests *presult = ( XHddTest_SupportedTests*)outParams;
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("%s\n", xtvfs_xhddlowtestexecuteondisk_ver_version_str);
        stub_warning_print = 1;
    }

    if (XHDDTEST_TESTS_SUPPORTED == test_id) {
        presult->Size = sizeof (XHddTest_SupportedTests);
        presult->ResultCode = XHDDTEST_TEST_NO_ERROR;
        presult->SupportedTest = XHDDTEST_TESTS_SUPPORTED;
        return X_OK;
    }
    else {
        return X_ERROR;
    }
 }
#endif    /* #ifdef XHDDLOWTESTEXECUTEONDISK_STUB */


/*===========================================================================*/
#ifdef XHDDLOWTESTABORT_STUB
 XSTATUS XHddLowTestAbort(int driveno, int *result)
 {
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("%s\n", xtvfs_xhddlowtestabort_ver_version_str);
        stub_warning_print = 1;
    }

    return X_ERROR;
 }
#endif    /* #ifdef XHDDLOWTESTABORT_STUB */


/*===========================================================================*/
#ifdef XHDDLOWTESTABORTASYNCH_STUB
 XSTATUS XHddLowTestAbortAsynch(int driveno, int test_id, int *abortResult, XHddLowTestAbortCallback callback)
 {
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
		XDBG_Printf ("XHddLowTestAbortAsynch : driveno=%d,test_id=%d,abort_res=0x%x, callback=0x%x, %s\n", driveno,test_id,abortResult,callback,xtvfs_xhddlowtestabortasynch_ver_version_str);
        stub_warning_print = 1;
    }
    *abortResult = XHDDTEST_ABORT_ERROR;

    return X_ERROR;
 }
#endif    /* #ifdef XHDDLOWTESTABORTASYNCH_STUB */


/*===========================================================================*/
#ifdef XHDDLOWDMA_STUB

 static XDMASTATUS convert_XSTATUS_to_XDMASTATUS(XSTATUS stat)
 {
    XDMASTATUS dmaStat = XDMA_SUCCEED;

    switch ( stat ) {
        case X_OK:
            dmaStat = XDMA_SUCCEED;
            break;

        default:
            dmaStat = XDMA_ERROR;
            break;
    }

    return dmaStat;
 }

 #ifndef _DEBUG_DMA_CONTEXT

  XSTATUS XHddLowDmaRead(int driveno, XSECTOR lba, void *buffer, XULONG count,
               XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
  {
    XSTATUS stat;
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
      XDBG_Printf ("%s\n", xtvfs_xhddlowdmaread_ver_version_str);
      stub_warning_print = 1;
    }
    stat = XHddLowRead(driveno, lba, buffer, (unsigned short)count);
   /* a little weird : the call back happens before finishing the call... */    
    callback(driveno, convert_XSTATUS_to_XDMASTATUS(stat), count);
    return X_OK;
  }


  XSTATUS XHddLowDmaWrite(int driveno, XSECTOR lba, void *buffer, XULONG count,
            XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
  {
    XSTATUS stat;
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
      XDBG_Printf ("%s\n", xtvfs_xhddlowdmawrite_ver_version_str);
      stub_warning_print = 1;
    }
    stat = XHddLowWrite(driveno, lba, buffer, (unsigned short)count);
    /* a little wired : the call back happens before finishing the call... */
    callback(driveno, convert_XSTATUS_to_XDMASTATUS(stat), count);
    return X_OK;
  }

 #else     /* define _DEBUG_DMA_CONTEXT */

  /* implementation for debugging the XHddLowDma context */
  #include "xporting.h"

  #define DMA_INVALID_HANDLE (XULONG)(-1)

  /** In order to simulate the callback in different contex, a process will be created **/
  static unsigned long s_DmaQueue = DMA_INVALID_HANDLE;

  typedef struct _dma_task_queue_lm {
    XHDD_LOW_DMA_FINISHED callback;
    XULONG                count;
    XDMASTATUS            status;
    int                   driveno;
  } DMA_TASK_Q_ELEMENT;

  static void XHddLowDmaTask(void* param)
  {
    DMA_TASK_Q_ELEMENT message;
    int                ret;

    while ( s_DmaQueue == DMA_INVALID_HANDLE ) {
      X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 5);
    }

    while ( 1 ) {
      /* blocking wait for message */
      ret = X_NDS_OS_Get_MessageEx(s_DmaQueue, &message, sizeof(message));
      if ( X_NDS_OS_STATUS_FAIL == ret ) {
        XDEBUG_ERROR_0(0u,"XHddLowDmaTask: Failed to get message!!!!!");
      }
      /* call the callback */
      message.callback(message.driveno, message.status, message.count);

      X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() / 5 ); /* wait just a little bit... */
    }

    return;
  }

  static int XHddLowDmaInitTask()
  {
    X_NDS_OS_CreateProcess("XTVFS_DMA", XHddLowDmaTask, X_NDS_OS_PRIORITY_35,
             4096, 128, sizeof(DMA_TASK_Q_ELEMENT), &s_DmaQueue);
    return ( s_DmaQueue != DMA_INVALID_HANDLE );
  }

  /** done defining the task ***/


  XSTATUS XHddLowDmaRead(int driveno, XULONG lba, void *buffer, XULONG count,
               XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
  /*
    \Description: Implementing DMA-like call
    \Returns:     Returns X_OK.
  \*---------------------------------------------------------------------------*/
  {
    XSTATUS stat;
    DMA_TASK_Q_ELEMENT message;
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
      XDBG_Printf ("%s\n", xtvfs_xhddlowdmaread_ver_version_str);
      stub_warning_print = 1;
    }

    /* if task not created - create it now */
    if ( s_DmaQueue == DMA_INVALID_HANDLE ) {
      if ( ! XHddLowDmaInitTask() )
        return (! X_OK);
    }

    stat = XHddLowRead(driveno, lba, buffer, count);

    /* the callback will be run in the dma task context */
    message.callback = callback;
    message.status   = convert_XSTATUS_to_XDMASTATUS(stat);
    message.count    = count;
    message.driveno  = driveno;

    stat = X_NDS_OS_Send_MessageEx(s_DmaQueue, &message, sizeof(message));
    if ( stat == X_NDS_OS_STATUS_FAIL ) {
      return ( ! X_OK );
    }

    return X_OK;
  }

  XSTATUS XHddLowDmaWrite(int driveno, XULONG lba, void *buffer, XULONG count,
            XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag)
  /*
    \Description: Implementing DMA-like call
    \Returns:     Returns X_OK.
  \*---------------------------------------------------------------------------*/
  {
    XSTATUS stat;
    DMA_TASK_Q_ELEMENT message;
    static int stub_warning_print = 0;

    if (!stub_warning_print) {
      XDBG_Printf ("%s\n", xtvfs_xhddlowdmawrite_ver_version_str);
      stub_warning_print = 1;
    }

    /* if task not created - create it now */
    if ( s_DmaQueue == DMA_INVALID_HANDLE ) {
      if ( ! XHddLowDmaInitTask() )
        return (! X_OK);
    }
    stat = XHddLowWrite(driveno, lba, buffer, count);

    /* the callback will be run in the dma task context */
    message.callback = callback;
    message.status   = convert_XSTATUS_to_XDMASTATUS(stat);
    message.count    = count;
    message.driveno  = driveno;

    stat = X_NDS_OS_Send_MessageEx(s_DmaQueue, &message, sizeof(message));
    if ( stat == X_NDS_OS_STATUS_FAIL ) {
      return ( ! X_OK );
    }

    return X_OK;
  }

 #endif    /* _DEBUG_DMA_CONTEXT */

#endif    /* #ifdef XHDDLOWDMA_STUB */



#ifdef XHDDLOWPOWERMANAGER_STUB

 #include "powerstate.h"

 static XHDD_LOW_POWER_STATE_CHANGED s_PowerStateCallback = 0;

 static int xhddlowpowermanager_stub_warning_print = 0;
 #define XHDDLOWPOWERMANAGER_STUB_PRINT_ON_FIRST_CALL                                    \
                 if (!xhddlowpowermanager_stub_warning_print) {                          \
                     XDBG_Printf ("%s\n", xtvfs_xhddlowpowermanager_ver_version_str);    \
                     xhddlowpowermanager_stub_warning_print = 1;                         \
                 }

 /*-----------------------
  * power state functions
  *-----------------------*/
 /* change power state */
 XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState)
 {
    XHDDLOWPOWERMANAGER_STUB_PRINT_ON_FIRST_CALL

    /* Currently only one power state is available = On */
    if ( powerState != E_XTV_POWER_STATE_ON )
        return X_ERROR;
    else
        return X_OK;
 }

 /* power state query */
 XSTATUS XHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState)
 {
    XHDDLOWPOWERMANAGER_STUB_PRINT_ON_FIRST_CALL

    *powerState = E_XTV_POWER_STATE_ON;
    return X_OK;
 }

 /* ask HDD driver to call callback on every power state change */
 XSTATUS XHddLowAttachPowerObserver(XHDD_LOW_POWER_STATE_CHANGED callback)
 {
    XHDDLOWPOWERMANAGER_STUB_PRINT_ON_FIRST_CALL

    s_PowerStateCallback = callback;
    return X_OK;
 }

 /* ask HDD driver which power state it supports */
 XSTATUS XHddLowGetAvailablePowerStates(
            int             driveno,
            int *powerState     /* out, ORed supported power states */
            )
 {
    XHDDLOWPOWERMANAGER_STUB_PRINT_ON_FIRST_CALL

    *powerState = E_XTV_POWER_STATE_ON;
    return X_OK;
 }

 int XHddLowPowerReady(int driveno, XTV_POWER_STATE powerState)
 {
    XHDDLOWPOWERMANAGER_STUB_PRINT_ON_FIRST_CALL

    return (powerState == E_XTV_POWER_STATE_ON);
 }

 int XtvHDPowerReady(int driveno)
 {
    return XHddLowPowerReady(driveno, E_XTV_POWER_STATE_ON);
 }

#endif

#ifdef XHDDLOWATA_STUB

XSTATUS XHddLowExecATACommand(int driveno, 
	XHDDLOW_ATA_CMD *  pATACmd, 
	char * pBuf,
	unsigned int BufSize, 
	unsigned int * pResultSize,
	XHddLow_ATA_finished_cb_ptr pcb)
{
	XDEBUG_DEFINE_FUNC(XHddLowFlush) /* automatically added */ 
   static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("driveno = %d, pATACmd=0x%x, pbuf=0x%x, BufSize=%lu, pResultSize=0x%x, pcb=0x%x %s\n",driveno, pATACmd, pBuf, BufSize, pResultSize , pcb ,xtvfs_xhddlowata_pass_through_ver_version_str);
        stub_warning_print = 1;
    }

	return X_ERROR ; 
}

XSTATUS XHddLowATAReadAltReg(int driveno,
							XUCHAR  *pAltStat)
{
   static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("driveno = %d, pAltStat=0x%x %s\n",driveno, pAltStat, xtvfs_xhddlowata_pass_through_ver_version_str);
        stub_warning_print = 1;
    }

	return X_ERROR ; 
}

XSTATUS XHddLowHardReset(int driveno)
{
   static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("driveno = %d, %s\n",driveno,  xtvfs_xhddlowata_pass_through_ver_version_str);
        stub_warning_print = 1;
    }

	return X_ERROR ; 
}

XSTATUS XHddLowSoftReset(int driveno)
{
   static int stub_warning_print = 0;

    if (!stub_warning_print) {
        XDBG_Printf ("driveno = %d, %s\n",driveno,  xtvfs_xhddlowata_pass_through_ver_version_str);
        stub_warning_print = 1;
    }

	return X_ERROR ; 
}

#endif 





/* 
This function is an exception in this module, since it is USED by drivers rather than being implemented by them.
This function used to be implemented by XTVFS as an internal function and was removed.
Some drivers (pace) use this function which created link problems.
Since we do not want to support this functionality which is intrusive to XTVFS, the usage of this function is 
asserted and error is returned in any case.
*/
XTVFSSTATUS XtvfsDeletePartition(int ppartno)
{
	XDEBUG_DEFINE_FUNC(XtvfsDeletePartition);
		
	/*avoid warning*/
	ARGSUSED_INT(ppartno);

	XDEBUG_ERROR_0(0u, "XtvfsDeletePartition is a stub, it's not implemented and must not be used");
	return XTVFS_ERROR ; 
}
