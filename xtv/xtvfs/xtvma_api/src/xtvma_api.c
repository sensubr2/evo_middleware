/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: XTV Media Accees API
  ===========================================================================
  VSS file:    $Workfile: XTVMA_API.c $    $Revision: 19 $
  VSS last change:    $Author: Obeneliy $    $Date: 22/09/04 5:20p $    $Modtime: 22/09/04 4:58p $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <stdio.h>
#else
#include <linux/string.h>
#endif

/* project include files */
#include "xtvfs.h"
#include "mdmofwfacade.h"
#include "xtvmaapi.h"
#include "xporting.h"
#include "xtvdisk.h"
#include "meta_def.h"
#include "meta_srv.h"
#include "xtvma_common.h"
#include "xtvfs_xdebug.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Definitions for debug printouts - File name */
XDEBUG_DEFINE_FILE("xtvma_api.c", XFS)

/* For internal use to distinguish between cut to divide */
#define CUT             1
#define DIVIDE          2

/* For internal use to get just the stream file name or full path stream file name */
#define FULL_PATH_NAME  1
#define JUST_NAME       2

/* For internal use */
#define NON_OTV_MW      1
#define OTV_MW          2

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_XTVFS_PacketSize ;
extern const int g_StreamAllocationUnit;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char  null[]="";

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XSTATUS CutDivideRec (char *recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
							 unsigned long *actualTimeOffset,char *newRecName,int CutDivide);
static XSTATUS GetRecDir (char *recName, char *fullPath);
static XSTATUS GetStrFileName (char *recName, char *strFileName, int FullName);
static XSTATUS TranslateTime2Size (char *fullDirPath, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
										XI64 *xabsBytesOffset, unsigned long *mofHandle);
static XSTATUS TranslateSize2Packet (unsigned long absSectorOffset, XI64 *xpacketOffset);
static XSTATUS MetaCut (unsigned long mofHandle, XI64 xpacketOffset,XI64 *xtimeOffset);
static XSTATUS MetaDivide (unsigned long mofHandle, char* newRecName, XI64 xpacketOffset,XI64 *xtimeOffset);
static XSTATUS RenameRec (char* recName,char* newRecName);
static XSTATUS CheckMwOTV (int *mwOTV, int ppartno);
static XSTATUS  CheckRecordingEmpty (char *recName, int *recEmpty);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS  XTVMA_CreateRec (char *recName)
{

	XTVFSSTATUS  ret;
	char         fullDirPath[FILENAMESIZE];
	XSTATUS      stat;
	XDEBUG_DEFINE_FUNC(XTVMA_CreateRec);

	XDEBUG_LOW_REPORT_1 (0U,"Started : recName = %s\n",recName);
	/* Translate recording name to directory name */
	stat = GetRecDir (recName, fullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	/* Make the directory */
	ret = XTVFS_MkDir (fullDirPath);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_2 (0U,"XTVFS_MkDir failed, fullDirPath = %s, ret = %d !!!!!\n",fullDirPath,ret);
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_1 (0U,"Finished, recName = %s\n",recName);

	return X_OK;
}
/*===========================================================================*/
XSTATUS  XTVMA_DeleteRec (char *recName)
{

	char         fullDirPath[FILENAMESIZE];
	XSTATUS      stat;
	XTVFSSTATUS  ret;
	XDEBUG_DEFINE_FUNC(XTVMA_DeleteRec);

	XDEBUG_LOW_REPORT_1 (0U,"Started : recName = %s\n",recName);
	/* Translate recording name to directory name */
	stat = GetRecDir (recName, fullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	/* Delete the directory from the disk */
	ret = XTVFS_RmDir (fullDirPath);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_3 (0U,"XTVFS_RmDir failed, recName = %s, fullDirPath = %s, ret = %d !!!!!\n",
			recName,fullDirPath, ret);
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_1 (0U,"Finished, recName = %s\n",recName);

	return X_OK;
}
/*===========================================================================*/
XSTATUS  XTVMA_RenameRec (char *oldRecName, char *newRecName)
{

	XSTATUS      stat;
	XDEBUG_DEFINE_FUNC(XTVMA_RenameRec);

	XDEBUG_LOW_REPORT_2 (0U,"Started : oldrecName = %s, newRecName = %s\n",oldRecName,newRecName);
    /* Rename the recording */
	stat = RenameRec (oldRecName,newRecName);
	if (X_OK != stat) {
		XDEBUG_ERROR_2 (0U,"RenameRec failed, oldRecName = %s, newRecName = %s !!!!!\n",oldRecName,newRecName);
		return stat;
	}
	XDEBUG_LOW_REPORT_1 (0U,"Finished, oldRecName = %s\n",oldRecName);

	return X_OK;
}
/*===========================================================================*/
XSTATUS  XTVMA_IsRecExist (char *recName, int *recExist)
{
	XSTATUS      stat;
	XTVFSSTATUS  ret;
	char         fullDirPath[FILENAMESIZE];
	XDEBUG_DEFINE_FUNC(XTVMA_IsRecExist);

	XDEBUG_LOW_REPORT_1 (0U,"Started : recName = %s\n",recName);
	*recExist = 0;
	/* Translate the recording names to directory name */
	stat = GetRecDir (recName, fullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	/* Check if directory exists */
	ret = XFS_IsDir (fullDirPath, recExist);
	/* Is Entry found ? */
	if (XTVFS_E_NOENT == ret) {
		*recExist=0;
		ret = XTVFS_SUCCEED;
	}
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_2 (0U,"XTVFS_IsDir failed, fullDirPath = %s, ret = %d !!!!!\n",fullDirPath,ret);
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_2 (0U,"Finished, recName = %s, found = %d \n",recName,*recExist);

	return X_OK;
}
/*===========================================================================*/
XSTATUS  XTVMA_GetRecSize (char *recName, XI64 *recSize)
{

	XSTATUS            stat;
	XTVFSSTATUS        ret;
	char               fullDirPath[FILENAMESIZE];
	XDEBUG_DEFINE_FUNC(XTVMA_GetRecSize);

	XDEBUG_LOW_REPORT_1 (0U,"Started : recName = %s\n",recName);

	/* Translate the recording names to directory name */
	stat = GetRecDir (recName, fullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	/* Get Recording size (recording directory size) */
	ret = XTVFS_GetDirSize (fullDirPath,recSize);
	if (XTVFS_SUCCEED != ret) {
		XI64SetLong (recSize,0,0);
		XDEBUG_ERROR_2 (0U,"XTVFS_GetDirSize failed, fullDirPath = %s, ret = %d !!!!!\n",fullDirPath,ret);
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_2 (0U,"Finished, recName = %s, recSize = %s\n",recName, XI64ToChar(recSize));

	return X_OK;
}
/*===========================================================================*/
XSTATUS  XTVMA_GetDrvRecID (char *recName, char *drvRecID)
{

	XSTATUS  stat;
	int      recExist;
	XDEBUG_DEFINE_FUNC(XTVMA_GetDrvRecID);

	XDEBUG_LOW_REPORT_1 (0U,"Started, recName = %s\n",recName);
    /* Check that recording exist */
	stat = XTVMA_IsRecExist(recName,&recExist);
	if ((X_OK != stat) || (!recExist)) {
		XDEBUG_ERROR_1 (0U,"rec (= %s) not found !!!!!\n",recName);
		strcpy (drvRecID,"");
		return X_ERROR;
	}
    /* Get the full path stream file name */
	stat = GetStrFileName (recName, drvRecID, FULL_PATH_NAME);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetStrFileName failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	XDEBUG_LOW_REPORT_2 (0U,"Finished, recName=%s, drvRecID=%s\n",recName,drvRecID);

	return X_OK;
}
/*===========================================================================*/
XSTATUS  XTVMA_GetRecDuration (char *recName, unsigned long *recDuration)
{
	XI64           recDuration64;
	XSTATUS        stat;
	long           high;
	char           fullDirPath[FILENAMESIZE];
	unsigned long  start_time = XtvCurrentTime();
	XDEBUG_DEFINE_FUNC(XTVMA_GetRecDuration);

	
	ARGSUSED_INT(start_time);
	XDEBUG_LOW_REPORT_1 (0U,"Started, recName = %s\n",recName);
	*recDuration = 0;
	/* Translate the recording names to directory name */
	stat = GetRecDir (recName, fullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	stat = MetaSrvGetDuration((META_FILE_DIR)fullDirPath, &recDuration64);
	if(stat != META_SUCCESS){
		XDEBUG_ERROR_2 (0U,"MetaSrvGetDuration failed, fullDirPath = %s, stat = %d !!!!!\n",fullDirPath,stat);
		return X_ERROR;
	}
#endif
	XI64GetLong(&recDuration64, &high, recDuration);
	if (high !=0)
		XDEBUG_WARNING_1 (0U,"Worng conversion from XI64 to unsigned long, high = %ld !!!\n",high);
	XDEBUG_LOW_REPORT_4 (0U,"Finished, recName = %s, recDuration64 = %s, recDuration = %lu, MD action time = %lu\n",
		recName, XI64ToChar(&recDuration64),*recDuration,XtvCurrentTime()-start_time);

	return X_OK;
}
/*===========================================================================*/
XSTATUS  XTVMA_ResetRecTimeBase (char *recName)
{
	XI64           pBaseOffset;
	XSTATUS        stat;
	char           fullDirPath[FILENAMESIZE];
	unsigned long  start_time = XtvCurrentTime();
	XDEBUG_DEFINE_FUNC(XTVMA_ResetRecTimeBase);

	ARGSUSED_INT(start_time);
	XDEBUG_LOW_REPORT_1 (0U,"Started, recName = %s\n",recName);

	/* Translate the recording names to directory name */
	stat = GetRecDir (recName, fullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	stat = MetaSrvResetTimeBase((META_FILE_DIR)fullDirPath, &pBaseOffset);
	if(stat != META_SUCCESS){
		XDEBUG_ERROR_2 (0U,"MetaSrvResetTimeBase failed, fullDirPath = %s, stat = %d !!!!!\n",
			fullDirPath,stat);
		return X_ERROR;
	}
#endif
	XDEBUG_LOW_REPORT_3 (0U,"Finished, recName = %s, pBaseOffset = %s, MD action time = %lu\n",
		recName, XI64ToChar(&pBaseOffset),XtvCurrentTime()-start_time);

	return X_OK;
}
/*===========================================================================*/
XSTATUS XTVMA_CutRec (char* recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
					  unsigned long *actualTimeOffset)
{
	XSTATUS   stat;
	XDEBUG_DEFINE_FUNC(XTVMA_CutRec);

	XDEBUG_LOW_REPORT_3 (0U,"Started, recName = %s, timeOffset = %lu, origin = %d\n",recName, timeOffset, origin);
    /* Cut the recording */
	stat = CutDivideRec (recName, timeOffset, origin, actualTimeOffset,null,CUT);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	XDEBUG_LOW_REPORT_2 (0U,"Finished, recName = %s, actualTimeOffset = %lu\n",	recName,*actualTimeOffset);

	return stat;
}
/*===========================================================================*/
XSTATUS XTVMA_DivideRec (char* recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
						  char* newRecName,unsigned long *actualTimeOffset)
{
	XSTATUS   stat;
	XDEBUG_DEFINE_FUNC(XTVMA_DivideRec);

	XDEBUG_LOW_REPORT_4 (0U,"Started, recName = %s, timeOffset = %lu, origin = %d, newRecName = %s\n",
		recName, timeOffset, origin,newRecName);
	if ((origin == XTVMA_FromEnd) && (timeOffset == 0)) {
		/* Rename the recording */
		XDEBUG_LOW_REPORT_1 (0U,"Use Rename, recName = %s\n",recName);
		stat = RenameRec (recName,newRecName);
		if (X_OK != stat) {
			XDEBUG_ERROR_2 (0U,"Rename failed, recName = %s, newRecName = %s !!!!!\n",recName,newRecName);
			return stat;
		}
		XDEBUG_LOW_REPORT_1 (0U,"Finished, recName = %s\n",recName);
		return X_OK;
	}
	/* Divide the recording */
	stat = CutDivideRec (recName, timeOffset, origin, actualTimeOffset,newRecName,DIVIDE);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	XDEBUG_LOW_REPORT_2 (0U,"Finished, recName = %s, actualTimeOffset = %lu\n",	recName,*actualTimeOffset);

	return stat;
}
/*===========================================================================*/
XSTATUS XTVMA_TruncateRec(char *recName, unsigned long timeOffset, unsigned long *actualTimeOffset)
{

	XSTATUS         stat;
	XTVFSSTATUS     ret;
	char            fileName[FILENAMESIZE];
	char            fullDirPath[FILENAMESIZE];
	unsigned long   absSectorOffset;
	long            high;
	XI64            xpacketOffset,xactualTimeOffset,xabsBytesOffset;
	unsigned long   mofHandle;
	XDEBUG_DEFINE_FUNC(XTVMA_TruncateRec);

	XDEBUG_LOW_REPORT_2 (0U,"Rec Truncate Started, recName = %s, timeOffset = %lu \n", recName, timeOffset);

	*actualTimeOffset = 0;

	/* Get the recording directory */
	stat = GetRecDir (recName, fullDirPath);
	if ( X_OK != stat ) {
		XDEBUG_ERROR_1 (0U,"Rec Truncate: GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	XDEBUG_LOW_REPORT_2 (0U,"Rec Truncate: recName = %s, fullDirPath = %s\n", recName, fullDirPath);

	/* Get the Stream file name */
	stat = GetStrFileName (recName, fileName, FULL_PATH_NAME);
	if (X_OK != stat) {
		XDEBUG_ERROR_2 (0U,"Can't get Stream file name, recName = %s, stat = %d !!!!!\n",recName,stat);
		return  stat;
	}
	XDEBUG_LOW_REPORT_2 (0U,"Rec Truncate: recName = %s, fileName = %s\n", recName, fileName);

    /* Translate offset in time to absolute offset in size */
	stat = TranslateTime2Size (fullDirPath,timeOffset, XTVMA_FromStart,&xabsBytesOffset,&mofHandle);
	if (X_OK != stat) {
		XDEBUG_ERROR_2 (0U,"Rec Truncate: TranslateTime2Size failed, recName = %s, timeOffset = %lu,!!!!!\n",
			recName, timeOffset);
		return  stat;
	}
	XDEBUG_LOW_REPORT_3(0U, "Rec Truncate: recName = %s, timeOffset = %lu, xabsBytesOffset = %s\n", 
		recName, timeOffset, XI64ToChar (&xabsBytesOffset));
	
	/* Align the byte offset to cluster boundary */ 
	XI64ShiftR (&xabsBytesOffset, &xabsBytesOffset, 9);
	XI64GetLong (&xabsBytesOffset, &high, &absSectorOffset);
	XDEBUG_ASSERT (!high);
	absSectorOffset = (absSectorOffset / g_StreamAllocationUnit) * g_StreamAllocationUnit;
	XI64SetLong (&xabsBytesOffset, 0, absSectorOffset);
	XI64ShiftL (&xabsBytesOffset, &xabsBytesOffset, 9);
	XDEBUG_LOW_REPORT_2 (0U,"Rec Truncate: recName = %s, cluster aligned byte offset = %s \n",
		recName, XI64ToChar (&xabsBytesOffset));
	
	/* Calculate the packet number, which correspond to the aligned offset */
	TranslateSize2Packet (absSectorOffset,&xpacketOffset);
	XDEBUG_LOW_REPORT_2 (0U,"Rec Truncate: recName = %s, packetOffset = %s \n", recName, XI64ToChar (&xpacketOffset));

	/* Truncate the stream file */
	ret = XTVFS_Truncate (fileName, &xabsBytesOffset);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_4 (0U,"Rec Truncate: recName = %s, Can't truncate the Stream file %s, in absSectorOffset = %s ret = %d !!!!!\n",
			recName, fileName, XI64ToChar (&xabsBytesOffset), ret);
		MofClose(mofHandle);
		return  X_ERROR;
	}

	/* Truncate the MDI files */
	stat = MofTruncate(fullDirPath, xpacketOffset, &xactualTimeOffset);
	if (X_OK != stat) {
		XDEBUG_ERROR_3 (0U,"Rec Truncate: MetaTruncate failed, recName = %s, fullDirPath = %s, xpacketOffset = %s !!!!!\n",
			recName, fullDirPath, XI64ToChar(&xpacketOffset));
	    MofClose(mofHandle);
		return  stat;
	}

	/* Close the Metadata context */
    MofClose(mofHandle);

	/* Get the actual time offset */
	XI64GetLong (&xactualTimeOffset,&high,actualTimeOffset);
	XDEBUG_ASSERT (!high);

	XDEBUG_LOW_REPORT_2 (0U,"Rec Truncate Finished, recName = %s, actualTimeOffset = %lu\n", recName, *actualTimeOffset);

	return X_OK; 
}
/*===========================================================================*/
XSTATUS  XTVMA_GetRecSafeTime (char *recName, unsigned long *recSafeTime)
{

	XSTATUS        stat = X_OK;
	int            err;
	XI64           lastSafePacket, lastSafeTime;
	XI64           lastSafeByte, lastSafeFsPacket, lastSafeFsTime, lastSafeFsPacketWithinBoundaries;
	XTVFSSTATUS    ret;
	char           fileName[FILENAMESIZE];
	char           fullDirPath[FILENAMESIZE];
	long           high;
	unsigned long  absSectorOffset;
	XDEBUG_DEFINE_FUNC("XTVMA_GetRecSafeTime");

	XDEBUG_LOW_REPORT_1 (0U,"GetSafeTime: Started, recName = %s \n", recName);

	/* Get the directory of the recording */
	stat = GetRecDir (recName, fullDirPath);
	if ( X_OK != stat ) {
		XDEBUG_ERROR_1 (0U,"GetSafeTime: GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}

	/* (1) Call MDI to get last safe packet and time */
	err = MofGetSafeLastTimeAndPacket(fullDirPath, &lastSafePacket, &lastSafeTime);
	if (err) {
		XDEBUG_ERROR_2 (0U,"GetSafeTime: MofGetSafeLastTimeAndPacket failed, fullDirPath = %s, err = %d !!!!!\n",
			fullDirPath, err); 
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_3 (0U,"GetSafeTime: recName = %s, fullDirPath = %s, lastSafePacket = %s ", 
		recName, fullDirPath, XI64ToChar (&lastSafePacket));
	XDEBUG_LOW_REPORT_1 (0U,"lastSafeTime = %s\n", XI64ToChar (&lastSafeTime));

	/* (2) Get the stream file name and call XTVFS to get last safe offset in bytes.
	        Then convert it to packet and time using the MDI */
	stat = GetStrFileName (recName, fileName, FULL_PATH_NAME);
	if (X_OK != stat) {
		XDEBUG_ERROR_2 (0U,"GetSafeTime: Can't get Stream file name, recName = %s, stat = %d !!!!!\n", recName, stat);
		return  stat;
	}
	ret = XTVFS_GetSafeOffset(fileName, &lastSafeByte);
	if ( XTVFS_SUCCEED != ret ) {
		XDEBUG_ERROR_2 (0U,"GetSafeTime: XTVFS_GetSafeOffset failed, fileName = %s, ret = %d !!!!!\n", fileName, stat);
		return  X_ERROR;
	}
	XDEBUG_LOW_REPORT_3 (0U,"GetSafeTime: recName = %s, filename = %s, lastSafeByte = %s\n",
		recName, fileName, XI64ToChar (&lastSafeByte));
	/* Convert to number of packets */
	XI64ShiftR (&lastSafeByte,&lastSafeByte,9);
	XI64GetLong(&lastSafeByte, &high, &absSectorOffset);
	XDEBUG_ASSERT (!high);
	stat = TranslateSize2Packet (absSectorOffset, &lastSafeFsPacket);
	if (X_OK != stat) {
		XDEBUG_ERROR_2 (0U,"GetSafeTime: TranslateSize2Packet failed, recName = %s, stat = %d !!!!!\n", recName, stat);
		return  stat;
	}
	XDEBUG_LOW_REPORT_2 (0U,"GetSafeTime: recName = %s, lastSafeFsPacket = %s\n", 
		recName, XI64ToChar (&lastSafeFsPacket));
	/* and convert to time */
	err = MofConvertPacketToTime(fullDirPath, lastSafeFsPacket, &lastSafeFsTime, &lastSafeFsPacketWithinBoundaries);
	if (err) {
		XDEBUG_ERROR_3 (0U,"GetSafeTime: MofConvertPacketToTime failed, fullDirPath = %s, lastSafeFsPacket = %s, err = %d !!!!!\n",
			fullDirPath, XI64ToChar (&lastSafeFsPacket), err); 
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_2 (0U,"GetSafeTime: recName = %s, lastSafeFsTime = %s\n", 
		recName, XI64ToChar (&lastSafeFsTime));
	
    if ( !XI64Equal(&lastSafeFsPacket, &lastSafeFsPacketWithinBoundaries) ) {
        XDEBUG_WARNING_1(0U, "GetSafeTime: lastSafeFsPacket = %s is probably not within the file boundries, since ...\n",
                       XI64ToChar(&lastSafeFsPacket));
        XDEBUG_WARNING_1(0U,"               ... it is different than lastSafeFsPacketWithinBoundaries = %s !!!\n",
                       XI64ToChar(&lastSafeFsPacketWithinBoundaries));
    }

	/* (3) Take the minimum between time according to MDI and according to XTVFS */
	if ( XI64GE (&lastSafeTime, &lastSafeFsTime) ) {
		XI64Set (&lastSafeTime, &lastSafeFsTime);
	}
	XI64GetLong (&lastSafeTime, &high, recSafeTime);
	XDEBUG_LOW_REPORT_3 (0U,"GetSafeTime: recName = %s, min time: high = %ld, recSafeTime = %lu\n", 
		recName, high, *recSafeTime);
	XDEBUG_ASSERT (!high);

	XDEBUG_LOW_REPORT_2 (0U,"GetSafeTime: Finished, recName = %s, recSafeTime = %lu\n", recName, *recSafeTime);

	return X_OK;
}
/*===========================================================================*/

/*----------------------------- Internal functions --------------------------------*/

/*---------------------------------------------------------------------------*/
static XSTATUS GetRecDir (char *recName, char *fullPath)
/*!<
 \Description: Translates recording name to the root recording directory on the disk.
               Currently it is the same. In the future, it can be changes.
  \Parameters:
	\- recName     : in,  Recording name
	\- fullPath    : out, Recording directory (full path) name.
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetRecDir);
	stringCopyWithSize(fullPath,recName,(int)(FILENAMESIZE/3));
	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS GetStrFileName (char *recName, char *strFileName, int FullName)
/*!<
 \Description: Gets the Stream file name.
  \Parameters:
	\- recName     : in,  Recording name
	\- strFileName : out, Full path Stream file name.
	\- FullName    : in,  if FULL_PATH_NAME : strFileName is full path stream file name
	                      if JUST_NAME      : strFileName is just the stream file name.
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{

	XSTATUS stat;
	int     mwOTV;
	char    *path;
	int     ppartno;
	char    strFileName2[FILENAMESIZE];
	char    justFileName[FILENAMESIZE];
	char    fullPathFileName[FILENAMESIZE];
	XDEBUG_DEFINE_FUNC(GetStrFileName);

	/* Get the recording directory */
	stat = GetRecDir (recName, fullPathFileName);
	if ( X_OK != stat ) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		strcpy (strFileName,"");
		return stat;
	}
	strcpy (strFileName2, fullPathFileName);
	path = pc_parseppart(&ppartno, strFileName2, -1);
	/* Check if MW is OTV */
	stat = CheckMwOTV (&mwOTV, ppartno);
	if ( X_OK != stat ) {
		XDEBUG_ERROR_0 (0U,"CheckMwOTV failed !!!!!\n");
		strcpy (strFileName,"");
		return stat;
	}
	if (OTV_MW == mwOTV) {
		/* Open TV MW, the stream file name = directory name */
		/* Check if the directory path is started with \. If not, add it to the name - for later use */
		if (path[0] == '\\')
			strcpy (justFileName,path);
		else {
			strcpy (justFileName,"\\");
			strcat (justFileName,path);
		}
		strcat (justFileName, ".str");
		/* Check if need full path name or just the stream file name */
		if (FullName == FULL_PATH_NAME) {
			/* Return the full path name */
			strcat (fullPathFileName,justFileName);
			strcpy (strFileName,fullPathFileName);
			XDEBUG_LOW_REPORT_1 (0U,"Finished, MW is OTV, Full Path name, strFileName = %s\n",strFileName);
		}
		else {
			/* Return just the file name */
			strcpy (strFileName,&justFileName[1]);
			XDEBUG_LOW_REPORT_1 (0U,"Finished, MW is OTV, Just name, strFileName = %s\n",strFileName);
		}
	}
	else {
		/* Non OTV MW */
		/* Check if need full path name or just the stream file name */
		if (FullName == FULL_PATH_NAME) {
			/* Return the full path name */
			strcat (fullPathFileName,"\\stream.str");
			strcpy (strFileName,fullPathFileName);
			XDEBUG_LOW_REPORT_1 (0U,"Finished, MW is not OTV, Full Path name, strFileName = %s\n",strFileName);
		}
		else {
			/* Return just the file name */
			strcpy (strFileName,"stream.str");
			XDEBUG_LOW_REPORT_1 (0U,"Finished, MW is not OTV, Just name, strFileName = %s\n",strFileName);
		}
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
static XSTATUS CutDivideRec (char *recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
							 unsigned long *actualTimeOffset,char *newRecName,int CutDivide)
/*!<
 \Description: Perform the cut & divide actions on the media (both XTVFS & XTV Metadata).
  \Parameters:
	\- recName          : in,  Recording name
	\- timeOffset       : in,  Time offset (related to the origin) to cut the file, in milliseconds.
	\- origin           : in,  Offset relative to start of the file, or to the end of the file.
	\- actualTimeOffset : out, The actual cut point in time related to the beginning of the file, in mSec.
	\- newRecName       : in,  For Divide : New recording name (full path of directories)
	                           For Cut    : null.
	\- CutDivide        : in,  For Divide : DIVIDE.
	                           For Cut    : CUT

  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{

	XTVFSSTATUS     ret;
	XSTATUS         stat;
	char            fileName[FILENAMESIZE];
	char            newFileName[FILENAMESIZE];
	char            fullDirPath[FILENAMESIZE];
	xtvfsFile 		handle;
	unsigned long   absSectorOffset,relSectorOffset,minSectorOffset,maxSectorOffset;
	long            high;
	XI64            xminOffset,xpacketOffset,xactualTimeOffset,xabsBytesOffset,xtmp;
	unsigned long   mofHandle;
	int			    recExist, recEmpty;
	XDEBUG_DEFINE_FUNC(CutDivideRec);

	XDEBUG_LOW_REPORT_1 (0U,"Started, recName = %s\n",recName);
	*actualTimeOffset = 0;
	/* Get the Stream file name */
	stat = GetStrFileName (recName, fileName, FULL_PATH_NAME);
	if (X_OK != stat) {
		XDEBUG_ERROR_2 (0U,"Can't get Stream file name, recName = %s, stat = %d !!!!!\n",recName,stat);
		return  stat;
	}
    /* Open the Stream file in looping mode */
	ret = XTVFS_Open(fileName, XFS_MODE_RDWR + XFS_MODE_VFS + XFS_MODE_LOOPING, 0,&handle);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_2 (0U,"Can't open the Stream file %s, ret = %d !!!!!\n",fileName,ret);
		return  X_ERROR;
	}
    /* Translate offset in time to absolute offset in size */
	/* Get the recording directory */
	stat = GetRecDir (recName, fullDirPath);
	if ( X_OK != stat ) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
		return stat;
	}
	stat = TranslateTime2Size (fullDirPath,timeOffset,origin,&xabsBytesOffset,&mofHandle);
	if (X_OK != stat) {
		XDEBUG_ERROR_3 (0U,"TranslateTime2Size failed, recName = %s, timeOffset = %lu,origin = %d !!!!!\n",
			recName, timeOffset,origin);
		XTVFS_Close(handle);
		return  stat;
	}
	/* Calculate the offset in sectors (aligned to start of the cluster) */
	XI64Set (&xtmp,&xabsBytesOffset);
	XI64ShiftR(&xtmp,&xtmp,9);
	XI64GetLong (&xtmp,&high,&absSectorOffset);
	absSectorOffset = (absSectorOffset / g_StreamAllocationUnit) * g_StreamAllocationUnit;
	/* Validate that the abs offset is equal or bigger than the min offset */
	/* Get min offset of the file */
	ret = XTVFS_GetMinOffset(handle, &xminOffset);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_3 (0U,"Can't get file min offset, recName %s, handle = %d, ret = %d !!!!!\n",
			recName, handle, ret);
	    MofClose(mofHandle);
		XTVFS_Close (handle);
		return X_ERROR;
	}
	XI64ShiftR (&xminOffset,&xminOffset,9);
	XI64GetLong(&xminOffset, &high, &minSectorOffset);
	minSectorOffset = (minSectorOffset / g_StreamAllocationUnit) * g_StreamAllocationUnit;
	/* Validate that abs offset is not smaller than minimum offset */
	if (absSectorOffset < minSectorOffset) {
		XDEBUG_ERROR_2 (0U,"absSectorOffset (=%lu) < minSectorOffset (=%lu) !!!!!\n",absSectorOffset, minSectorOffset);
	    MofClose(mofHandle);
		XTVFS_Close (handle);
		return X_ERROR;
	}
	/* Calculate relative offset */
	relSectorOffset = absSectorOffset - minSectorOffset;
	/*
		if Divide:
			need to check if relSectorOffset is after all fptrs
			if (relSectorOffset > (offset_block - pfile->fptr_range))
		1. relSectorOffset = (offset_block - pfile->fptr_range)
		2. absSectorOffset = relSectorOffset + minSectorOffset
	*/
	
	ret = XTVFS_GetMaxBlocksToRemove (handle, &maxSectorOffset);
	
	if ((XTVFS_SUCCEED == ret) && 
		(relSectorOffset > maxSectorOffset))
	{
			relSectorOffset = maxSectorOffset;
			absSectorOffset = relSectorOffset + minSectorOffset;
			XDEBUG_LOW_REPORT_4 (0U,"CutDivideRec (fileName=%s,handle=%d): Overwriting relSectorOffset %lu with maxSectorOffset %lu \n",
					         fileName,
							 handle,
							 relSectorOffset,
							 maxSectorOffset);
	}
	else if (XTVFS_SUCCEED != ret)
	{
			XDEBUG_ERROR_4 (0U,"CutDivideRec (fileName=%s,handle=%d,relSectorOffset=%lu): XTVFS_GetMaxBlocksToRemove"
						   "failed,Can't check or overwrite relSectorOffset ret = %d \n",
						    fileName,
							handle,
							relSectorOffset,
							ret);
	}
			
	/* Calculate the packet number, which correspond to the aligned offset */
	TranslateSize2Packet (absSectorOffset,&xpacketOffset);

	switch (CutDivide) {
	case CUT :
		/* Cut the stream file */
		ret = XTVFS_CutFromHead(handle, absSectorOffset);
		if (XTVFS_SUCCEED != ret) {
			XDEBUG_ERROR_4 (0U,"Can't cut the Stream file %s (handle=%d), in absSectorOffset = %lu, ret = %d !!!!!\n",
				fileName,handle,absSectorOffset,ret);
		    MofClose(mofHandle);
			XTVFS_Close(handle);
			return  X_ERROR;
		}
		/* Cut the meta data files */
		stat = MetaCut (mofHandle, xpacketOffset, &xactualTimeOffset);
		if (X_OK != stat) {
			XDEBUG_ERROR_2 (0U,"MetaCut failed, mofHandle = %lu, xpacketOffset = %s !!!!!\n",mofHandle, XI64ToChar(&xpacketOffset));
		    MofClose(mofHandle);
			XTVFS_Close(handle);
			return  stat;
		}
		break;
	case DIVIDE :
		/* Check if a recording named newRecName is already exists on the disk */
		stat = XTVMA_IsRecExist (newRecName, &recExist);
		if (X_OK != stat) {
			XDEBUG_ERROR_2 (0U,"XTVMA_IsRecExist failed, newRecName = %s, stat = %d !!!!!\n",newRecName, stat);
		    MofClose(mofHandle);
			XTVFS_Close(handle);
			return  stat;
		} 
		if (recExist) {
			/* Recording already exist. Validate that it is empty */
			stat = CheckRecordingEmpty (newRecName, &recEmpty);
			if ( (X_OK != stat) || !recEmpty ) {
				XDEBUG_ERROR_3 (0U,"CheckRecordingEmpty failed or recording not empty, newRecName = %s, stat = %d, recEmpty = %d !!!!!\n",
					newRecName, stat, recEmpty);
				MofClose(mofHandle);
				XTVFS_Close(handle);
				return  X_ERROR;
			}
		}
		else {
			/* Recording does not exist. Create it */
			stat = XTVMA_CreateRec (newRecName);
			if (X_OK != stat) {
				XDEBUG_ERROR_2 (0U,"XTVMA_CreateRec failed, newRecName = %s, stat = %d !!!!!\n",newRecName, stat);
				MofClose(mofHandle);
				XTVFS_Close(handle);
				return  stat;
			} 
		}
		/* Get the stream file name */
		stat = GetStrFileName (newRecName, newFileName, FULL_PATH_NAME);
		if (X_OK != stat) {
			XDEBUG_ERROR_2 (0U,"Can't get new Stream file name, newRecName = %s, stat = %d !!!!!\n",newRecName,stat);
		    MofClose(mofHandle);
			XTVFS_Close(handle);
			return  stat;
		}
		/* Divide the stream file */
		ret = XTVFS_FileDivide(handle, relSectorOffset, newFileName);
		if (XTVFS_SUCCEED != ret) {
			XDEBUG_ERROR_4 (0U,"Can't divide the Stream file %s (handle=%d), in relSectorOffset = %lu, ret = %d !!!!!\n",
				fileName,handle,relSectorOffset,ret);
		    MofClose(mofHandle);
			XTVFS_Close(handle);
			return  X_ERROR;
		}
		/* Divide the metadata files */
		stat = MetaDivide (mofHandle,newRecName,xpacketOffset,&xactualTimeOffset);
		if (X_OK != stat) {
			XDEBUG_ERROR_2 (0U,"MetaDivide failed, mofHandle = %lu, xpacketOffset = %s !!!!!\n",
				mofHandle, XI64ToChar(&xpacketOffset));
		    MofClose(mofHandle);
			XTVFS_Close(handle);
			return  stat;
		}
		break;
	default :
		XDEBUG_ERROR_0 (0U,"Not cut or divide error !!!!!\n");
		MofClose(mofHandle);
		XTVFS_Close(handle);
		return X_ERROR;
	}
	/* Close the Stream file & Metadat */
    MofClose(mofHandle);
	ret = XTVFS_Close(handle);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_3 (0U,"Can't close the Stream file %s, handle=%d, ret = %d !!!!!\n",
			fileName,handle,ret);
		return  X_ERROR;
	}
	/* Get the actual time offset */
	XI64GetLong (&xactualTimeOffset,&high,actualTimeOffset);
	/* Exit */
	XDEBUG_LOW_REPORT_2 (0U,"Finished : recName = %s, actualTimeOffset = %lu \n",recName, *actualTimeOffset);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS  CheckRecordingEmpty (char *recName, int *recEmpty)
/*!<
 \Description: Validate that the recording is empty (no files exist). 
  \Parameters:
	\- recName  : in,  Recording name. 
	\- recEmpty : out, 0 if not empty, other if empty.
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS       xstat;
	xtvfsStatusObject statobj;
	char              pattern[FILENAMESIZE];
	XDEBUG_DEFINE_FUNC("CheckRecordingEmpty");

	XDEBUG_LOW_REPORT_1 (0U,"Started : recName = %s\n",recName);
	strcpy (pattern, recName);
	strcat (pattern, "\\*");
	*recEmpty = 0;

	xstat = XTVFS_GFirst (&statobj,pattern);
	if (XTVFS_SUCCEED != xstat) {
		XDEBUG_ERROR_3 (0U,"XTVFS_GFirst failed, recName = %s, pattern = %s, xstat = %d !!!!!\n",
			recName, pattern, xstat);
		return X_ERROR;
	}
	/* Validate that the only items in the directory is the dot and dotdot */
    while (XTVFS_SUCCEED == xstat) {
		if ( strcmp((char *)&statobj.filename, ".") && strcmp((char *)&statobj.filename, "..") ) {
			/* The Directory is not empty */
			XDEBUG_LOW_REPORT_1 (0U,"Finished : recName = %s is not empty\n",recName);
			*recEmpty = 0;
			XTVFS_GDone (&statobj);
			return X_OK;
		}
		xstat = XTVFS_GNext (&statobj);		
	}
	XTVFS_GDone (&statobj);
	/* Recording is empty */
	*recEmpty = 1;

	XDEBUG_LOW_REPORT_2 (0U,"Finished : recName = %s, recEmpty = %d\n",recName, *recEmpty);
	return X_OK; 
}
/*---------------------------------------------------------------------------*/
static XSTATUS TranslateTime2Size (char *fullDirPath, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
										XI64 *xabsBytesOffset, unsigned long *mofHandle)
/*!<
 \Description: Translates time offset to size offset
  \Parameters:
	\- fullDirPath     : in,  Full path of recording directory
	\- timeOffset      : in,  Time offset (related to the origin) to cut the file, in milliseconds.
	\- origin          : in,  Offset relative to start of the file, or to the end of the file.
	\- xabsSectorOffset: out, Absolute offset from the begining of the file in bytes.
	\- mofHandle       : out, Metadata handle.

  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{

	XI64           xtimeOffset,xbytesOffset,xpacketOffset;
	int            err;
	int            fromStart;
	unsigned long  start_time = XtvCurrentTime();
	XDEBUG_DEFINE_FUNC(TranslateTime2Size);


	ARGSUSED_INT(start_time);
	XDEBUG_LOW_REPORT_3 (0U,"Started : fullDirPath = %s, timeOffset = %lu, origin = %d\n",fullDirPath, timeOffset,origin);
	XI64SetLong (xabsBytesOffset,0,0);
    /* Convert the time offset to XI64 type */
	XI64SetLong(&xtimeOffset,0,timeOffset);

	/* Open Metadata server for cut/divide and translate offset in time to offset in packets */
	switch (origin) {
	case XTVMA_FromStart :
		fromStart = 1;
		break;
	case XTVMA_FromEnd :
		fromStart = 0;
		break;
	default :
		XDEBUG_ERROR_1 (0U,"Unknown origin, %d !!!!!\n",origin);
		return X_ERROR;
	}

	err = MofOffsetTranslate(fullDirPath,xtimeOffset,fromStart,&xpacketOffset,mofHandle);
	if(err) {
		XDEBUG_ERROR_4 (0U,"MofOffsetTranslate failed, fullDirPath=%s, xtimeOffset=%s,fromStart=%d, err=%d !!!!!\n ",
			fullDirPath,XI64ToChar(&xtimeOffset),fromStart,err);
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_3 (0U,"MofOffsetTranslate: xpacketOffset=%s, mofHandle=%lu, translate time=%lu \n",
				XI64ToChar(&xpacketOffset),*mofHandle,XtvCurrentTime()-start_time);
	/* Translate offset in packets to offset in bytes */
	/* Get packet size (in bytes) */
	XI64SetLong(&xbytesOffset,0,g_XTVFS_PacketSize);
	/* Multiple packet size by the number of packets */
	XI64Mul(&xbytesOffset,&xbytesOffset,&xpacketOffset);
	XI64Set (xabsBytesOffset, &xbytesOffset);
	XDEBUG_LOW_REPORT_2 (0U,"Finished : fullDirPath = %s, xabsBytesOffset = %s\n",fullDirPath,XI64ToChar(xabsBytesOffset));

	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS TranslateSize2Packet (unsigned long absSectorOffset, XI64 *xpacketOffset)
/*!<
 \Description: Translate offset in sectors to offset in packets.
  \Parameters:
	\- absSectorOffset : in,  Offset in sectors.
	\- xpacketOffset   : out, Meta data packet offset.
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XI64 xabsOffsetBytes;
	XI64 xpacketSize;
	XDEBUG_DEFINE_FUNC(TranslateSize2Packet);

	/* Calculate the offset (aligned to start of the cluster ) in bytes */
	XI64SetLong (&xabsOffsetBytes,0,absSectorOffset);
	XI64ShiftL (&xabsOffsetBytes,&xabsOffsetBytes,9);
    /* Get the size of one packet */
	XI64SetLong (&xpacketSize,0,g_XTVFS_PacketSize);
	XI64Div (xpacketOffset,&xabsOffsetBytes,&xpacketSize);
	XDEBUG_LOW_REPORT_2 (0U,"absSectorOffset = %lu, xpacketOffset = %s \n",absSectorOffset,XI64ToChar(xpacketOffset));

	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS  MetaCut (unsigned long mofHandle, XI64 xpacketOffset,XI64 *xtimeOffset)
/*!<
 \Description: Cuts the metadata.
  \Parameters:
	\- mofHandle     : in,  Metadata handle.
	\- xpacketOffset : in,  Meta data packet offset.
	\- xtimeOffset   : out, Actual cut time (in mSec).
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{

	int err;
	unsigned long		start_time = XtvCurrentTime();
	XDEBUG_DEFINE_FUNC(MetaCut);

	ARGSUSED_INT(start_time);
	/* Cut the metadata files */
	err = MofCut(mofHandle, xpacketOffset, xtimeOffset);
	if(err) {
		XDEBUG_ERROR_3 (0U,"MofCut failed, mofHandle = %lu, xpacketOffset=%s, err = %d !!!!!\n",
			mofHandle,XI64ToChar(&xpacketOffset),err);
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_4 (0U,"MofCut : mofHandle = %lu, xpacketOffset=%s, xtimeOffset = %s, elapsed time=%lu \n",
				mofHandle,XI64ToChar(&xpacketOffset),XI64ToChar1(xtimeOffset),XtvCurrentTime()-start_time);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS  MetaDivide (unsigned long mofHandle, char* newRecName, XI64 xpacketOffset,XI64 *xtimeOffset)
/*!<
 \Description: Cuts the metadata.
  \Parameters:
	\- mofHandle     : in,  Metadata handle.
	\- newRecName    : in,  New recording name (full path of directories)
	\- xpacketOffset : in,  Meta data packet offset.
	\- xtimeOffset   : out, Actual cut time (in mSec).
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	int err;
	unsigned long		start_time = XtvCurrentTime();
	XDEBUG_DEFINE_FUNC("MetaDivide");

	ARGSUSED_INT(start_time);
	/* Divide the metadata files */
	err = MofDivide(mofHandle, xpacketOffset,newRecName,xtimeOffset);
	if(err) {
		XDEBUG_LOW_REPORT_4 (0U,"MofDivide failed, mofHandle = %lu, xpacketOffset=%s, newRecName = %s, err = %d !!!!!\n",
			mofHandle,XI64ToChar(&xpacketOffset),newRecName,err);
		return X_ERROR;
	}
	XDEBUG_LOW_REPORT_4 (0U,"MofDivide : mofHandle = %lu, xpacketOffset=%s, xtimeOffset = %s, elapsed time=%lu \n",
				mofHandle,XI64ToChar(&xpacketOffset),XI64ToChar1(xtimeOffset),XtvCurrentTime()-start_time);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS  RenameRec (char* oldRecName,char* newRecName)
/*!<
 \Description: Renames the recodring.
  \Parameters:
	\- oldRecName  : in, Recording name
	\- newRecName  : in, New recording name
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS  ret;
	XSTATUS      stat;
	char         oldFileName[FILENAMESIZE];
	char         newFileName[FILENAMESIZE];
	char         oldFullDirPath[FILENAMESIZE];
	char         newFullDirPath[FILENAMESIZE];
	char         justFileNameOld[FILENAMESIZE];
	char         justFileNameNew[FILENAMESIZE];
	XDEBUG_DEFINE_FUNC(RenameRec);

	XDEBUG_LOW_REPORT_2 (0U,"Started , oldRecName = %s, newRecName = %s\n",oldRecName,newRecName);
	/* Translate the recording names to directory name */
	stat = GetRecDir (oldRecName, oldFullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, oldRecName = %s !!!!!\n",oldRecName);
		return stat;
	}
	stat = GetRecDir (newRecName, newFullDirPath);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"GetRecDir failed, newRecName = %s !!!!!\n",newRecName);
		return stat;
	}
	/* Delete the new directory, if exist */
	ret = XTVFS_RmDir(newFullDirPath);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_2 (0U,"Delete new directory failed, newFullDirPath = %s, ret = %d !!!!!\n",
			newFullDirPath,ret);
		return X_ERROR;
	}
	/* Rename the directory name */
	ret = XTVFS_Rename(oldFullDirPath,newFullDirPath);
	if (XTVFS_SUCCEED != ret) {
		XDEBUG_ERROR_3 (0U,"Rename directory name failed,oldFullDirPath = %s, newFullDirPath = %s, ret = %d !!!!!\n",
			oldFullDirPath,newFullDirPath,ret);
		return X_ERROR;
	}
	/* Change the name of the Stream file, remember that the directory name is already changed, so
	   we need to get the old & new stream file name with the new path */
	/* Get just the stream file names */
    stat = GetStrFileName (oldRecName, justFileNameOld, JUST_NAME);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"Can't get the stream file name, oldRecName = %s !!!!!\n",oldRecName);
		return stat;
	}
    stat = GetStrFileName (newRecName, justFileNameNew, JUST_NAME);
	if (X_OK != stat) {
		XDEBUG_ERROR_1 (0U,"Can't get the new stream file name, newRecName = %s !!!!!\n",newRecName);
		return stat;
	}
	if ( strcmp (justFileNameOld,justFileNameNew) && 
		(((strlen(newFullDirPath) + strlen(justFileNameOld) + 2) > FILENAMESIZE) || 
			((strlen(newFullDirPath) + strlen(justFileNameNew) + 2) > FILENAMESIZE))){
		return X_ERROR;
	}
	/* Is the old & new names are different ? */
	if (strcmp (justFileNameOld,justFileNameNew)) {
		/* Yes, get the full path of the names and rename the file */
		/* Full path of old name */
		strcpy (oldFileName, newFullDirPath);
		strcat (oldFileName,"\\");
		strcat(oldFileName,justFileNameOld);
		/* Full path of new name */
		strcpy (newFileName, newFullDirPath);
		strcat (newFileName, "\\");
		strcat(newFileName,justFileNameNew);
		/* Rename the file */
		ret = XTVFS_Rename(oldFileName, newFileName);
		if (XTVFS_SUCCEED != ret) {
			XDEBUG_ERROR_3 (0U,"Rename stream file name failed,oldFileName = %s, newFileName = %s, ret = %d !!!!!\n",
				oldFileName,newFileName,ret);
			return X_ERROR;
		}
	}
	XDEBUG_LOW_REPORT_1 (0U,"Finished, oldRecName = %s \n",oldRecName);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS  CheckMwOTV (int *mwOTV, int ppartno)
/*!<
 \Description: Checks if MW is OTV or not.
               The identification is done by looking for the OTVERT.MAP file.
  \Parameters:
	\- mwOTV : out, MW identification (OTV_MW or NON_OTV_MW).
	\- ppartno : in, the partition number - to get device letter.
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	static int 		known_mw = 0;
	char			otv_file[] = "A:\\OTVERT.MAP";
	XTVFSSTATUS     ret;
	xtvfsFile       handle;
    PHPARTITION		*phpart = 0; 
	XDEBUG_DEFINE_FUNC(CheckMwOTV);

	XDEBUG_LOW_REPORT_0 (0U,"Started \n");
	if (known_mw) {
		*mwOTV = known_mw;
		XDEBUG_LOW_REPORT_1 (0U,"Finished, MW is %d\n",*mwOTV);
		return X_OK;
	}
	*mwOTV = 0;
	phpart = pc_getpprt(ppartno,FALSE);
	if (phpart == NULL){
		return X_ERROR;
	}
	/* Try to open the OTV map file */
	otv_file[0] = phpart->ppart_letter[0]; /* set device letter */
	ret = XFS_Open(otv_file,XFS_MODE_RD_ONLY+XFS_MODE_DFS,0,&handle);
	if (XTVFS_SUCCEED == ret) {
		/* Succeed, OTV MW */
		known_mw = OTV_MW;
		XTVFS_Close (handle);
	}
	else if (XTVFS_E_NOENT == ret)
		/* File not exist, not OTV MW */
		known_mw = NON_OTV_MW;
	else  {
		XDEBUG_ERROR_1 (0U,"XFS_Open(OTVERT.MAP) failed, ret = %d !!!!!\n",ret);
		return X_ERROR;
	}
	*mwOTV = known_mw;
	XDEBUG_LOW_REPORT_1 (0U,"Finished, MW is %d\n",*mwOTV);

	return X_OK;
}



