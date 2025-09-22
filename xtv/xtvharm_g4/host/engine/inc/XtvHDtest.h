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

****************************************************************************/
#ifndef _XTVHDTEST_H_
#define _XTVHDTEST_H_
#include "XtvTypes.h"


//test modes

#define  GEN_MODE1 1
#define  GEN_MODE2 2
#define  GEN_MODE3 3
#define  GEN_MODE4 4
#define  GEN_MODE5 5
typedef enum xtvfsl_status{
	XHddLow_OK			= 0,
	XHddLow_BAD_FORMAT   = 1,
	XHddLow_NO_CARD      = 2,
	XHddLow_BAD_CARD     = 3,
	XHddLow_CHANGED_CARD = 4,
	XHddLow_CARD_FAILURE = 5,
	XHddLow_ID_ERROR     = 6,
	XHddLow_ECC_ERROR    = 7,
	XHddLow_ARGS_ERROR	= 8,
	XHddLow_BUS_ERROR	= 9,
	XHddLow_TIMEOUT		=10
} XHddLow_Status;

typedef enum xtv_hd_error_reaction{
	XHddLow_ABORT    = 1,
	XHddLow_RETRY    = 2
} XHddLow_ERROR_REACTION;

typedef struct xtvfsl_drive_info{
	XUSHORT		StructureSize;	//2	/* Size of this structure, sizeof(XHddLow_DRIVE_INFO) */
	XUSHORT		SectorSize;		//4	/* Size of sector, currently 512 */
	XULONG		TotalLba;	//8		/* Size of disk, count of sectors */
	XUSHORT		NumCylinders;//10		/* Count of cylinders in disk */
	XUCHAR		NumHeads;			/* Count of heads in disk */
	XUCHAR		SecPTrack;			/* Count of heads per track */
	XUCHAR		MediaDescriptor;	/* Media Descriptor, for HD it is 0xF8 */
	XUCHAR		AllocationUnit;		/* Count of sectors in claster, is not used for HD */
	XUCHAR		Reserved[2]; //16		/* Reserved for future use */
} XHddLow_DRIVE_INFO;

#define CRITICAL_ERROR_ABORT    1

/*
	CRITICAL ERROR HANDLER function is provided by File system to report disk problems
	if media_status == XHddLow_CARD_FAILURE) call card_failed_handler
	if ((ret_val == CRITICAL_ERROR_ABORT) && (pdr->opencount > 0) call pc_dskfree before return.
*/
typedef XHddLow_ERROR_REACTION  (*XHddLow_CRITICAL_ERROR_HANDLER)(int driveno, XHddLow_Status media_status, XULONG sector);

XHddLow_ERROR_REACTION  critical_error_handler(int driveno, XHddLow_Status media_status, XULONG sector);
				/* LowLevel HD layer initialization */
XSTATUS XHddLowInit(XHddLow_CRITICAL_ERROR_HANDLER errorHandler);

XSTATUS XHddLowOpen(int driveno, XHddLow_DRIVE_INFO* pinfo);

XSTATUS XHddLowClose(int driveno);
XSTATUS XHddLowFlush(int driveno); //
				/* IO operations are raw - lba is physical address without partition account */
XSTATUS XHddLowRead(int driveno, XULONG lba, void *buffer, XUSHORT count);
XSTATUS XHddLowWrite(int driveno, XULONG lba, void *buffer, XUSHORT count);
XSTATUS XHddLowErase(int driveno, XULONG lba,  XUSHORT count);//delete or clear
				/* sizeof(*pserialno) should be more than 61 */
XSTATUS XHddLowGetSerialNumber(int driveno, char* pserialno);
				/* LowLevel Formating To be defined */
XSTATUS XHddLowFormat(int driveno);
				/* check, if Disk was replaced (currently it is always XFALSE*/
XBOOL   XHddLowChkMediaChange(int driveno);

				/* Stop all pending IO operations */
XSTATUS XHddLowAbort(void);
XHddLow_Status XHddLowGetStatus(int driveno);

#endif /* _XTVHDTEST_H_ */
