/******************************************************************************
 *
 * meta_xdt.c -- Meta XDAT source file
 *
 * This file contains utility functions used by XDAT component in order
 * to check the reliability of Meta Data files .
 *
 * Copyright (C) 2006 NDS.  All rights reserved.
 *
 *	last modified by Guy Benjamin Halfon
 *					 $Date: 22-05-06 18:17 $
 *					 $Revision: 1 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"meta_xdt.c"
#define FILE_VERSION		"$Revision: 1 $"

#include <stdarg.h>
#include <string.h>
#include <stdio.h>		/* to call data formatting functions */


#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "porting.h"

#include "meta_def.h"
#include "meta_srv.h"
#include "meta_utl.h"
#include "meta_fil.h"
#include "meta_man.h"
#include "meta_rpl.h"
#include "meta_xdi.h"
#include "meta_xdt.h"
#include "meta_xdt.h"
#include "meta_sup.h"
#include "meta_var.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_ver.h"
#include "meta_rpi.h"
#include "meta_sri.h"
#include "xdat.h"



// MD fundamental
#define MAX_PATH                        200     /* Maximum path length. Change if you like */
#define MD_FILE_TYPES_NUM               7

#define MAX_GAP_BETWEEN_INDEX_ENTRIES	3500  /* The maximum GAP between 2 index entry - to cover 
												 the streams that GOP size can reach 3 seconds */

#define MIN_KP_LENGTH					2000 /* 2000 milliseconds */
#define MAX_KP_LENGTH					40000 /* 40000 milliseconds */

/******************** TYPE DEFINITIONS ****************************************/

typedef char				DIR_PATH[MAX_PATH];

typedef enum _META_FILE_TYPES
{
	IND_FILE_XMI = 0,
	IND_FILE_XMJ,
	VAL_FILE_XMV,
	VAL_FILE_XMW,
	ASGN_FILE_XMA,
	ASGN_FILE_XMB,
	DESC_FILE_XMD,
	STREAM_FILE
} META_FILE_TYPES;

/* XDAT session information */
typedef struct
{
	char				dirPathName[MAX_PATH]; /* Directory to run the tests */
	META_XDAT_HANDLE	xdatHandle;            /* XDAT handle */
	META_CONTEXT		masterContextHandle;   /* Master context handle */
	META_CONTEXT		playConHandle;         /* play context handle */
	int					startPlayContext;
}xdatOpenSession;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/




static META_XDAT_STATUS getFileLen(DIR_PATH			fileSpec,
								   META_FILE_OFF	*pFileLength);

static META_XDAT_STATUS	getDirNameByXdatHandle(META_XDAT_HANDLE		handle, 
											   char				  **pDirPathName);

static META_XDAT_STATUS	getPlayConHandleByXdatHandle(META_XDAT_HANDLE	handle, 
													 META_CONTEXT	   *pPlayConHandle);

static META_XDAT_STATUS	getMasterConHandleByXdatHandle(META_XDAT_HANDLE	handle, 
												       META_CONTEXT	   *pMasterConHandle);

static META_XDAT_STATUS GetCAGroupsHandles(META_CONTEXT		playConHandle, 
										   META_GROUP	   *pEsPolGroup, 
										   META_GROUP	   *pPecmGroup);

/******************** MODULE-LEVEL DATA ***************************************/



static const char	   *mdFileName			=	"\\meta_man";


static const char	   *mdiFileExtensions[]	= { ".xmi",
												".xmj",
												".xmv",
												".xmw",
												".xma",
												".xmb",
												".xmd",
												".str"};
/* XDAT open session info */
static xdatOpenSession	xdatSession;

/* Next XDAT handle to be allocated */
static XULONG			nextXdatHandle = 1;

static void			   *xdatSem;

/* Rivki - Export the open/close functions to meta_sup.c */
/* Rivki - should I change the - XDATMETA_MdiFilesExistenceCheck ? */
/* Rivki - There are functions that will need to be changed when TFS and garbage collection */
/* Rivki - add support to c2s */




/*===========================================================================*/
META_STATUS MetaXdatInit(void)
{
	int	osStatus;

	xdatSession.xdatHandle			= INVALID_META_XDAT_HANDLE;
	xdatSession.masterContextHandle	= META_NULL_HANDLE;
	xdatSession.playConHandle		= META_NULL_HANDLE;
	memset(xdatSession.dirPathName, 0, MAX_PATH);

	osStatus = NDS_OS_CreateSemaphore(&xdatSem, 1);

	if (osStatus != NDS_OS_STATUS_OK)
	{
		return META_FAILURE;
	}
	else
	{
		return META_SUCCESS;
	}

}


/*===========================================================================*/
META_XDAT_STATUS MetaXdatOpenEventSession(char			   *pDirPathName, 
										  META_XDAT_HANDLE *pHandle)
{

	int							osStatus;
	META_XDAT_STATUS			status;
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	META_CONTEXT_OFF			contextOff;
	META_URL					src_url;
	META_URL					dest_url;
	Nboolean					b_dir;
	XTVFSSTATUS					XTVFS_stat;


	status = META_XDAT_SUCCESS;

	*pHandle = INVALID_META_XDAT_HANDLE;


	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	
	if ((status == META_XDAT_SUCCESS) && (xdatSession.xdatHandle != INVALID_META_XDAT_HANDLE))
	{

		status = META_XDAT_SESSION_ALREADY_OPEN;
	}

	if (status == META_XDAT_SUCCESS)
	{

		/* If this is not directory - we can not check the MDI files */
		XTVFS_stat = XTVFS_IsDir((char*)pDirPathName, &b_dir);

		if (!((XTVFS_stat == XTVFS_SUCCEED) && (b_dir == XTRUE)))
		{
			status = META_XDAT_INVALID_DIR_NAME;
		}
	}


	if (status == META_XDAT_SUCCESS)
	{
	
		xdatSession.xdatHandle = nextXdatHandle;
		if (nextXdatHandle == 0xFFFFFFFF)
		{
			nextXdatHandle = 1;
		}
		else
		{	
			nextXdatHandle++;
		}


		strcpy(xdatSession.dirPathName, pDirPathName);

		/* Todo - in the next version - always open new minimal buffer (after changing the meta_sup to get new parameter */

		/*
		  Get the Context Handle, opening a minimal Context for Playback for data if a
		  Context isn't already open for this recording.
		 */
		xdatSession.startPlayContext = ((metaStatus = MetaFilesGetMasterContext(((META_FILE_DIR)(xdatSession.dirPathName)), &(xdatSession.masterContextHandle))) != META_SUCCESS);
		if (xdatSession.startPlayContext)
		{
#ifdef META_BUILD_HN 
			sprintf(src_url, "file://%s", (char *) xdatSession.dirPathName);
#else
			sprintf(src_url, "%s", (char *) xdatSession.dirPathName);
#endif

			strcpy(dest_url, "localhost");

			/* Xconnection is NULL */

			metaStatus = MetaSupStartPlayback(NULL, 
											  (META_FILE_DIR)&src_url, 
											  dest_url, 
											  NULL, 
											  NULL, 
											  XFALSE,
											  &(xdatSession.playConHandle));

			if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaFilesGetMasterContext(((META_FILE_DIR)(xdatSession.dirPathName)), &(xdatSession.masterContextHandle));
			}

		}
		else
		{
			if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) == META_SUCCESS)
			{
				/*** START of Critical Section ***/

				/*
				  The Master Context is allocated so there must be a play context, either
				  a real play context or the play context of the master context.
				*/
				contextOff = 0;
				metaStatus = MetaUtlGetNextPlayContext(xdatSession.masterContextHandle, &contextOff, &(xdatSession.playConHandle));
		
				MetaPlayAttach(xdatSession.playConHandle);

				/*** END of Critical Section ***/
				if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
				{
					if (metaStatus == META_SUCCESS)
					{
						metaStatus = tempStatus;
					}
				}

			}
		}

		if (metaStatus == META_SUCCESS)
		{
			status = META_XDAT_SUCCESS;
		}
		else
		{
			status = META_XDAT_CAN_NOT_OPEN_SESSION;
		}
	}

	if (status != META_XDAT_SUCCESS)
	{

		xdatSession.xdatHandle = INVALID_META_XDAT_HANDLE;

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_OPEN_EVENT_SESSION,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d handle = %d",
	                    status, *pHandle);

		META_PRINT_1  (META_MESSAGE_ERROR, "MetaXdatOpenEventSession failed on error  - %d, invalid handle", status);


	}
	else
	{

		*pHandle = xdatSession.xdatHandle;

		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_OPEN_EVENT_SESSION,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", *pHandle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatOpenEventSession succeeded, handle = %d", xdatSession.xdatHandle);

	}	


	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}


	return status;
}


/*===========================================================================*/
META_XDAT_STATUS MetaXdatCloseEventSession(META_XDAT_HANDLE handle)
{

	int							osStatus;
	META_XDAT_STATUS			status;
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;


	status = META_XDAT_SUCCESS;
	metaStatus = META_SUCCESS;

	
	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	
	if ((status == META_XDAT_SUCCESS) && (xdatSession.xdatHandle != handle))
	{
		status = META_XDAT_INVALID_HANDLE;
	}


	if (status == META_XDAT_SUCCESS)
	{

		/*
		  Close the Context, if we opened it.
		 */

		if (xdatSession.startPlayContext)
		{
			if ((tempStatus = MetaSupStopPlayback(xdatSession.playConHandle)) != META_SUCCESS)
			{
				if (metaStatus == META_SUCCESS)
				{
					metaStatus = tempStatus;
				}
			}
		}
		else
		{
			tempStatus = MetaPlayDetach	(xdatSession.playConHandle);
		}

		if (tempStatus != META_SUCCESS)
		{
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = tempStatus;
			}
		}


		if (metaStatus == META_SUCCESS)
		{
			status = META_XDAT_SUCCESS;
		}
		else
		{
			status = META_XDAT_CAN_NOT_CLOSE_SESSION;
		}
	}

	if (status != META_XDAT_SUCCESS)
	{

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_CLOSE_EVENT_SESSION,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d handle = %d",
	                    status, handle);

		META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatCloseEventSession failed on error  - %dm handle = %d", status, handle);
	}
	else
	{
		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_CLOSE_EVENT_SESSION,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", handle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatCloseEventSession succeeded, handle = %d", handle);

		/* Close the handle for this session */
		xdatSession.xdatHandle			= INVALID_META_XDAT_HANDLE;
		xdatSession.masterContextHandle	= META_NULL_HANDLE;
		xdatSession.playConHandle		= META_NULL_HANDLE;
		memset(xdatSession.dirPathName, 0, MAX_PATH);

	}	
	
	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}

	return status;
}




/*===========================================================================*/
META_XDAT_STATUS  MetaXdatMdiFilesExistenceCheck(META_XDAT_HANDLE handle) 
{

	int						osStatus;
	META_XDAT_STATUS		status;
	META_FILE_OFF			metaDataFileLen[MD_FILE_TYPES_NUM];
	DIR_PATH				filFullNm;
	XUSHORT					x;
	XI64					minFileSize;
	XBOOL					primaryFileMissing;
	XBOOL					secondaryFileMissing;
	char				   *pDirPathName;



	status = META_XDAT_SUCCESS;
	primaryFileMissing = XFALSE;
	secondaryFileMissing = XFALSE;
	pDirPathName = NULL;


	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	if (status == META_XDAT_SUCCESS)
	{
		/* Get the direcotry full path associated with the XDAT session handle */
		status = getDirNameByXdatHandle(handle, &pDirPathName);

		if ((pDirPathName == NULL) || (status != META_XDAT_SUCCESS))
		{
			status = META_XDAT_INVALID_HANDLE;
		}
	}


	if (status == META_XDAT_SUCCESS)
	{


		for (x = 0;	x < MD_FILE_TYPES_NUM;	x++)
		{
			strcpy(filFullNm, pDirPathName);
			strcat(filFullNm, mdFileName);
			strcat(filFullNm, mdiFileExtensions[x]);
	
			XI64SetLong((metaDataFileLen+x), 0, 0);
			getFileLen(filFullNm , (metaDataFileLen + x));
		}


		XI64SetLong(&minFileSize, 0, 1);

		/* Check if primary files exist */
		if (!(XI64GE(&metaDataFileLen[IND_FILE_XMI]		,&minFileSize) &&
			XI64GE(&metaDataFileLen[VAL_FILE_XMV]		,&minFileSize) &&
			XI64GE(&metaDataFileLen[ASGN_FILE_XMA]		,&minFileSize) &&
			XI64GE(&metaDataFileLen[DESC_FILE_XMD]		,&minFileSize)))
		{
			primaryFileMissing = XTRUE;
		}


		if (XI64GE(&metaDataFileLen[IND_FILE_XMJ]		,&minFileSize) ||
			XI64GE(&metaDataFileLen[VAL_FILE_XMW]		,&minFileSize) ||
			XI64GE(&metaDataFileLen[ASGN_FILE_XMB]		,&minFileSize))
		{
			/* Check if secondary files exists */
			if (XI64Equal0(&metaDataFileLen[IND_FILE_XMJ]) ||
				XI64Equal0(&metaDataFileLen[VAL_FILE_XMW]) ||
				XI64Equal0(&metaDataFileLen[ASGN_FILE_XMB]))
			{
				secondaryFileMissing = XTRUE;
			}

			if (XI64Equal0(&metaDataFileLen[IND_FILE_XMI]) ||
				XI64Equal0(&metaDataFileLen[VAL_FILE_XMV]) ||
				XI64Equal0(&metaDataFileLen[ASGN_FILE_XMA]))
			{
				primaryFileMissing = XTRUE;
			}
		}

		if (primaryFileMissing)
		{
			if (secondaryFileMissing)
			{
				status = META_XDAT_PRIMARY_AND_SECONDARY_FILES_MISSING;
			}
			else
			{
				status = META_XDAT_PRIMARY_FILE_MISSING;
			}
		}
		else
		{
			if (secondaryFileMissing)
			{
				status = META_XDAT_SECONDARY_FILE_MISSING;
			}
		}
	}


     
	if (status != META_XDAT_SUCCESS)
	{

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_FILE_EXIST,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d, handle = %d",
	                    status, handle);

		META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatMdiFilesExistenceCheck failed on error  - %d, handle = %d", 
					  status, handle);
	}
	else
	{
		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_FILE_EXIST,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", handle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatMdiFilesExistenceCheck succeeded, handle = %d", handle);
	}		

	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}

	return status;
}


/*===========================================================================*/
META_XDAT_STATUS MetaXdatGetStreamFileSize(META_XDAT_HANDLE handle, XULONG *pFileSize)
{


	int					osStatus;
	META_XDAT_STATUS	status;
	unsigned int		packetLength;
	META_STATUS			metaStatus;
	META_TIME			metaTime;
	META_PACKET_NUM		beginPacketOffset;
	META_PACKET_NUM		endPacketOffset;
	META_PACKET_NUM		totalPackets;
	XI64				fileSize, packetLength64;
	XLONG				tmp;
	META_HEX64			sFileSize;
	META_CONTEXT		playConHandle;
	char			   *pDirPathName;


	status = META_XDAT_SUCCESS;
	metaStatus = META_SUCCESS;
	pDirPathName = NULL;


	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	if (status == META_XDAT_SUCCESS)
	{
		/* Get the direcotry full path associated with the XDAT session handle */
		status = getDirNameByXdatHandle(handle, &pDirPathName);

		if ((pDirPathName == NULL) || (status != META_XDAT_SUCCESS))
		{
			status =  META_XDAT_INVALID_HANDLE;
		}
	}


	if (status == META_XDAT_SUCCESS)
	{
		/* Get the play context handle */
		status = getPlayConHandleByXdatHandle(handle, &playConHandle);
	}


	/* Rivki - check what size is stored in the PSC in case of chopped and saved event */
	if (status == META_XDAT_SUCCESS)
	{

		/* Get the first packet numbers */
		XI64SetLong(&metaTime, 0, 0);

		metaStatus = MetaConvertTime(playConHandle, 
									 META_ORIGIN_FILE_BEGIN,
									 metaTime,
									 NULL,
									 &beginPacketOffset);

		if (metaStatus != META_SUCCESS) 
		{
			if (status == META_XDAT_SUCCESS)
			{
				status = META_XDAT_CAN_NOT_CONVERT_TIME_TO_PACKET;
			}
		}
		else
		{
			/* Get the last packet numbers */
			XI64SetLong(&metaTime, 0, 0);
			metaStatus = MetaConvertTime(playConHandle, 
										 META_ORIGIN_END,
										 metaTime,
										 NULL,
										 &endPacketOffset);
		}


		if (metaStatus != META_SUCCESS) 
		{
			if (status == META_XDAT_SUCCESS)
			{
				status = META_XDAT_CAN_NOT_CONVERT_TIME_TO_PACKET;
			}
		}
		else
		{
			/* Get packet size for this events */
			metaStatus = MetaSrvGetPacketSizeByDir(((META_FILE_DIR)(pDirPathName)), &packetLength);
		}


		if (metaStatus != META_SUCCESS) 
		{
			if (status == META_XDAT_SUCCESS)
			{
				status = META_XDAT_CAN_NOT_GET_PACKET_SIZE;
			}
		}


		if (metaStatus == META_SUCCESS)
		{
			/* Calculates how many packets in this event */
			XI64Sub(&totalPackets, &endPacketOffset, &beginPacketOffset);

			XI64SetLong(&packetLength64, 0, packetLength);
			
			/* Calculate the event size according to packet size and the number of packet */
			XI64Mul(&fileSize, &packetLength64, &totalPackets);

			XI64GetLong(&fileSize, &tmp, pFileSize);

			MetaUtlXi64ToHex(fileSize,sFileSize);
			
			XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
						   E_XDAT_TEST_MDI_STREAM_FILE_SIZE,
						   E_XDAT_LOG_LEVEL_TRACE,
						   "StreamFileSize: The event stream size is:  %s", sFileSize);


			META_PRINT_1  (META_MESSAGE_DEBUG, "The event duration is: %s ", sFileSize);
		}
	}

	if (status != META_XDAT_SUCCESS)
	{
        /* test 4 failed */
        XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
                        E_XDAT_TEST_MDI_STREAM_FILE_SIZE,
                        E_XDAT_LOG_LEVEL_TRACE,
                        "XDAT test failed on error  - %d, handle = %d",
                        status, handle);

        META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatGetSreamFileSize failed on error  - %d, handle = %d", 
					  status, handle);

	}
	else    /* test 4 passed */
	{
       XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
                        E_XDAT_TEST_MDI_STREAM_FILE_SIZE,
                        E_XDAT_LOG_LEVEL_TRACE,
                        "XDAT test succeed, handle = %d", handle);
       
		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatGetSreamFileSize succeeded, handle = %d", handle);

	}

	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}
	
	return status;

}



/*===========================================================================*/
META_XDAT_STATUS MetaXdatGetLastTime	(META_XDAT_HANDLE	handle,
										 XULONG			   *pEventLastTime)
{

	int							osStatus;
    META_XDAT_STATUS	status;
    XI64				duration ;
    META_STATUS			duration_status;
	META_HEX64			sEventDuration;
	XLONG				tmp;
	char			   *pDirPathName;


    status = META_XDAT_SUCCESS;
	pDirPathName = NULL;
	duration_status = META_SUCCESS;


	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	if (status == META_XDAT_SUCCESS)
	{
		/* Get the direcotry full path associated with the XDAT session handle */
		status = getDirNameByXdatHandle(handle, &pDirPathName);

		if ((pDirPathName == NULL) || (status != META_XDAT_SUCCESS))
		{

			status = META_XDAT_INVALID_HANDLE;
		}
	}



	if (status == META_XDAT_SUCCESS)
	{
		duration_status =  MetaSrvGetDuration  (((META_FILE_DIR)pDirPathName) , &duration);
	}

	if ((status == META_XDAT_SUCCESS) && (duration_status == META_SUCCESS))
	{
    
		MetaUtlXi64ToHex(duration,sEventDuration);
			
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
			            E_XDAT_TEST_MDI_EVENT_LAST_TIME,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "Event_Duration_Test: The event duration is:  %s, handle = %d",
			            sEventDuration, handle);

		XI64GetLong(&duration, &tmp, pEventLastTime);

		META_PRINT_2  (META_MESSAGE_DEBUG, "The event duration is: %s, handle = %d", 
					  sEventDuration, handle);

	}
	else
	{
		status = META_XDAT_CAN_NOT_GET_LAST_TIME;
	}


	if (status != META_XDAT_SUCCESS)
	{
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
                        E_XDAT_TEST_MDI_EVENT_LAST_TIME,
                        E_XDAT_LOG_LEVEL_TRACE,
                        "XDAT test failed on error  - %d, handle = %d",
                        status, handle);


            META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatGetEventDuration failed on error  - %d, handle = %d",
				          status, handle);
	}

	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}

    return status;
}


/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckFirstPmt(META_XDAT_HANDLE handle) 
{

	int					osStatus;
	META_STATUS			metaStatus;
	META_XDAT_STATUS	status;
	META_CONTEXT		playConHandle;
	const char		   *pRecStartGroupName;
	const char		   *pPmtName;
	META_GROUP			groupHandle;
	META_VARIABLE		variableHandle;
	META_ASSIGNMENT		assignHandle;
	char			   *pDirPathName;
	META_TIME			metaTime;
	META_PACKET_NUM		beginPacketOffset;
	META_PACKET_NUM		pmtAssignPacket;



	metaStatus = META_SUCCESS;
	status = META_XDAT_SUCCESS;
	pDirPathName = NULL;



	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	if (status == META_XDAT_SUCCESS)
	{
		/* Get the direcotry full path associated with the XDAT session handle */
		status = getDirNameByXdatHandle(handle, &pDirPathName);

		if ((pDirPathName == NULL) || (status != META_XDAT_SUCCESS))
		{
			status =  META_XDAT_INVALID_HANDLE;
		}
	}

	
	if (status == META_XDAT_SUCCESS)
	{

		/* Get the play context handle */
		status = getPlayConHandleByXdatHandle(handle, &playConHandle);
	}

	if (status == META_XDAT_SUCCESS)
	{

		metaStatus =  MetaGetPmtVarName(&pPmtName);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaGetSrvGroupName(&pRecStartGroupName);
		}

		if (metaStatus == META_SUCCESS)
		{
			/* Get the PMT first assign packet number */  
			metaStatus = MetaGetGroupHandle(playConHandle, 
											 strlen(pRecStartGroupName), 
											 pRecStartGroupName, 
											 META_NULL_HANDLE, 
											 &groupHandle);
		}

		if (metaStatus == META_SUCCESS)
		{
										 
			metaStatus = MetaGetVariableHandle(playConHandle, 
											   strlen(pPmtName), 
											   pPmtName, 
											   groupHandle, 
											   &variableHandle);
		}


		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaVariableFirstAssign(playConHandle,
												 variableHandle,
												 &assignHandle);
		}


		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaGetAssignPacket(playConHandle,
											 assignHandle,
											 &pmtAssignPacket);
		}


		if (metaStatus == META_SUCCESS)
		{

			/* Need to check if first PMT packet number is the first packet number of the recorded content */

			XI64SetLong(&metaTime, 0, 0);
			metaStatus =  MetaSrvConvertFileOffset(((META_FILE_DIR)pDirPathName), metaTime, META_ORIGIN_FILE_BEGIN, &beginPacketOffset);

			if (XI64GR(&pmtAssignPacket, &beginPacketOffset))
			{
				status = META_XDAT_NO_PMT_AT_BEGIN_OF_EVENT;
			}
		}
		else
		{
			status = META_XDAT_CAN_NOT_GET_PMT_INFO;
		}

	
	}

	if (status != META_XDAT_SUCCESS)
	{

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_FIRST_PMT,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d handle = %d",
	                    status, handle);

		META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatCheckFirstPmt failed on error  - %d, handle = %d", 
					  status, handle);
	}
	else
	{
		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_FIRST_PMT,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", handle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatCheckFirstPmt succeeded, handle = %d", handle);
	}		

	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}
	
	return status;

}


/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckLinkList(META_XDAT_HANDLE handle) 
{

	int					osStatus;
	META_STATUS			metaStatus;
	META_XDAT_STATUS	status;
	META_CONTEXT		playConHandle;
	META_ASSIGNMENT	    currentAssignHandle;
	META_ASSIGNMENT		nextAssignHandle;
	META_ASSIGNMENT		previousAssignHandle;
	META_ASSIGNMENT		variableNextAssignHandle;
	META_ASSIGNMENT		variablePreviousAssignHandle;
	META_ASSIGNMENT		variableFirstAssignHandle;
	META_VARIABLE		variableHandle;

	
	metaStatus = META_SUCCESS;
	status = META_XDAT_SUCCESS;

	
	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}


	if (status == META_XDAT_SUCCESS)
	{
		/* Get the play context handle */
		status = getPlayConHandleByXdatHandle(handle, &playConHandle);
	}

	if (status == META_XDAT_SUCCESS)
	{

		/* Get the first assign for the event */
		metaStatus = MetaContextFirstAssign(playConHandle, &currentAssignHandle);

		if ((metaStatus != META_SUCCESS) || (currentAssignHandle == META_NULL_HANDLE))
		{
			status = META_XDAT_BROKEN_LINK_LIST;
		}

		else
		{
			/* Check that the previous of the first assign is NULL */
			metaStatus = MetaContextPreviousAssign(playConHandle, currentAssignHandle, &previousAssignHandle);
		}

		if ((metaStatus != META_SUCCESS) || (previousAssignHandle != META_NULL_HANDLE))
		{
			/* Error */
			status = META_XDAT_BROKEN_LINK_LIST;
		}


		while ((currentAssignHandle != META_NULL_HANDLE) && (status == META_XDAT_SUCCESS))
		{

			/* Check the next assignment */
			metaStatus = MetaContextNextAssign	(playConHandle, currentAssignHandle, &nextAssignHandle);

			if ((nextAssignHandle != META_NULL_HANDLE) && (metaStatus == META_SUCCESS))
			{
				/* Check that the current assign does not point to itself */
				if (currentAssignHandle == nextAssignHandle)
				{
					/* Error */
					status = META_XDAT_BROKEN_LINK_LIST;
					break;
				}
	
				/* Check that the previous assignment of the next assignment is the current assignment */
				metaStatus = MetaContextPreviousAssign(playConHandle, nextAssignHandle, &previousAssignHandle);

				if ((previousAssignHandle != currentAssignHandle) || (metaStatus != META_SUCCESS))
				{
					/* Error */
					status = META_XDAT_BROKEN_LINK_LIST;
					break;
				}
			}
			else
			{
				/* Can not read the next assignment */
				if (metaStatus != META_SUCCESS)
				{
					/* Error */
					status = META_XDAT_BROKEN_LINK_LIST;
					break;
				}
			}


			
			/* Now check the next assignment of the same variable */

			metaStatus = MetaVariableNextAssign	(playConHandle, currentAssignHandle, &variableNextAssignHandle);

			if ((variableNextAssignHandle != META_NULL_HANDLE) && (metaStatus == META_SUCCESS))
			{
				/* Check if this is the first assignment for that variable */

				metaStatus = MetaGetAssignVariable(playConHandle, currentAssignHandle, &variableHandle);

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaVariableFirstAssign(playConHandle, variableHandle, &variableFirstAssignHandle);
				}

				if ((metaStatus == META_SUCCESS) && (variableFirstAssignHandle == currentAssignHandle))
				{
					/* Check that the previous of the first assign is NULL */
					metaStatus = MetaVariablePreviousAssign(playConHandle, variableFirstAssignHandle, &variablePreviousAssignHandle);

					if ((variablePreviousAssignHandle != META_NULL_HANDLE) || (metaStatus != META_SUCCESS))
					{
						/* Error */
						status = META_XDAT_BROKEN_LINK_LIST;
						break;
					}
				}
				else
				{
					/* Can not read the variable info */
					if (metaStatus != META_SUCCESS)
					{
						/* Error */
						status = META_XDAT_BROKEN_LINK_LIST;
						break;
					}
				}

				/* Check that it does not point to itself */
				if (currentAssignHandle == variableNextAssignHandle)
				{
					/* Error */
					status = META_XDAT_BROKEN_LINK_LIST;
					break;
				}

				/* Check that the previous assignment of the next assignment is the current assignment */
				metaStatus = MetaVariablePreviousAssign(playConHandle, variableNextAssignHandle, &variablePreviousAssignHandle);
	
				if ((variablePreviousAssignHandle != currentAssignHandle) || (metaStatus != META_SUCCESS))
				{
					/* Error */
					status = META_XDAT_BROKEN_LINK_LIST;
					break;
				}
			}
			else
			{
				/* Can not read the next variable assignment */
				if (metaStatus != META_SUCCESS)
				{
					/* Error */
					status = META_XDAT_BROKEN_LINK_LIST;
					break;
				}
			}


			currentAssignHandle = nextAssignHandle;
		}
	}

	/* Rivki - How can I know if there are assignment in the link list that are no linked at all to the list */

	if (status != META_XDAT_SUCCESS)
	{

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_LINK_LIST,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d, handle = %d",
	                    status, handle);

		META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatCheckLinkList failed on error  - %d, handle = %d", 
					  status, handle);
	}
	else
	{
		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_LINK_LIST,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", handle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatCheckLinkList succeeded, handle = %d", handle);
	}	
	
	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}
	
	return status;
}


/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckAssignmentValueOffset(META_XDAT_HANDLE handle) 
{

	int					osStatus;
	META_STATUS			metaStatus;
	META_XDAT_STATUS	status;
	META_CONTEXT		playConHandle;
	META_ASSIGNMENT	    currentAssignHandle;
	META_ASSIGNMENT		nextAssignHandle;
	META_ASSIGNMENT		tmpHandle;
	META_FILE_OFF		currentAssignValueOffset;
	META_FILE_OFF		nextAssignValueOffset;
	META_FILE_OFF		offsetZero;
	META_FILE_OFF		offsetGap;
	META_FILE_OFF		assignValueLength;
	XUSHORT				currentAssignValueLength;
	XUSHORT				nextAssignValueLength;
	XULONG				assignIndex;

	
	metaStatus = META_SUCCESS;
	status = META_XDAT_SUCCESS;

	XI64SetLong(&offsetZero, 0, 0);

	
	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	if (status == META_XDAT_SUCCESS)
	{
		/* Get the play context handle */
		status = getPlayConHandleByXdatHandle(handle, &playConHandle);
	}

	if (status == META_XDAT_SUCCESS)
	{

		assignIndex = 0;

		/* Get the first assign for the event */
		metaStatus = MetaGetAssignByIndex(playConHandle, assignIndex, &currentAssignHandle);

		if ((metaStatus != META_SUCCESS) || (currentAssignHandle == META_NULL_HANDLE))
		{
			status = META_XDAT_CAN_NOT_READ_MDI_DATA;
		}

		/* Get the assignment offset and length */
		metaStatus = MetaGetAssignInfo(playConHandle, currentAssignHandle, &currentAssignValueOffset, &currentAssignValueLength);

		if (metaStatus != META_SUCCESS)
		{
			status = META_XDAT_CAN_NOT_READ_MDI_DATA;
		}


		while ((currentAssignHandle != META_NULL_HANDLE) && (status == META_XDAT_SUCCESS))
		{
			assignIndex++;

			/* Get the next assignment */
			metaStatus = MetaGetAssignByIndex(playConHandle, assignIndex, &nextAssignHandle);


			if ((nextAssignHandle != META_NULL_HANDLE) && (metaStatus == META_SUCCESS))
			{

				/* Get the assignment offset and length */
				metaStatus = MetaGetAssignInfo(playConHandle, nextAssignHandle, &nextAssignValueOffset, &nextAssignValueLength);

				/* There are cases that there are assignments that are out of the link and has offset=0 and length=0,
				   we need to ignore them */

				if ((metaStatus == META_SUCCESS) && (nextAssignValueLength == 0) && (XI64Equal(&nextAssignValueOffset, &offsetZero)))
				{
					/* Check if the previous and next pointers of this assignmnet are 0 */
					metaStatus = MetaContextNextAssign(playConHandle, nextAssignHandle, &tmpHandle);

					if ((tmpHandle == META_NULL_HANDLE) && (metaStatus == META_SUCCESS))
					{
						metaStatus = MetaContextPreviousAssign(playConHandle, nextAssignHandle, &tmpHandle);

						if ((tmpHandle == META_NULL_HANDLE) && (metaStatus == META_SUCCESS))
						{
							continue;
						}
					}
				}

				if (metaStatus != META_SUCCESS)
				{
					status = META_XDAT_CAN_NOT_READ_MDI_DATA;
					break;
				}	

				/* Check the Gap between the offset and compare it to the length of the current assignment */
				XI64Sub(&offsetGap, &nextAssignValueOffset, &currentAssignValueOffset); 

				XI64SetLong(&assignValueLength, 0, currentAssignValueLength);
				if (!(XI64Equal(&offsetGap, &assignValueLength)))
				{
					status = META_XDAT_WRONG_ASSIGNMENT_VALUE_OFFSET;
					break;
				}



			}
			else
			{
				/* Can not read the next assignment */
				if (metaStatus != META_SUCCESS)
				{
					/* Error */
					status = META_XDAT_CAN_NOT_READ_MDI_DATA;
					break;
				}
			}


			currentAssignHandle = nextAssignHandle;
			XI64Set(&currentAssignValueOffset, &nextAssignValueOffset);
			currentAssignValueLength = nextAssignValueLength;
		}
	}

	if (status != META_XDAT_SUCCESS)
	{

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_ASSIGNMENT_VALUE_OFFSET,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d, handle = %d",
	                    status, handle);

		META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatCheckAssignmentPointers failed on error  - %d, handle = %d", 
					  status, handle);
	}
	else
	{
		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_ASSIGNMENT_VALUE_OFFSET,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", handle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatCheckAssignmentPointers succeeded, handle = %d", handle);
	}	
	
	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}
	
	return status;

}




/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckIndexEntries(META_XDAT_HANDLE handle)
{

	int					osStatus;
	META_XDAT_STATUS	status;
	META_STATUS			metaStatus;
	META_CONTEXT		playConHandle;
	META_CONTEXT		masterConHandle;
	META_PACKET_NUM		packetOffset;
	META_PACKET_NUM		tmp;
	META_ENTRY_TYPE     type;
	META_ENTRY			previousEntryArray;
	META_ENTRY			entryArray;
	unsigned int		returnedCount;
	unsigned int		entryCounter = 0;
	META_TIME			timeGap;
	META_TIME			maxGapAllowed;
	XBOOL				noMoreIndexEntries;


	status = META_XDAT_SUCCESS;
	metaStatus = META_SUCCESS;
	noMoreIndexEntries = XFALSE;
	

	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	if (status == META_XDAT_SUCCESS)
	{

		/* Get the play context handle */
		status = getPlayConHandleByXdatHandle(handle, &playConHandle);
	}

	if (status == META_XDAT_SUCCESS)
	{

		/* Get the master context handle */
		status = getMasterConHandleByXdatHandle(handle, &masterConHandle);

		XI64SetLong(&packetOffset, 0, 0);

		/* Set the maximum time gap between 2 entries */
		XI64SetLong(&maxGapAllowed, 0, MAX_GAP_BETWEEN_INDEX_ENTRIES);

		/* Set the valid types for index entries */
		type = META_ENTRY_TYPE_TIME | META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT | META_ENTRY_TYPE_PFRAME;


		/* Loop for all indexes in the index file */
		while (noMoreIndexEntries == XFALSE)
		{
			metaStatus = MetaIndexGetNextEntries(playConHandle, packetOffset, 1, type, &entryArray, &returnedCount);

			if ((returnedCount != 1) || (metaStatus != META_SUCCESS))
			{
				noMoreIndexEntries = XTRUE;
				break;
			}
		
			/* Check that the entry is:
			   1. Type is valid
			   2. The packet and time increase
			   3. The Gap from the previous index entry is no more than 1 second
			 */

			if ((entryArray.type != META_ENTRY_TYPE_TIME) &&
				(entryArray.type != META_ENTRY_TYPE_IFRAME) &&
				(entryArray.type != META_ENTRY_TYPE_APOINT) &&
				(entryArray.type != META_ENTRY_TYPE_PFRAME))
			{
				status = META_XDAT_INVALID_INDEX_ENTRY;
				break;
			}
		 
			/* This is not the first entry  */
			if (entryCounter != 0)
			{
				/* Check that packet and time increase */
				if (XI64GE(&(previousEntryArray.packetNum), &(entryArray.packetNum)) ||
					XI64GE(&(previousEntryArray.time), &(entryArray.time)))
				{
					status = META_XDAT_INVALID_INDEX_ENTRY;
					break;
				}

				/* Check that time gap from previous packet is no more than 
				   maximum gap allowed */

				XI64Sub(&timeGap, &(entryArray.time), &(previousEntryArray.time)); 
				if (XI64GE(&timeGap, &maxGapAllowed))
				{
					{
						status = META_XDAT_INVALID_INDEX_ENTRY;
						break;
					}
				}
			
			}



			XI64Set(&(previousEntryArray.packetNum), &(entryArray.packetNum));
			XI64Set(&(previousEntryArray.time), &(entryArray.time));
			previousEntryArray.type			= entryArray.type;
			previousEntryArray.frameLength	= entryArray.frameLength;	
	
			entryCounter++;

			XI64SetLong(&tmp, 0, 1);

			XI64Add(&packetOffset, &(previousEntryArray.packetNum), &tmp); 
		}
	}
	
	if (status != META_XDAT_SUCCESS)
	{

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_INDEX_ENTRIES,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d, handle = %d",
	                    status, handle);

		META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatCheckIndexEntries failed on error  - %d, handle = %d", 
					  status, handle);
	}
	else
	{
		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_INDEX_ENTRIES,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", handle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatCheckIndexEntries succeeded, handle = %d", handle);
	}	

	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}
	
	return status;
}



/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckPecmExistenceForAllKp(META_XDAT_HANDLE handle)
{

	int					osStatus;
	META_XDAT_STATUS	status;
	META_STATUS			metaStatus;
	META_CONTEXT		playConHandle;
	META_GROUP			esPolGroup;
	META_GROUP			pecmGroup;
	META_VARIABLE		esPolarityVariable;
	META_VARIABLE		nextEsPolarityVariable;
	META_VARIABLE		pecmVariable;
	META_ASSIGNMENT		currentEsPolarityAssign;
	META_ASSIGNMENT		nextEsPolarityAssign;
	META_ASSIGNMENT		pecmAssign;
	META_ASSIGNMENT		nextPecmAssign; 
	META_TIME			previousEsPolarityAssignTime;
	META_TIME			currentEsPolarityAssignTime;
	META_TIME			nextEsPolarityAssignTime;
	META_TIME			pecmAssignTime;
	META_TIME			nextPecmAssignTime;
	char			    esPolarityVariableName[MAX_VAR_NAME];
	XUCHAR				i;
	XUCHAR				esPolarity;
	XUCHAR				nextEsPolarity;
	XUCHAR				pecmPolarity;
	XUCHAR				nextPecmPolarity;
	META_NAME_LENGTH	nameLength;

	

	status = META_XDAT_SUCCESS;
	metaStatus = META_SUCCESS;
	i = 0;


	osStatus = NDS_OS_RequestSemaphore(xdatSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		status = META_XDAT_OS_ERROR;
	}

	if (status == META_XDAT_SUCCESS)
	{

		/* Get the play context handle */
		status = getPlayConHandleByXdatHandle(handle, &playConHandle);
	}

	if (status == META_XDAT_SUCCESS)
	{

		status = GetCAGroupsHandles(playConHandle, &esPolGroup, &pecmGroup);


		/* Loop for all ES which are scrambled with differebt CW */
		while (status == META_XDAT_SUCCESS)
		{

			/* Find the next stream SP and ECM names and variable handles */
			if (i == 0)
			{
				/* If this is the first stream in this recording */

				metaStatus = MetaGetFirstVariableByParent(playConHandle,
														  esPolGroup,
														  &esPolarityVariable);

				if ((metaStatus == META_SUCCESS) && (esPolarityVariable != META_NULL_HANDLE))
				{

					/* Get variable name - the same name id used for the ECM variable 
					   on the same ES */
					metaStatus = MetaGetVariableName(playConHandle,
													 esPolarityVariable,
													 MAX_VAR_NAME,
													 esPolarityVariableName,
													 &nameLength);
					esPolarityVariableName[nameLength] = '\0';
				}
				

				if ((metaStatus == META_SUCCESS) && (esPolarityVariable == META_NULL_HANDLE))
				{
					/* No more scrambled streams */
					break;
				}

			}
			else
			{
				/* the 2nd or above stream of the recorded event */
				metaStatus = MetaGetNextVariableByParent(playConHandle,
														 esPolGroup,
														 esPolarityVariable,
														 &nextEsPolarityVariable);

				/* Find the PECM variable handle for the stream */
				if ((metaStatus == META_SUCCESS) && (nextEsPolarityVariable != META_NULL_HANDLE))
				{
					esPolarityVariable = nextEsPolarityVariable;
					/* Get variable name - the same name id used for the ECM variable 
					   on the same ES */
					metaStatus = MetaGetVariableName(playConHandle,
													 esPolarityVariable,
													 MAX_VAR_NAME,
													 esPolarityVariableName,
													 &nameLength);
					esPolarityVariableName[nameLength] = '\0';
				}

				if ((metaStatus == META_SUCCESS) && (nextEsPolarityVariable == META_NULL_HANDLE))
				{
					/* No more scrambled streams */
					break;
				}
			}


			if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaGetVariableHandle(playConHandle,
												   nameLength,
												   esPolarityVariableName,
												   pecmGroup,
												   &pecmVariable);
			}
				
				
			if ((metaStatus != META_SUCCESS)		|| 
				(pecmVariable == META_NULL_HANDLE)  || 
				(esPolarityVariable == META_NULL_HANDLE))
			{
				status = META_XDAT_CAN_NOT_READ_MDI_DATA;
				break;
			}


			/* Get the first SP assign time and polarity in the current stream */
			metaStatus = MetaVariableFirstAssign(playConHandle,
												 esPolarityVariable,
												 &currentEsPolarityAssign);


			if ((metaStatus == META_SUCCESS) && (currentEsPolarityAssign != META_NULL_HANDLE))
			{
				metaStatus = MetaGetAssignTime(playConHandle,
											   currentEsPolarityAssign,
											   &currentEsPolarityAssignTime);
			}

			XI64SetLong(&previousEsPolarityAssignTime, 0, 0);

			if ((metaStatus == META_SUCCESS) && (currentEsPolarityAssign != META_NULL_HANDLE))
			{
				metaStatus = MetaVerGetKPPolarity(playConHandle, currentEsPolarityAssign, &esPolarity);
			}

			/* Can not read SP info */
			if (metaStatus != META_SUCCESS)
			{
				status = META_XDAT_CAN_NOT_READ_MDI_DATA;
				break;
			}


			/* Get the first PECM */

			metaStatus = MetaVariableFirstAssign(playConHandle,
												 pecmVariable,
												 &pecmAssign);



			if ((metaStatus == META_SUCCESS) && (pecmAssign != META_NULL_HANDLE))
			{
				metaStatus = MetaGetAssignTime(playConHandle,
											   pecmAssign,
											   &pecmAssignTime);
			}

			if ((metaStatus == META_SUCCESS) && (pecmAssign != META_NULL_HANDLE))
			{
				metaStatus = MetaVerGetPECMPolarity(playConHandle, pecmAssign, &pecmPolarity);
			}


			if ((pecmAssign == META_NULL_HANDLE) && (currentEsPolarityAssign == META_NULL_HANDLE))
			{
				/* No assignments for PECM and SP for that stream - the stream is clear, move to the next stream */
				break;
			}


			/* Can not read PECM or SP info */
			if ((metaStatus != META_SUCCESS)		||
				(pecmAssign == META_NULL_HANDLE)	||
				(currentEsPolarityAssign == META_NULL_HANDLE))
			{
				status = META_XDAT_CAN_NOT_READ_MDI_DATA;
				break;
			}

			
			/* Check if the polarity of the first PECM is the same as the first SP - if not 
			   we may be in the case that record start when PECM was changed but the SP was 
			   not changed yet. In this case we ignore the first SP and move to the next */


			if (pecmPolarity != esPolarity)
			{
			
				metaStatus = MetaVariableNextAssign(playConHandle,
													currentEsPolarityAssign,
													&nextEsPolarityAssign);
	
				/* Can not read SP info */
				if (metaStatus != META_SUCCESS)
				{
					status = META_XDAT_CAN_NOT_READ_MDI_DATA;
					break;
				}

				/* If no more SP changes - break and move to the next stream */
				if (nextEsPolarityAssign == META_NULL_HANDLE)
				{
					break;
				}

				currentEsPolarityAssign = nextEsPolarityAssign;
			}

			/* Loop for all KP and PECM in the current ES */
			while (XTRUE)
			{

				/* Check that the PECM polarity equal to ES polarity */

				if (pecmPolarity != esPolarity)
				{
					status = META_XDAT_FOUND_KP_WITH_NO_PECM;
					break;
				}


				/* Check that the PECM time is:
				   previous sp <= PECM  <= current sp */


				if (!(XI64GE(&pecmAssignTime, &previousEsPolarityAssignTime)) ||
					!(XI64GE(&currentEsPolarityAssignTime ,&pecmAssignTime)))
				{
					status = META_XDAT_FOUND_KP_WITH_NO_PECM;
					break;
				}


				/* Read next SP time and polarity */
				
				metaStatus = MetaVariableNextAssign(playConHandle,
													currentEsPolarityAssign,
													&nextEsPolarityAssign);

				if ((metaStatus == META_SUCCESS) && (nextEsPolarityAssign == META_NULL_HANDLE))
				{
					/* If no more SP changes - break and move to the next stream  */

					break;
				}

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaGetAssignTime(playConHandle,
												   nextEsPolarityAssign,
												   &nextEsPolarityAssignTime);
				}

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaVerGetKPPolarity(playConHandle, nextEsPolarityAssign, &nextEsPolarity);
				}

			
				if (metaStatus != META_SUCCESS)
				{
					status = META_XDAT_CAN_NOT_READ_MDI_DATA;
					break;
				}
	


				currentEsPolarityAssign = nextEsPolarityAssign;
				XI64Set(&previousEsPolarityAssignTime, &currentEsPolarityAssignTime); 
				XI64Set(&currentEsPolarityAssignTime, &nextEsPolarityAssignTime); 


				/* Get the next PECM time and polarity */

				metaStatus = MetaVariableNextAssign(playConHandle,
													pecmAssign,
													&nextPecmAssign);

				if ((metaStatus == META_SUCCESS) && (nextPecmAssign == META_NULL_HANDLE))
				{
					/* No more PECMs but we have the next SP, this means that we have KP without ECM  */
					status = META_XDAT_FOUND_KP_WITH_NO_PECM;
					break;
				}

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaGetAssignTime(playConHandle,
												   nextPecmAssign,
												   &pecmAssignTime);
				}

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaVerGetPECMPolarity(playConHandle, nextPecmAssign, &nextPecmPolarity);
				}
					
				if (metaStatus != META_SUCCESS)
				{
					status = META_XDAT_CAN_NOT_READ_MDI_DATA;
					break;
				}

				pecmAssign = nextPecmAssign;

				/* There may be cases that we have several PECM for the same KP - 
				   in this case we skip these PECMs */

				while ((nextPecmPolarity == pecmPolarity) && 
					   (status == META_XDAT_SUCCESS) && 
					   (XI64GR(&nextEsPolarityAssignTime ,&pecmAssignTime)))
				{
					metaStatus = MetaVariableNextAssign(playConHandle,
														pecmAssign,
														&nextPecmAssign);

					if ((metaStatus == META_SUCCESS) && (nextPecmAssign == META_NULL_HANDLE))
					{

						/* No more PECMs but we have the next SP, this means that we have KP without ECM  */
						status = META_XDAT_FOUND_KP_WITH_NO_PECM;
						break;
					}

					if (metaStatus == META_SUCCESS)
					{
						metaStatus = MetaGetAssignTime(playConHandle,
													   nextPecmAssign,
													   &nextPecmAssignTime);
					}

					if (metaStatus == META_SUCCESS)
					{
						metaStatus = MetaVerGetPECMPolarity(playConHandle, nextPecmAssign, &nextPecmPolarity);
					}

					if (metaStatus != META_SUCCESS)
					{
						status = META_XDAT_CAN_NOT_READ_MDI_DATA;
					}
	
					pecmAssign = nextPecmAssign;
					XI64Set(&pecmAssignTime, &nextPecmAssignTime);
				}

				pecmPolarity = nextPecmPolarity;
				esPolarity = nextEsPolarity;

				/* If error was found while skipping the multiple PECMs for the same KP - break from 
				   the lopp on the stream */
				if (status != META_XDAT_SUCCESS)
				{
					break;
				}

			}
			
			i++;
		}
	}

	if (status != META_XDAT_SUCCESS)
	{

        /* test failed - Not all MDI files exist */
	    XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
				        E_XDAT_TEST_MDI_PECM_FOR_ALL_KP,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test failed on error  - %d, handle = %d",
	                    status, handle);

		META_PRINT_2  (META_MESSAGE_ERROR, "MetaXdatCheckPecmExistenceForAllKp failed on error  - %d, handle = %d", 
					  status, handle);
	}
	else
	{
		/* test passed - all MDI files exist */
		XDAT_LOG_Store2(E_XDAT_COMPONENT_MDI,
					    E_XDAT_TEST_MDI_PECM_FOR_ALL_KP,
					    E_XDAT_LOG_LEVEL_TRACE,
	                    "XDAT test succeed, handle = %d", handle);

		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaXdatCheckPecmExistenceForAllKp succeeded, handle = %d", handle);
	}	
	
	/* Only if semaphore was occupied release it */
	if (osStatus == NDS_OS_STATUS_OK)
	{
		osStatus = NDS_OS_ReleaseSemaphore(xdatSem);
	}

	if ((status == META_XDAT_SUCCESS) && (osStatus != NDS_OS_STATUS_OK))
	{
		status = META_XDAT_OS_ERROR;
	}
	
	return status;

}


/******************************************************************************
 *
 * getDirNameByXdatHandle --
 *
 * This function returns the directory path associated with the XDAT handle
 *
 * INPUTS
 *		handle			XDAT handle which represent full path for directory 
 *						with MDI files
 *
 * OUTPUTS
 *      returns			META_XDAT_SUCCESS if successful,
 *						META_XDAT_INVALID_HANDLE if XDAT handle is not valid
 *		pDirPathName	Pointer to full path dir if success, NULL otherwise
 *
 ******************************************************************************/
static META_XDAT_STATUS	getDirNameByXdatHandle(META_XDAT_HANDLE		handle, 
											   char				  **pDirPathName)
{


	if (xdatSession.xdatHandle != handle)
	{
		*pDirPathName = NULL;
		return META_XDAT_INVALID_HANDLE;
	}
	else
	{
		*pDirPathName = xdatSession.dirPathName;
		return META_XDAT_SUCCESS;
	}
}


/******************************************************************************
 *
 * getPlayConHandleByXdatHandle --
 *
 * This function returns play context associated with the XDAT handle
 *
 * INPUTS
 *		handle			XDAT handle which represent full path for directory 
 *						with MDI files
 *
 * OUTPUTS
 *      returns			META_XDAT_SUCCESS if successful,
 *						META_XDAT_INVALID_HANDLE if XDAT handle is not valid
 *		pPlayConHandle	play context handle if success, invalid handle otherwise
 *
 ******************************************************************************/
static META_XDAT_STATUS	getPlayConHandleByXdatHandle(META_XDAT_HANDLE	handle, 
													 META_CONTEXT	   *pPlayConHandle)
{

	if (xdatSession.xdatHandle != handle)
	{
		*pPlayConHandle = META_NULL_HANDLE;
		return META_XDAT_INVALID_HANDLE;
	}
	else
	{
		*pPlayConHandle = xdatSession.playConHandle;
		return META_XDAT_SUCCESS;
	}
}


/******************************************************************************
 *
 * getMasterConHandleByXdatHandle --
 *
 * This function returns master context associated with the XDAT handle
 *
 * INPUTS
 *		handle				XDAT handle which represent full path for directory 
 *							with MDI files
 *
 * OUTPUTS
 *      returns				META_XDAT_SUCCESS if successful,
 *							META_XDAT_INVALID_HANDLE if XDAT handle is not valid
 *		pMasterConHandle	master context handle if success, invalid handle otherwise
 *
 ******************************************************************************/
static META_XDAT_STATUS	getMasterConHandleByXdatHandle(META_XDAT_HANDLE	handle, 
						  						       META_CONTEXT	   *pMasterConHandle)
{

	if (xdatSession.xdatHandle != handle)
	{
		*pMasterConHandle = META_NULL_HANDLE;
		return META_XDAT_INVALID_HANDLE;
	}
	else
	{
		*pMasterConHandle = xdatSession.masterContextHandle;
		return META_XDAT_SUCCESS;
	}

}


/******************************************************************************
 *
 * getFileLen -- return a file's length
 *
 * This function gets the length of a file, using an XTVFS function.
 *
 * INPUTS
 *		fileSpec			full file specification
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file found and length returned,
 *						META_FAIL_FILE_NOT_FOUND if file doesn't exist,
 *						other failure status if error occurred
 *		pFileLength			file length, if META_XDAT_SUCCESS
 *							otherwise, Invalid
 *
 ******************************************************************************/

static META_XDAT_STATUS   getFileLen     (DIR_PATH                   fileSpec,
									 META_FILE_OFF			    *pFileLength)
{
	XTVFSSTATUS					fsStatus;
	XTVFSFileStatus				fileInfo;
	META_HEX64					hex64Buffer;


	/*	Initialize return value, in case of error return.	 */
	XI64SetLong(pFileLength, 0, 0);


	/* Get the file length, returning error status on failure.	 */
	if (XTVFS_stat(fileSpec, &fileInfo) != XTVFS_SUCCEED)
	{
		fsStatus = XTVFS_GetLastError();
		if (fsStatus == XTVFS_E_NOENT)
		{
			return(META_XDAT_FILE_NOT_FOUND);
		}
		else
		{
			META_PRINT_2  (META_MESSAGE_ERROR, "meta_fil getFileLength: XTVFS_stat %s failed, XTVFS_GetLastError() = 0x%08x!",
						  fileSpec,
						  fsStatus);
			return(META_XDAT_FILE_NOT_FOUND);
		}
	}


	if(XI64Negative(&fileInfo.st_size))
	{
		META_PRINT_2  (META_MESSAGE_ERROR, "meta_fil getFileLength(%s): XTVFS_stat returned file length %s!",
					  fileSpec,
					  MetaUtlXi64ToHex(fileInfo.st_size, hex64Buffer));
		return(META_XDAT_FAIL_FILE_SYSTEM);
	}
	*pFileLength = fileInfo.st_size;


	META_PRINT_2  (META_MESSAGE_DEBUG, "meta_fil getFileLength(%s): length %s",
				  fileSpec,
				  MetaUtlXi64ToHex(*pFileLength, hex64Buffer));

	return(META_XDAT_SUCCESS);
}



/******************************************************************************
 *
 * GetCAGroupsHandles --
 *
 * This function returns the pecm and ES polarity group handles
 *
 * INPUTS
  *		playConHandle		play context handle 
 *
 * OUTPUTS
 *      returns				META_XDAT_SUCCESS if successful,
 *							META_XDAT_CAN_NOT_READ_MDI_DATA if can not get group 
 *                                                          handle
 *		pEsPolGroup			ES polarity group handle
 *
 *		pPecmGroup			PECM group handle
 *
 ******************************************************************************/

static META_XDAT_STATUS GetCAGroupsHandles(META_CONTEXT		playConHandle, 
										   META_GROUP	   *pEsPolGroup, 
										   META_GROUP	   *pPecmGroup)
{

	META_XDAT_STATUS	status;
	META_STATUS			metaStatus;
	const char		   *pVerifierGroupName;
	const char		   *pEsPolGroupName; 
	const char		   *pPecmGroupName;
	META_GROUP			verifierGroup;
	

	status = META_XDAT_SUCCESS;

	metaStatus = MetaVerGetCAGroupNames(playConHandle, 
										&pVerifierGroupName,
										&pEsPolGroupName,
										&pPecmGroupName);
	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaGetGroupHandle(playConHandle,
										strlen(pVerifierGroupName),
										pVerifierGroupName,
										META_NULL_HANDLE,
										&verifierGroup);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaGetGroupHandle(playConHandle, 
										strlen(pEsPolGroupName), 
										pEsPolGroupName, 
										verifierGroup, 
										pEsPolGroup);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaGetGroupHandle(playConHandle, 
										strlen(pPecmGroupName), 
										pPecmGroupName, 
										verifierGroup, 
										pPecmGroup);
	}

	if (metaStatus != META_SUCCESS)
	{
		status = META_XDAT_CAN_NOT_READ_MDI_DATA;
	}


	return status;

}
