/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
* \IMPLEMENTATION DETAILS : This file is created to support all the Low level
*							File-System API functions.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fslowtests.c
*  Author              : Yoram Sababn
*  Originated          : 26/06/05
*
*  Following is the Harmonizer functions list included in this file :
*	General File-System tests :
*	---------------------------
*					FSTests_XHddLow_Init
*					FSTests_XHddLow_Open
*					FSTests_XHddLow_Close
*					FSTests_XHddLow_Get_Max_DriveCnt
*					FSTests_XHddLow_Read
*					FSTests_XHddLow_Write
*					FSTests_XHddLow_Flush
*					FSTests_XHddLow_Get_SerialNum
*					FSTests_XHddLow_Get_Status
*					FSTests_XHddLow_Check_Media_Change
*					FSTests_XHddLow_Abort
*					FSTests_XHddLow_DMA_Read
*					FSTests_XHddLow_DMA_Write
*	Power state tests :
*	-------------------
*					FSTests_AttachPowerObserver
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 4 $$Author: Ysabban $$Date: 9/05/05 3:03p $
*
* \CHANGE HISTORY
*
******************************************************************************/

/*****************************************************************************
\INCLUDE FILES
\*****************************************************************************/
/* System include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Project include files */
#include "xtvfsapi.h"
#include "xtvtypes.h"
//#include "fslowtests.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xhdebug.h"
#include "fstestdef.h"
#include "xtvhd.h"
#include "fslowtests.h"
/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: fslowtests.c $"
#define FILE_REVISION  		"$Revision: 1 $"
#define FILE_DATE			"$Date: 26/06/06 3:03p $"

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Shlomi Waksman, and may be changed in the future as needed.
 */

#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "fslowtest.c"

/*****************************************************************************\
\Constants
\*****************************************************************************/


#define SECTOR_LEN     512
#define BEGIN_LBA       20
#define MIDDLE_LBA    1000

#define dword unsigned long

/*****************************************************************************\
\Variables
\*****************************************************************************/


/*****************************************************************************\
\Private Functions Prototypes
\*****************************************************************************/
XBOOL computechksum (char buf_read[SECTOR_LEN], int *CheckSum);
void FillNormalBuff (char buf1[SECTOR_LEN]);
XHddLow_ERROR_REACTION  critical_err_handler(int driveno, int media_status, dword sector);




/*========================================================================*/
XSTATUS FSTests_XHddLow_Init(void)
/*
\Description : #50 . Call the XHdd File-System Low Init API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs;

	fs = XHddLowInit((XHddLow_CRITICAL_ERROR_HANDLER)critical_err_handler);

	return fs;
}


/*========================================================================*/
XSTATUS FSTests_XHddLow_Open(int Driveno)
/*
\Description : #51 . Call the XHdd File-System Low Open API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs;
	XHddLow_DRIVE_INFO* pinfo;
	char str_res[200];

	pinfo = NULL;

	fs = XHddLowOpen(Driveno, pinfo);

	if (fs == X_OK)
	{
		sprintf (str_res, "The Structure size = %d, the sector size = %d, the total LBAs = %lu \n",
					    (int)pinfo->StructureSize, (int)pinfo->SectorSize, pinfo->TotalLba);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str_res);

		sprintf (str_res, "The num of cylinders = %d, the num heads = %c, the SecPtrack = %c \n",
			(int)pinfo->NumCylinders, pinfo->NumHeads, pinfo->SecPTrack);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str_res);

		sprintf (str_res, "The Media descr = %c, the alloc unit = %c\n",
			pinfo->MediaDescriptor, pinfo->AllocationUnit);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str_res);
	}

	return fs;
}
/*========================================================================*/
XSTATUS FSTests_XHddLow_Close(int Driveno)
/*
\Description : #52 . Call the XHdd File-System Low Close API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs;

	fs = XHddLowClose(Driveno);

	return fs;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Get_Max_DriveCnt(void)
/*
\Description : #53 . Call the XHdd File-System Low Get Max Drive Count API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs = X_OK;
/*	char str_res[100]; */
	int drivesCount;

	drivesCount = 0;
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "This is not implemented !!!");

//    fs = XHddLowGetMaxDrivesCount(&drivesCount);

//    if (fs == X_OK)
//    {
//        sprintf (str_res, "The drives counter is = %d.",drivesCount);
//        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str_res);
//    }

	return fs;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Read(int DriveNo, LBA lba, XULONG num_of_sectors)
/*
\Description : #54 . Call the XHdd File-System Low Read API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	LBA lba_num;
	int CheckSum, i;
	char buf_read[SECTOR_LEN], res_str[150], first_buf[SECTOR_LEN];
	XSTATUS fs_rc = X_OK;
	XBOOL NormalBuff;

	lba_num = 0;
	NormalBuff = XTRUE;
	CheckSum = 0;

	if (lba < 0)
		return X_ERROR;

	for(lba_num = lba; lba_num < lba + (long) num_of_sectors; lba_num++)
	{
		fs_rc = XHddLowRead(DriveNo, lba_num, buf_read, 1);

		if (fs_rc != X_OK)
			break;

		// Checks whether all the buffers read contains the normal content that 
		// we wrote.
		if (computechksum (buf_read, &CheckSum) != XTRUE)
		{
			NormalBuff = XFALSE;
		}

		// Save the first 10 bytes to another buffer.
		if (lba_num == lba)
		{
			for (i=0; i < 10;i++)
				first_buf[i] = buf_read[i];
		}

	}

	if (fs_rc == X_OK)
	{
		if (NormalBuff == XTRUE)
			sprintf(res_str,"The buffers read contains a PRE-WRITTEN content");
		else
			sprintf(res_str,"The buffers read contains a NON PRE-WRITTEN content ");

		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, res_str);

		sprintf(res_str,"The buffers CheckSum = %d", CheckSum);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, res_str);

		sprintf(res_str,"The first chars of buf is = 0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,", 
			    first_buf[0],first_buf[1],first_buf[2],first_buf[3],first_buf[4],
				first_buf[5],first_buf[6],first_buf[7],first_buf[8],first_buf[9]);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, res_str);
	}
	
	return fs_rc;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Write(int DriveNo, LBA lba, XULONG num_of_sectors)
/*
\Description : #55 . Call the XHdd File-System Low Write API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	LBA lba_num;
	char buf_write[SECTOR_LEN];
	XSTATUS fs_rc = X_OK;

	if (lba < 0)
		return X_ERROR;

	// Fill the buffer to write with a normal content.
	FillNormalBuff(buf_write);

	for(lba_num = lba; lba_num < lba + (long) num_of_sectors; lba_num++)
	{
		fs_rc = XHddLowWrite(DriveNo, lba_num, buf_write, 1);

		if (fs_rc != X_OK)
			break;
	}

	return fs_rc;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Flush(int Driveno)
/*
\Description : #56 . Call the XHdd File-System Low Flush API function.
			   The test is done by writting in the middle of the disk
			   after it to the begining of thedisk and then call to the
			   flush function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	LBA lba_num;
	char buf_write[SECTOR_LEN];
	XSTATUS fs_rc = X_OK;

	// Fill the buffer to write with a normal content.
	FillNormalBuff(buf_write);

	for(lba_num = MIDDLE_LBA; lba_num < MIDDLE_LBA + 500; lba_num++)
	{
		fs_rc = XHddLowWrite(Driveno, lba_num, buf_write, 1);

		if (fs_rc != X_OK)
			return X_ERROR;
	}

	for(lba_num = BEGIN_LBA; lba_num < BEGIN_LBA + 2; lba_num++)
	{
		fs_rc = XHddLowWrite(Driveno, lba_num, buf_write, 1);

		if (fs_rc != X_OK)
			return X_ERROR;
	}

	fs_rc = XHddLowFlush(Driveno);

	return fs_rc;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Get_SerialNum(int Driveno)
/*
\Description : #57 . Call the XHdd File-System Low Get Serial Number API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs;
	char str_res[100];
	char pserialno[40];

	pserialno[0] = 0;

	fs = XHddLowGetSerialNumber(Driveno, pserialno);

	if (fs == X_OK)
	{
		pserialno[20] = '\0';
		sprintf (str_res, "The drives serial number of drive num %d is = %s.",Driveno ,pserialno);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str_res);
	}

	return fs;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Get_Status(int Driveno)
/*
\Description : #58 . Call the XHdd File-System Low Get Status API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XHddLow_Status fs_rc;
	XSTATUS fs;
	char str_res[100];

	fs_rc = 0;//XHddLowGetStatus(Driveno);

	if (fs_rc == XHddLow_OK)
	{
		fs = X_OK;
		sprintf (str_res, "The status of the drive num %d is = %d.",Driveno ,fs_rc);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str_res);
	}
	else
		fs = X_ERROR;

	return fs;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Check_Media_Change(int Driveno)
/*
\Description : #59 . Call the XHdd File-System Low Check Media Change API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs = X_OK;
	XBOOL fs_rc;
	char str_res[100];

	fs_rc = XHddLowChkMediaChange(Driveno);

	if (fs_rc == XTRUE)
		sprintf (str_res, "The media of drive num %d has been CHANGED.", Driveno);
	else
		sprintf (str_res, "The media of drive num %d HAS NOT been CHANGED.", Driveno);

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, str_res);

	return fs;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_Abort(void)
/*
\Description : #60 . Call the XHdd File-System Low Abort API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs = X_OK;

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "This is not implemented !!!");

//	fs = XHddLowAbort();

	return fs;
}

/*========================================================================*/
XSTATUS FSTests_XHddLow_DMA_Read(int DriveNo, LBA lba, XULONG num_of_sectors, int Chk_Err_Flag)
/*
\Description : #61 . Call the XHdd File-System Low DMA Read API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{	
	XSTATUS fs_rc = X_OK;
	char res_str[100];

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Currently, the DMA read is not supported as pure DMA !");
	sprintf (res_str, "The params are DriveNo = %d, LBA = %lu, NumSectots = %lu, ChkErrFlag = %d",
					DriveNo, lba, num_of_sectors, Chk_Err_Flag);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, res_str);

	return fs_rc;
}
/*========================================================================*/
XSTATUS FSTests_XHddLow_DMA_Write(int DriveNo, LBA lba, XULONG num_of_sectors, int Chk_Err_Flag)
/*
\Description : #62 . Call the XHdd File-System Low DMA Write API function.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XSTATUS fs_rc = X_OK;
	char res_str[100];

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Currently, the DMA write is not supported as pure DMA !");
	sprintf (res_str, "The params are DriveNo = %d, LBA = %lu, NumSectots = %lu, ChkErrFlag = %d",
					DriveNo, lba, num_of_sectors, Chk_Err_Flag);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, res_str);

	return fs_rc;
}

/*========================================================================*/
/* The following functions are private ones. */
/*========================================================================*/

/*========================================================================*/
XBOOL computechksum (char buf_read[SECTOR_LEN], int *CheckSum)
/*
\Description : Compute the checksum and return the checksum value and
			   XTRUE, if it is a normal buffer content
			   XFALSE, else.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	XBOOL NormalContent;
	long lchksum;
	int i;

	NormalContent = XTRUE;
	lchksum = (long) *CheckSum;

	for (i=0; i < SECTOR_LEN; i++)
	{
		lchksum = (int) ((lchksum + buf_read[i]) & 0xFFFF);

		// Now check if it is the contains a Normal content.
		if (buf_read[i] != (i & 0xFF))
			NormalContent = XFALSE;
	}

	*CheckSum = (int) lchksum;

	return NormalContent;
} // computechksum

/*========================================================================*/
void FillNormalBuff (char buf1[SECTOR_LEN])
/*
\Description : Fills the buffer with a normal content. That is, it fill
			   the ASCII values from 0x00, 0x01,... to 0xFF.
\Returns : X_OK if ok, other if error.
\*========================================================================*/
{
	int i;

	for (i=0; i < SECTOR_LEN; i++)
	{
		// Now fill the ASCII number from 0 to 255 (0xFF) to the buffer.
		buf1[i] = (char) (i & 0xFF);
	}

} // FillNormalBuff


XHddLow_ERROR_REACTION  critical_err_handler(int driveno, int media_status, dword sector)
{
	char res_str[100];

	sprintf(res_str,"Running the Init with Drive = %d, media_stat = %d, sector = %lu",
					 driveno, media_status, (XULONG)sector);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, res_str);
	

	return (XHddLow_ABORT);
}
