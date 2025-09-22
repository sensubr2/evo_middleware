/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

  Description: This file was added to have all xtvfs stubbed functions (when using fs_fos
  some of the funcs are not defined). Moved from corestubs.c.

  Written by Yoram Sabban, moved here by Yanor Barros

\*****************************************************************************/

/* This file should be used for MOR platform ONLY, in case that they use 
 * non-regular XTVFS. In this case they should be using stubs for all the Low 
 * level FS. In order to run this option the flag "XTVFS_STUB" should be 
 * defined.                                                                  */
#ifdef XTVFS_STUB

#include "xtvtypes.h"

// **** Yoram ****
#include "xtvhd.h"
#include "xtvfsapi.h"
#include "xtvfstest.h"


// *** Yoram *** Addition of stubs !!!

void DelTaskSetPriority (unsigned int new_priority)
{
	 
}

XSTATUS XHddLowWrite(int driveno, XULONG lba, void *buffer, XUSHORT count)
{
   return 0;
}

XSTATUS XHddLowRead(int driveno, XULONG lba, void *buffer, XUSHORT count)
{
	return 0;
}

XHddLow_Status XHddLowGetStatus(int driveno)
{
	return 0;
}


int WaitFreeSpaceTaskEnd(void)
{
	return 0;
}

unsigned long DelTaskGetSleepTimeBetweenDel (void)
{
	return 0;
}

void DelTaskSetSleepTimeBetweenDel (unsigned long new_sleep_time)
{
}

int DelTaskQueueFull(void)
{
	return 0;
}

XTVFSSTATUS XTVFS_DetailedDiskFreeSpace(char* drive, XTVFSDetailedSpaceInfo* diskInfo)
{
	return 0;
}

unsigned long FreeSpaceManager_Get_Preorder_size (void)
{
	return 0;
}

int CheckFreeSpaceListVsFAT (void)
{
	return 0;
}

XTVFSSTATUS CompareExtFileWithFAT (char * StrFileName, int context)
{
    return 0;
}

XTVFSSTATUS  XTVFS_TestGetInfo (
    char*				drive_id, /* in, The name of the drive to be inquired, i.e "A:" */
    int					infoType,	/* what info to get,XHddTest_InfoType */
    void				*inParams,	/* depends on test */
    void				*outParams	/* depends on test */
    )
{
	return 0;
}

XSTATUS XHddLowInit(XHddLow_CRITICAL_ERROR_HANDLER errorHandler)
{
	return 0;
}
XSTATUS XHddLowGetMaxDrivesCount(int* drivesCount)
{
	return 0;
}
XSTATUS XHddLowOpen(int driveno, XHddLow_DRIVE_INFO* pinfo)
{
	return 0;
}

XSTATUS XHddLowClose(int driveno)
{
	return 0;
}
XSTATUS XHddLowFlush(int driveno)
{
	return 0;
}
XSTATUS XHddLowGetSerialNumber(int driveno, char* pserialno)
{
	return 0;
}

XBOOL XHddLowChkMediaChange(int driveno)
{
	return (XTRUE);
}

int GetMaxOpenedStreams(void)
{
	return 0;
}

void FreeSpaceManager_Set_Preorder_size (unsigned long new_preorder_size)
{
}

//#ifdef HDISHIM_USED
XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState)
{
    return 0;
}
//#endif

#endif /* XTVFS_STUB */

