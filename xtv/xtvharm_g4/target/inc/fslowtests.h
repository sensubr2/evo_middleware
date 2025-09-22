/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fslowtests.h
*  Author              : Yoram Sabban
*  Originated          : 25 / 06 / 2006 
*
*  Description         : Contains the implementation of the File-System
*						 low API functions.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 7 $$Author: Ysabban $$Date: 8/29/05 5:34p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc/fsbastests.h $Author: SWaksman
*$Date: 8/29/05 5:34p $Modtime:
*$Revision: 7 $Workfile:
*$History: fsbastests.h $ 	File history, VSS format
 * 
 * 
 ******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */

/********************************************************************\
\ DEFINITIONS
\********************************************************************/


/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/

/*Section A - Function For Testing Procedures :*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Init(void);
/*
\Description : #50 . Call the XHdd File-System Low Init API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Open(int Driveno);
/*
\Description : #51 . Call the XHdd File-System Low Open API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Close(int Driveno);
/*
\Description : #52 . Call the XHdd File-System Low Close API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Get_Max_DriveCnt(void);
/*
\Description : #53 . Call the XHdd File-System Low Get Max Drive Count API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Read(int DriveNo, LBA lba, XULONG num_of_sectors);
/*
\Description : #54 . Call the XHdd File-System Low Read API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Write(int DriveNo, LBA lba, XULONG num_of_sectors);
/*
\Description : #55 . Call the XHdd File-System Low Write API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Flush(int Driveno);
/*
\Description : #56 . Call the XHdd File-System Low Flush API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Get_SerialNum(int Driveno);
/*
\Description : #57 . Call the XHdd File-System Low Get Serial Number API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Get_Status(int Driveno);
/*
\Description : #58 . Call the XHdd File-System Low Get Status API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Check_Media_Change(int Driveno);
/*
\Description : #59 . Call the XHdd File-System Low Check Media Change API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_Abort(void);
/*
\Description : #60 . Call the XHdd File-System Low Abort API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_DMA_Read(int DriveNo, LBA lba, XULONG num_of_sectors, int Chk_Err_Flag);
/*
\Description : #61 . Call the XHdd File-System Low DMA Read API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/*========================================================================*/
XSTATUS FSTests_XHddLow_DMA_Write(int DriveNo, LBA lba, XULONG num_of_sectors, int Chk_Err_Flag);
/*
\Description : #62 . Call the XHdd File-System Low DMA Write API function.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/



