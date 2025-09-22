/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			XtvHD.h
	Author:			Semion Zak
	Date:			29/05/2000

	Description:	Low level HD interface
	History:
	Version:		2
****************************************************************************/
#ifndef _XTVHD_H_
#define _XTVHD_H_

/**********************************************\
INCLUDE FILES
\**********************************************/
#include "powerstate.h"

/**********************************************\
DEFINITIONS
\**********************************************/

/* minimal buffer alignment for XHddLowRead and XHddLowWrite, should be power of 2 */
/* This block should be unflagged once the XTVFS changed to support HPF 4.5. */
#ifdef HARM_HDD_HEALTH_SUPPORT
 #ifdef ALIGN8
 #define BUFFER_ALIGNMENT 8
 #else 
 #define BUFFER_ALIGNMENT 4
 #endif
#endif /* HARM_HDD_HEALTH_SUPPORT */

typedef enum xtvfsl_status{
	XHddLow_OK						= 0,
	XHddLow_BAD_FORMAT				= 1,
	XHddLow_NO_CARD					= 2,
	XHddLow_BAD_CARD				= 3,
	XHddLow_CHANGED_CARD			= 4,
	XHddLow_CARD_FAILURE			= 5,
	XHddLow_ID_ERROR				= 6,
	XHddLow_ECC_ERROR				= 7,
	XHddLow_ARGS_ERROR				= 8,
	XHddLow_BUS_ERROR				= 9,
	XHddLow_TIMEOUT					= 10,
	XHddLow_POWER_STATE_NOT_READY	= 11
} XHddLow_Status;

typedef enum xtv_hd_error_reaction{
	XHddLow_ABORT    = 1,
	XHddLow_RETRY    = 2
} XHddLow_ERROR_REACTION;

typedef struct xtvfsl_drive_info{
	XUSHORT		StructureSize;		/* Size of this structure, sizeof(XHddLow_DRIVE_INFO) */
	XUSHORT		SectorSize;			/* Size of sector, currently 512 */
	XULONG		TotalLba;			/* Size of disk, count of sectors */
	XUSHORT		NumCylinders;		/* Count of cylinders in disk */
	XUCHAR		NumHeads;			/* Count of heads in disk */
	XUCHAR		SecPTrack;			/* Count of heads per track */
	XUCHAR		MediaDescriptor;	/* Media Descriptor, for HD it is 0xF8 */
	XUCHAR		AllocationUnit;		/* Count of sectors in claster, is not used for HD */
	XUCHAR		Reserved[2];		/* Reserved for future use */
    XULONG      MemBufAlignment;    /* Recommanded address alignment for memory buffers */
} XHddLow_DRIVE_INFO;

typedef enum _xdmastatus {
  XDMA_SUCCEED     = 0x0,
  XDMA_ERROR       = 0x1,
  XDMA_IO          = 0x2
} XDMASTATUS;

/**********************************************\
FUNCTIONS PROTOTYPES
\**********************************************/
/*
	CRITICAL ERROR HANDLER function is provided by File system to report disk problems
	if media_status == XHddLow_CARD_FAILURE) call card_failed_handler
	if ((ret_val == CRITICAL_ERROR_ABORT) && (pdr->opencount > 0) call pc_dskfree before return.
*/
typedef XHddLow_ERROR_REACTION  (*XHddLow_CRITICAL_ERROR_HANDLER)(int driveno, XHddLow_Status media_status, XULONG sector);

/*
  DMA call back, provides by File system to report DMA actions' status.
  status : in, exit status of DMA action.
  actualCount : in, how many bytes were actually written/read.
*/
typedef void (*XHDD_LOW_DMA_FINISHED)(XDMASTATUS status, XULONG actualCount);

#ifdef CHECK_FORMAT
#ifndef HDD_LOW
#define XHddLowRead		MyXHddLowRead
#define XHddLowWrite	MyXHddLowWrite
#endif //HDD_LOW
#endif //CHECK_FORMAT

/* LowLevel HD layer initialization */
XSTATUS XHddLowInit(XHddLow_CRITICAL_ERROR_HANDLER errorHandler);
XSTATUS XHddLowGetMaxDrivesCount(int* drivesCount);
XSTATUS XHddLowOpen(int driveno, XHddLow_DRIVE_INFO* pinfo);

XSTATUS XHddLowClose(int driveno);
XSTATUS XHddLowFlush(int driveno);
				/* IO operations are raw - lba is physical address without partition account */
XSTATUS XHddLowRead(int driveno, XULONG lba, void *buffer, XUSHORT count);
XSTATUS XHddLowWrite(int driveno, XULONG lba, void *buffer, XUSHORT count);

/* DMA operations */
XSTATUS XHddLowDmaRead(int driveno, XULONG lba, void *buffer, XULONG count, 
		       XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag);
XSTATUS XHddLowDmaWrite(int driveno, XULONG lba, void *buffer, XULONG count, 
			XHDD_LOW_DMA_FINISHED callback, int checkErrorFlag);

XSTATUS XHddLowErase(int driveno, XULONG lba,  XUSHORT count);
				/* sizeof(*pserialno) should be more than 61 */
XSTATUS XHddLowGetSerialNumber(int driveno, char* pserialno);
				/* LowLevel Formating To be defined */
XSTATUS XHddLowFormat(int driveno);
				/* check, if Disk was replaced (currently it is always XFALSE*/
XBOOL XHddLowChkMediaChange(int driveno);

				/* Stop all pending IO operations */
XSTATUS XHddLowAbort(void);
XHddLow_Status XHddLowGetStatus(int driveno);

/* power state functions */
				/* change power state */
XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState);
				/* power state query */
XSTATUS XHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState);
				/* callback function to inform about power state change */
typedef void (*XHDD_LOW_POWER_STATE_CHANGED)(
			int				driveno,
			XTV_POWER_STATE powerState	/* new power state */
					);
				/* ask HDD driver to call callback on every power state change */
XSTATUS XHddLowAttachPowerObserver(XHDD_LOW_POWER_STATE_CHANGED callback);
				/* ask HDD driver which power state it supports */
XSTATUS XHddLowGetAvailablePowerStates(
			int				driveno,
			int				*powerState		/* out, ORed supported power states */
			);

				/* returns 1 if powerState enables IO operations, 0 otherwise */
int XHddLowPowerReady(int driveno, XTV_POWER_STATE powerState); 

/* This block should be unflagged once the XTVFS changed to support HPF 4.5*/
#ifdef HARM_HDD_HEALTH_SUPPORT
/*****************************************************************************\
  Functions to test HD or inquire HD info.
\*****************************************************************************/
/*****************************************************************************\
 callback function prototype, called by XHddLowTestExecuteOnDisk on test end or abort 
\*****************************************************************************/
typedef void (*XHddLowTestCallback)(
		int		driveno, 
		int		test_id,		/* in, test ID, XHddTest_TestType */
		void	*outParams		/*  pointer received from XHddLowTestExecuteOnDisk, filled with results */
		);

/*****************************************************************************\
	executes test
	if something wrong (including a situation that another test is already in the middle of execution on the same 
		   drive) - return X_ERROR (callback will not be called)
    else (can do the test)
		if callback == 0 (function is syncronous), do the test now and return when finished (callback will not be called)
        else (function is asyncronous), return immediately X_OK and call callback when test ends or aborted 
\*****************************************************************************/
XSTATUS XHddLowTestExecuteOnDisk (
		int					driveno, 
		int					test_id,		/* in, test to be run, XHddTest_TestType */
		void				*inParams,		/* in, depends on test */
		void				*outParams,		/* out, depends on test */
		XHddLowTestCallback	callback		/* in, function to be called on test end */
		);

/*****************************************************************************\
Aborts test. 
Return X_OK if *result = XHDDTEST_ABORTED or *result =  XHDDTEST_NOT_ABORTED
Return X_ERROR if *result = XHDDTEST_NO_TEST_RUN or *result =  XHDDTEST_ABORT_ERROR
X_OK should be returned before callback call.
\*****************************************************************************/
/* Ofer OPEN: Can we define maximum time limitation for abort action ??? !!!!! */
XSTATUS XHddLowTestAbort(
		int						driveno, 
		int						*result		/* out, result code,XHddTest_AbortResult */
		);

/*****************************************************************************\
  gets info of type infoType, synchronous
\*****************************************************************************/
XSTATUS XHddLowTestGetInfo (
		int					driveno, 
		int					infoType,		/* in, what info to get, XHddTest_InfoType */
		void				*inParams,		/* in, depends on test */
		void				*outParams		/* out, depends on test */
		);
#endif /* HARM_HDD_HEALTH_SUPPORT */

#endif /* _XTVHD_H_ */
