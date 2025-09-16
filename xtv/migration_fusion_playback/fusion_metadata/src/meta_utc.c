/*******************************************************************************
 *
 * meta_utc.c -- XTV Services (Metadata) interface to Darwin
 *
 * This file contains TV Core specific functions required by XTV Services
 * (Metadata).  The functions are defined in platform-independent file
 * meta_tvc.h, and a source file implementing these functions is provided for
 * each TV Core.  This file contains the implementation for Darwin
 *
 * Copyright (C) 2009 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_utc.c"
#endif

/*lint -save -e829 */
#include <stdio.h>
/*lint +e829 */

#include <stdlib.h>
#include <string.h>
#include "porting.h"

#define XTV_STANDARD		/* required by (some versions of) xtvfsapi.h */

#include "xtvfsapi.h"
#include "nds/xstd.h"	   /* for bool */

#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_utl.h"
#include "meta_dar.h"
#include "meta_fil.h"		/* platform-independent include file for this module */
#include "meta_ind.h"
#include "meta_utc.h"
#include "meta_sri.h"
#include "meta_sup.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_UTC_FILE_ID, "META_UTC");
/******************** TYPE DEFINITIONS ****************************************/
#define NUM_UTC_SHRECS_IN_CACHE		10U
#define NUM_UTC_ENTRIES_PER_SHREC	5U

#define	META_UTC_INVALID_OFFSET		0x7FFFFFFFU

#define UTC_INVALID_VAL				0U

typedef struct
{
	xint64_t			shrecTime;
	xint64_t			pktNum;
	SYSTEMTIME_TIMEDATE utcTime;
}UTC_TIME_ENTRY;


typedef struct
{
	XULONG					firstValidEntry;	/*First valid entry for read*/
	XULONG					firstUtcToRecord;	/*Next Utc entry to be record*/
	XBOOL					bIsEntryInUse;
	XBOOL					bActiveRecording;
	char					dirFullPath[EMAXPATH];
	UTC_TIME_ENTRY			aUtcEntry[NUM_UTC_ENTRIES_PER_SHREC];
}UTC_SHREC_ENTRY;


typedef struct
{
	XULONG				firstValidEntry;		/*First valid entry for read*/
	XULONG				firstShrecToRecord;		/*Next Shrec entry to be record*/
	UTC_SHREC_ENTRY		aShrecEntry[NUM_UTC_SHRECS_IN_CACHE];
	UTC_SHREC_ENTRY	   *aShrecEntryPointer[NUM_UTC_SHRECS_IN_CACHE];

	META_OS_SEMAPHORE	metaUtcSem;
}UTC_MGR;

static xint64_t OneInt64;

/******************** LOCAL FUNCTION PROTOTYPES ******************************/
static META_STATUS fnSaveUtcEntryNotify(META_CONTEXT   			masterConHandle,
							 	 		   META_TIME			shrecTime,
							 	 		   META_PACKET_NUM		pktNum,
							 	 		   const void			*pAnsiTimeData,
							 	 		   XULONG				dataLen);


static void metaUtcHandleRmoveFilesFromCache(const char *fullPath);


static void metaUtcPerformGcStart(UTC_SHREC_ENTRY	  *pUtcShrecEntry,
								  XULONG 			   shrecPhysicalOffset,
								  XULONG 			   startGcLogicalOff,
								  XULONG 			   endGcLogicalOff);


static void metaUtcPerformGcEnd(UTC_SHREC_ENTRY	  *pUtcShrecEntry,
									  XULONG 			   shrecPhysicalOffset,
									  XULONG 			   startGcLogicalOff);


static void metaUtcPerformGcMiddle(UTC_SHREC_ENTRY	  *pUtcShrecEntry,
									   XULONG 			   shrecPhysicalOffset,
								 	   XULONG 			   startGcLogicalOff,
								 	   XULONG 			   endGcLogicalOff);


static void metaUtcHandleGc(META_CONTEXT   		masterConHandle,
								 META_PACKET_NUM		startPacket,
								 META_PACKET_NUM		endPacket,
								 XBOOL					bIsGcDueToTruncate);

static void fnTruncateNotify(META_CONTEXT   		masterConHandle,
							   META_PACKET_NUM		lastPacket);


static void fnGcNotify(META_CONTEXT   		masterConHandle,
						META_PACKET_NUM		startGcPacket,
						META_PACKET_NUM		endGcPacket);


static void fnDeleteFiles(META_FILE_DIR    directoryHandle);



static META_STATUS metaUtcIsAfterEnd(META_FILE_DIR	directoryHandle,
									 xint64_t		shrecTime,
									 XBOOL			*bIsAfterEnd,
									 XBOOL			*bIsActiveRecording,
									 xint64_t		*pEndShrecTime);

static void metaUtcGeneratePath(META_FILE_DIR    directoryHandle, char	*fullPath);

static void metaUtcGetShrecEntry(const char			*fullPath,
								 XBOOL				*pbShrecFound,
								 XULONG				*pShrecPhysicalOffset,
								 XULONG				*pShrecLogicalOff,
								 UTC_SHREC_ENTRY	**ppUtcShrecEntry);

static void metaUtcGetLastValidUtcInShrec(
						UTC_SHREC_ENTRY const * const	pUtcShrecEntry,
						XULONG						   *pLastUtcPhysicalOffset);


static META_STATUS metaUtcSaveUTCEntry(META_CONTEXT   		masterConHandle,
							 	 	   META_TIME			shrecTime,
							 	 	   META_PACKET_NUM		pktNum,
							 	 	   const void			*pAnsiTimeData,
							 	 	   XULONG				dataLen);


static META_STATUS metaUtcOpenRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url);


static void	metaUtcPrintCache(void);

#ifndef META_NON_DEBUG
static char*	xint64ToHex	(xint64_t		int64,
							 META_HEX64		hex64);
#endif



/******************** MODULE-LEVEL DATA ***************************************/
static UTC_MGR UTCManager;

static META_REC_STATE_NOTIFY_FUNCS	recNotifyFuncs	= {
															metaUtcOpenRecordNotify,
															NULL,
															NULL,
															NULL,
															NULL,
															NULL,
															XFALSE /* Do not wait for callback */
														   };



/*
  Returns the physical offset in the shrec pointers array, for a given logical offset.
*/
#define GET_SHREC_PHYSICAL_OFFSET(shrecLogicalOffset)									\
		((UTCManager.firstValidEntry + (shrecLogicalOffset)) % NUM_UTC_SHRECS_IN_CACHE)


/*
  Returns the physical utc offset, for a given utc logical offset in physical shrec offset.
*/
#define GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, utcLogicalOffset)	\
	(((UTCManager.aShrecEntryPointer[(shrecPhysicalOffset)]->firstValidEntry) + (utcLogicalOffset)) % NUM_UTC_ENTRIES_PER_SHREC)


#define INCREMENT_UTC_ENTRY_CYCLIC(i) \
	(i)++; (i) = ((i) % NUM_UTC_ENTRIES_PER_SHREC)

#define INCREMENT_SHREC_ENTRY_CYCLIC(i) \
	(i)++; (i) = ((i) % NUM_UTC_SHRECS_IN_CACHE)


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/
META_STATUS MetaUtcInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaUtcInit");

	XULONG			i;
	int				osStatus;
	META_STATUS		metaStatus;


	metaStatus = META_SUCCESS;



	META_PRINT_DEBUG_0("called");

	/*
	  Data statuctures initialization
	*/
	memset((void*)&UTCManager, 0, sizeof(UTCManager));

	OneInt64 = i32_to_xint64_t(0, 1U);

	for(i=0U; i<NUM_UTC_SHRECS_IN_CACHE; i++)
	{
		UTCManager.aShrecEntryPointer[i] = &UTCManager.aShrecEntry[i];
	}

	osStatus = NDS_OS_CreateSemaphore(&UTCManager.metaUtcSem, 1);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1( "NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);

		metaStatus = META_FAIL_RTOS;
	}



	if(META_SUCCESS == metaStatus)
	{
		/*
		  Register listener for each UTC saved (for start/append recording)
		*/
		metaStatus = MetaSrvRegSavingUtcData(fnSaveUtcEntryNotify);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_0("MetaSrvRegSavingUtcData falied");
		}
	}

	if(META_SUCCESS == metaStatus)
	{
		/*
		  Register listener for truncation
		*/
		metaStatus = MetaRegTruncateNotify(fnTruncateNotify);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_0("MetaRegTruncateNotify falied");
		}
	}


	if(META_SUCCESS == metaStatus)
	{
		/*
		  Register listener for GC
		*/
		metaStatus = MetaRegGCNotify(fnGcNotify);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_0("MetaRegGCNotify falied");
		}
	}


	if(META_SUCCESS == metaStatus)
	{
		/*
		  Register listener for files deletion
		*/
		metaStatus = MetaRegDeleteFilesNotify(fnDeleteFiles);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_0("MetaRegDeleteFilesNotify falied");
		}
	}

	if(META_SUCCESS == metaStatus)
	{
		/*
		  Register for notification of open Recording
		 */
		metaStatus = MetaRegAppRecordNotify(&recNotifyFuncs);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_0("MetaRegAppRecordNotify falied");
		}
	}


	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaUtcShutdown(void)
{
	if (UTCManager.metaUtcSem)
	{
		NDS_OS_DestroySemaphore(UTCManager.metaUtcSem);
	}
	return META_SUCCESS;
}
/*===========================================================================*/
META_STATUS MetaUtcGetUtcByShrecTime(META_FILE_DIR			directoryHandle,
										 	xint64_t				shrecTime,
										 	XBOOL				   *bHasFound,
										 	SYSTEMTIME_TIMEDATE   *pUtcTime)
{
	META_DEBUG_DEFINE_FUNC("MetaUtcGetUtcByShrecTime");

	int					res;
	int					osStatus;
	XULONG				i;
	xint64_t			temp64;
	xint64_t			shrecEndTime;
	int32_t				seconds;
	XULONG				msecDiff;
	XULONG				utcPhysicalOffset;
	XULONG				prevUtcPhysicalOffset;
	XULONG				shrecPhysicalOffset;
	META_STATUS			metaStatus;
	UTC_TIME_ENTRY	   *pLastTimeEntry;
	UTC_SHREC_ENTRY	   *pUtcShrecEntry;
	XBOOL 				bIsClosest;
	XBOOL				bIsShrecFound;
	XBOOL				bIsAfterEnd;
	XBOOL				bIsShrecRecording;
	XBOOL				bSemAcquired;
	char				fullPath[EMAXPATH];

#ifndef	META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64			hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer3);
#endif
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	bIsClosest	= XFALSE;
	*bHasFound	= XFALSE;
	bIsShrecFound = XFALSE;
	bIsAfterEnd	= XFALSE;
	bSemAcquired = XFALSE;
	bIsShrecRecording = XFALSE;
	pLastTimeEntry = NULL;
	pUtcShrecEntry = NULL;
	metaStatus = META_SUCCESS;
	shrecPhysicalOffset = 0U;
	/*
	  Cut the '\' if exists.
	*/
	metaUtcGeneratePath(directoryHandle, fullPath);

	META_PRINT_TRACE_2(
				 "Searching utc for"
				 "shrecTime[%s], shrecPath[%s]",
				 xint64ToHex(shrecTime, hex64Buffer),
				 fullPath);

	osStatus = NDS_OS_RequestSemaphore(UTCManager.metaUtcSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
			"NDS_OS_RequestSemaphore returned status %d!",
			osStatus);

		metaStatus = META_FAIL_RTOS;
	}
	else
	{
		bSemAcquired = XTRUE;
	}


	if (META_SUCCESS == metaStatus)
	{
		metaUtcGetShrecEntry(fullPath,
							 &bIsShrecFound,
							 &shrecPhysicalOffset,
							 NULL,
							 &pUtcShrecEntry);
	}

	if(		(META_SUCCESS == metaStatus)
		&&	(XTRUE == bIsShrecFound)
			/*
			  pUtcShrecEntry must be initialized if bIsShrecFound is XTRUE
			  We add this condition in order to eliminate lint error 614
			*/
		&&	(NULL != pUtcShrecEntry)
	  )
	{
		for(i=0U; 	(i<NUM_UTC_ENTRIES_PER_SHREC)
				 &&	(XFALSE == bIsClosest);
			i++)
		{
			utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);
			if(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime == 0U)
			{
				/*
				if the cache is empty don't try to calculate to prevent
				memory corruption
				*/
				if (0U == i)
				{
					bIsClosest = XTRUE;
				}
				break;
			}

			res = xint64_t_cmp(&shrecTime, &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].shrecTime);
			if(res < 0)
			{
				bIsClosest = XTRUE;

				if(i==0U)
				{
					/*
					  The requested time is before the first one exits in cache.
					*/
					*bHasFound = XFALSE;
					META_PRINT_TRACE_2(
								 "shrecTime[%s]"
								 " is less then the lowest entry in cache[%s]",
								 xint64ToHex(shrecTime, hex64Buffer),
								 xint64ToHex(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].shrecTime, hex64Buffer2));
				}
				else
				{
					/*
					  The requested time is between current and prev utc entries.
					*/
					*bHasFound = XTRUE;
					prevUtcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, (i-1U));
					*pUtcTime = pUtcShrecEntry->aUtcEntry[prevUtcPhysicalOffset].utcTime;

					/* the variables assignTimeOffset and assignTime have been initialized */
					/*lint -save -e645 */
					temp64 = xint64_t_sub(&shrecTime, &pUtcShrecEntry->aUtcEntry[prevUtcPhysicalOffset].shrecTime);
					/*lint +e645 */

					msecDiff = (XULONG)xint64_t_low(&temp64);
					seconds = (int32_t)((int32_t)msecDiff / (int32_t)1000);
					*pUtcTime += (SYSTEMTIME_TIMEDATE)seconds;

					META_PRINT_TRACE_4(
								 "shrecTime[%s]"
								 " is between entries [%s] and [%s],"
								 " returning computed UTCtime[%u]",
								 xint64ToHex(shrecTime, hex64Buffer),
								 xint64ToHex(pUtcShrecEntry->aUtcEntry[prevUtcPhysicalOffset].shrecTime, hex64Buffer2),
								 xint64ToHex(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].shrecTime, hex64Buffer3),
								 *pUtcTime);
				}
			}
			else if(res > 0)
			{
				/*
				  The requested time is bagger then the current, move forward.
				*/
				pLastTimeEntry = &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset];
				META_PRINT_TRACE_2(
							 "shrecTime[%s]"
							 " is smaller the current[%s], move forward"
							 " to the next entry in cache",
							 xint64ToHex(shrecTime, hex64Buffer),
							 xint64ToHex(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].shrecTime, hex64Buffer2));
			}
			else
			{
				/*
				  The requested time is exactly the current entry, return it.
				*/
				bIsClosest = XTRUE;
				*bHasFound = XTRUE;
				*pUtcTime = pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime;
				META_PRINT_TRACE_2(
							 "shrecTime[%s]"
							 " have been found in cache, returning its UTC value[%u]",
							 xint64ToHex(shrecTime, hex64Buffer),
							 *pUtcTime);
			}
		}

		if(		(bIsClosest == XFALSE)
				/*
				  pLastTimeEntry must be initialized if bIsClosest is XFALSE
				  We add this condition in order to eliminate lint error 614
				*/
			&&	(NULL != pLastTimeEntry)
		  )
		{
			/*
			  Since the latest utc's supposed to be in cache, and we have got
			  to the end of the cache, we need to check if this is an active recording
			  and if so to find out if requested time is after end of recorded content.
			*/
			metaStatus = metaUtcIsAfterEnd(directoryHandle,
										   shrecTime,
										   &bIsAfterEnd,
										   &bIsShrecRecording,
										   &shrecEndTime);
			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_WARN_1(
							"metaUtcIsAfterEnd"
							" failed, metaStatus[0x%x]",
							metaStatus);
			}

			if(META_SUCCESS == metaStatus)
			{
				*pUtcTime = pLastTimeEntry->utcTime;
				*bHasFound = XTRUE;

				if(bIsAfterEnd == XTRUE)
				{
					metaStatus = META_WARN_AFTER_END;
					if(bIsShrecRecording == XTRUE)
					{
						/*
						  When position required was after end, and this shrec is recording
						  we need to return the current end position of the recording.
						*/

						/* the variables assignTimeOffset and assignTime have been initialized */
						/*lint -save -e645 */
						temp64 = xint64_t_sub(&shrecEndTime, &pLastTimeEntry->shrecTime);
						/*lint +e645 */

						msecDiff = (XULONG)xint64_t_low(&temp64);
						seconds = (int32_t)((int32_t)msecDiff / (int32_t)1000);
						*pUtcTime += (SYSTEMTIME_TIMEDATE)seconds;
					}

					META_PRINT_DEBUG_3(
								 "shrecTime[%s]"
								 " is bigger then last shrecTime saved in"
								 "UTCcache[%s], retuning UTC[%u]"
								 " for shrec endTime, with AFTER_END warning",
								 xint64ToHex(shrecTime, hex64Buffer),
								 xint64ToHex(pLastTimeEntry->shrecTime, hex64Buffer2),
								 *pUtcTime);
				}
				else
				{
					/* the variables assignTimeOffset and assignTime have been initialized */
					/*lint -save -e645 */
					temp64 = xint64_t_sub(&shrecTime, &pLastTimeEntry->shrecTime);
					/*lint +e645 */

					msecDiff = (XULONG)xint64_t_low(&temp64);
					seconds = (int32_t)((int32_t)msecDiff / (int32_t)1000);
					*pUtcTime += (SYSTEMTIME_TIMEDATE)seconds;

					META_PRINT_DEBUG_2(
								 "shrecTime[%s]"
								 " is in scope of active recording shrec"
								 " retuning computed UTC[%u] saved in cache",
								 xint64ToHex(shrecTime, hex64Buffer),
								 *pUtcTime);

				}
			}
		}
	}

	if(XTRUE == bSemAcquired)
	{
		osStatus = NDS_OS_ReleaseSemaphore(UTCManager.metaUtcSem);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1(
				"MetaUtcGetUtcByShrecTime: NDS_OS_ReleaseSemaphore returned status %d!",
				osStatus);
			return(META_FAIL_RTOS);
		}
	}
	META_PRINT_TRACE_4(
		"shrecTime[%s]"
		" bHasFound=%d, utcTime=%u, metaStatus=%u",
		xint64ToHex(shrecTime, hex64Buffer),
		*bHasFound,
		*pUtcTime,
		metaStatus);

	return metaStatus;
}


/*===========================================================================*/
META_STATUS MetaUtcGetShrecTimeByUtc(META_FILE_DIR			directoryHandle,
									 		SYSTEMTIME_TIMEDATE		utcTime,
									 		XBOOL				   *bHasFound,
									 		xint64_t			   *pShrecTime)
{
	META_DEBUG_DEFINE_FUNC("MetaUtcGetShrecTimeByUtc");

	int					osStatus;
	XULONG				i;
	XULONG				seconds;
	xint64_t			msecDiff64;
	xint64_t			shrecEndTime;
	XULONG				utcPhysicalOffset;
	XULONG				prevUtcPhysicalOffset;
	XULONG				shrecPhysicalOffset;
	META_STATUS			metaStatus;
	UTC_TIME_ENTRY	   *pLastTimeEntry;
	UTC_SHREC_ENTRY	   *pUtcShrecEntry;
	xint64_t			requiredShrecTime;
	XBOOL 				bIsClosest;
	XBOOL				bIsShrecFound;
	XBOOL				bIsAfterEnd;
	XBOOL				bIsShrecRecording;
	XBOOL				bSemAcquired;
	char				fullPath[EMAXPATH];

#ifndef	META_NON_DEBUG
	META_HEX64			hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif



	bIsClosest	= XFALSE;
	bSemAcquired = XFALSE;
	*bHasFound	= XFALSE;
	bIsAfterEnd	= XFALSE;
	bIsShrecFound = XFALSE;
	bIsShrecRecording = XFALSE;
	pLastTimeEntry = NULL;
	pUtcShrecEntry = NULL;
	metaStatus = META_SUCCESS;
	shrecPhysicalOffset = 0U;
	/*
	  Cut the '\' if exists.
	*/
	metaUtcGeneratePath(directoryHandle, fullPath);


	META_PRINT_TRACE_2(
				 "Searching shrecTime for"
 				 " utc[%u] ,shrecPath[%s]",
				 utcTime,
				 fullPath);

	osStatus = NDS_OS_RequestSemaphore(UTCManager.metaUtcSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
			"NDS_OS_RequestSemaphore returned status %d!",
			osStatus);

		metaStatus = META_FAIL_RTOS;
	}
	else
	{
		bSemAcquired = XTRUE;
	}

	if (META_SUCCESS == metaStatus)
	{
		metaUtcGetShrecEntry(fullPath,
			&bIsShrecFound,
			&shrecPhysicalOffset,
			NULL,
			&pUtcShrecEntry);
	}

	if(		(META_SUCCESS == metaStatus)
		&&	(XTRUE == bIsShrecFound)
			/*
			  pUtcShrecEntry must be initialized if bIsShrecFound is XTRUE
			  We add this condition in order to eliminate lint error 614
			*/
		&&	(NULL != pUtcShrecEntry)

	  )
	{
		for(i=0U; 	(i<NUM_UTC_ENTRIES_PER_SHREC)
				 &&	(XFALSE == bIsClosest);
			i++)
		{
			utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);
			if(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime == 0U)
			{
				/*
					if the cache is empty don't try to calculate to prevent
					memory corruption
				*/
				if (0U == i)
				{
					bIsClosest = XTRUE;
				}
				break;
			}

			if(utcTime < pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime)
			{
				bIsClosest = XTRUE;

				if(i==0U)
				{
					/*
					  The requested time is before the first one exits in cache.
					*/
					*bHasFound = XFALSE;
					META_PRINT_TRACE_2(
								 "Utc[%u]"
								 " is less then the lowest entry in cache[%u]",
								 utcTime,
								 pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime);
				}
				else
				{
					/*
					  The requested time is between current and prev utc entries.
					*/
					*bHasFound = XTRUE;
					prevUtcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, (i-1U));
					*pShrecTime = pUtcShrecEntry->aUtcEntry[prevUtcPhysicalOffset].shrecTime;

					seconds = (utcTime - pUtcShrecEntry->aUtcEntry[prevUtcPhysicalOffset].utcTime);
					seconds *= 1000U;
					msecDiff64 = i32_to_xint64_t(0, seconds);

					*pShrecTime = xint64_t_add(pShrecTime, &msecDiff64);
					if(xint64_t_cmp(pShrecTime, &(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].shrecTime)) >= 0)
					{
						*pShrecTime = xint64_t_sub(&(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].shrecTime), &OneInt64);
						metaStatus = META_WARN_IN_APPEND_GAP;
					}


					META_PRINT_TRACE_4(
								 "Utc[%u]"
								 " is between entries A[%u] and B[%u],"
								 " returning computed shrecTime[%s]",
								 utcTime,
								 pUtcShrecEntry->aUtcEntry[prevUtcPhysicalOffset].utcTime,
								 pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime,
								 xint64ToHex(*pShrecTime, hex64Buffer));
				}
			}
			else if(utcTime > pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime)
			{
				/*
				  The requested time is bigger then the current, move forward.
				*/
				pLastTimeEntry = &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset];
				META_PRINT_TRACE_2(
							 "MetaUtcGetShrecTimeByUtc: utcTime[%u]"
							 " is smaller the current[%u], move forward"
							 " to the next entry in cache",
							 utcTime,
							 pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].utcTime);
			}
			else
			{
				/*
				  The requested time is exactly the current entry, return it.
				*/
				bIsClosest = XTRUE;
				*bHasFound = XTRUE;
				*pShrecTime = pUtcShrecEntry->aUtcEntry[utcPhysicalOffset].shrecTime;
				META_PRINT_TRACE_2(
							 "MetaUtcGetShrecTimeByUtc: utcTime[%u]"
							 " have been found in cache, returning its shrecTime[%s]",
							 utcTime,
							 xint64ToHex(*pShrecTime, hex64Buffer));
			}
		}

		if(		(bIsClosest == XFALSE)
				/*
				  pLastTimeEntry must be initialized if bIsClosest is XFALSE
				  We add this condition in order to eliminate lint error 614
				*/
			&&	(NULL != pLastTimeEntry)
		  )
		{
			/*
			  Since all latest utc supposed to be in cache, and we have get
			  closest till the end of utc array, the shrecTime is after end.
			*/
			requiredShrecTime = pLastTimeEntry->shrecTime;

			seconds = (utcTime - pLastTimeEntry->utcTime);
			seconds *= 1000U;
			msecDiff64 = i32_to_xint64_t(0, seconds);
			requiredShrecTime = xint64_t_add(&requiredShrecTime, &msecDiff64);

			metaStatus = metaUtcIsAfterEnd(directoryHandle,
										   requiredShrecTime,
										   &bIsAfterEnd,
										   &bIsShrecRecording,
										   &shrecEndTime);
			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_WARN_1(
							"MetaUtcGetShrecTimeByUtc : metaUtcIsAfterEd"
							" faild, metaStatus[0x%x]",
							metaStatus);
			}

			if(META_SUCCESS == metaStatus)
			{
				*bHasFound = XTRUE;
				if(bIsAfterEnd == XTRUE)
				{

					metaStatus = META_WARN_AFTER_END;
					if(bIsShrecRecording == XTRUE)
					{
						/*
						  When position required was after end, and thid shrec is recording
						  we need to return the current end position of the recording.
						*/

						*pShrecTime = shrecEndTime;
					}
					else
					{
						*pShrecTime = pLastTimeEntry->shrecTime;
					}

					META_PRINT_DEBUG_3(
								 "MetaUtcGetShrecTimeByUtc: utcTime[%u]"
								 " is bigger then last utcTime[%u],"
								 " retuning last shrecTime[%s]"
								 " saved in cache, with AFTER_END warning",
								 utcTime,
								 pLastTimeEntry->utcTime,
								 xint64ToHex(*pShrecTime, hex64Buffer));

				}
				else
				{
					*pShrecTime = requiredShrecTime;


					META_PRINT_DEBUG_2(
								 "MetaUtcGetShrecTimeByUtc: shrecTime[%s]"
								 " is in scope of active recording shrec"
								 " retuning computed UTC[%u] saved in cache",
								 xint64ToHex(*pShrecTime, hex64Buffer),
								 utcTime);

				}
			}
		}
	}

	if(XTRUE == bSemAcquired)
	{
		osStatus = NDS_OS_ReleaseSemaphore(UTCManager.metaUtcSem);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1(
				"MetaUtcGetShrecTimeByUtc : NDS_OS_ReleaseSemaphore returned status %d!",
				osStatus);
			return(META_FAIL_RTOS);
		}
	}

	META_PRINT_TRACE_4(
				"MetaUtcGetShrecTimeByUtc: utcTime=%u, shrecTime[%s]"
				" bHasFound=%d, metaStatus=%u",
				utcTime,
				xint64ToHex(*pShrecTime, hex64Buffer),
				*bHasFound,
				metaStatus);

	return metaStatus;
}




/******************** LOCAL FUNCTION IMPLEMENTATION ******************************/

/******************************************************************************
 *
 * fnSaveUtcEntryNotify -saving UTC and shrec given in cache
 *
 *
 * INPUTS
 *		masterConHandle		master context of the recording
 *		shrecTime			Shrec time of the given utc
 * 		pktNum				Packet number of the given utc
 *		pAnsiTimeData		Utc raw data
 *		dataLen				Data length of utc raw data
 *
 *
 ******************************************************************************/
static META_STATUS fnSaveUtcEntryNotify(META_CONTEXT   		masterConHandle,
							 	 		META_TIME			shrecTime,
							 	 		META_PACKET_NUM		pktNum,
							 	 		const void			*pAnsiTimeData,
							 	 		XULONG				dataLen)
{
	META_DEBUG_DEFINE_FUNC("fnSaveUtcEntryNotify");

	int						osStatus;
	META_STATUS 			metaStatus;
	XBOOL					bSemAcquired;


	bSemAcquired = XFALSE;
	metaStatus = META_SUCCESS;


	osStatus = NDS_OS_RequestSemaphore(UTCManager.metaUtcSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
			"fnSaveUtcEntryNotify: NDS_OS_RequestSemaphore returned status %d!",
			osStatus);

		metaStatus = META_FAIL_RTOS;
	}
	else
	{
		bSemAcquired = XTRUE;
	}

	metaStatus = metaUtcSaveUTCEntry(masterConHandle, shrecTime, pktNum, pAnsiTimeData, dataLen);
	if(META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
					 "fnSaveUtcEntryNotify : metaUtcSaveUTCEntry faild, "
					 " faild, mCon[0x%lx], metaStatus[0x%x]",
					 masterConHandle,
					 metaStatus);

	}

	if(XTRUE == bSemAcquired)
	{
		osStatus = NDS_OS_ReleaseSemaphore(UTCManager.metaUtcSem);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_2(
				"fnSaveUtcEntryNotify(0x%lx): NDS_OS_ReleaseSemaphore returned status %d!",
				masterConHandle,
				osStatus);
			return(META_FAIL_RTOS);
		}
	}

	return metaStatus;
}


/******************************************************************************
 *
 * metaUtcHandleRmoveFilesFromCache -Handle delete of shrec from cache *
 *
 * INPUTS
 *		fullPath		direcory path of the deleted shrec
 *
 *
 ******************************************************************************/
static void metaUtcHandleRmoveFilesFromCache(const char *fullPath)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("metaUtcHandleRmoveFilesFromCache");
#endif

	META_STATUS 		metaStatus;
	XBOOL				bIsShrecFound;
	XULONG				i;
	XULONG				shrecIndex;
	XULONG				shrecPhysicalOffset;
	XULONG				srcShrecPhysicalOffset;
	XULONG				dstShrecPhysicalOffset;
	UTC_SHREC_ENTRY	   *pUtcShrecEntry;


	bIsShrecFound = XFALSE;
	metaStatus = META_SUCCESS;
	srcShrecPhysicalOffset = 0U;
	dstShrecPhysicalOffset = 0U;

	META_PRINT_TRACE_1(
				 "metaUtcHandleRmoveFilesFromCache : have been called for shrecPath[%s]",
				 fullPath);

	/*
	  Search for the shrec in cache
	*/
	metaUtcGetShrecEntry(fullPath,
						&bIsShrecFound,
						&shrecPhysicalOffset,
						&shrecIndex,
						&pUtcShrecEntry);


	if(		(META_SUCCESS == metaStatus)
		&&	(XTRUE == bIsShrecFound)
	  )
	{
		/*
		  move up all other shrecs pointers in the cache.
		*/
		if(shrecIndex < (NUM_UTC_SHRECS_IN_CACHE-1U))
		{
			for(i=shrecIndex; i<=(NUM_UTC_SHRECS_IN_CACHE-2U); i++)
			{
				dstShrecPhysicalOffset = GET_SHREC_PHYSICAL_OFFSET(i);
				srcShrecPhysicalOffset = GET_SHREC_PHYSICAL_OFFSET((i+1U));

				UTCManager.aShrecEntryPointer[dstShrecPhysicalOffset] = UTCManager.aShrecEntryPointer[srcShrecPhysicalOffset];

				if(XFALSE == UTCManager.aShrecEntryPointer[dstShrecPhysicalOffset]->bIsEntryInUse)
				{
					break;
				}
			}

			/*
			  Set the deleted shrec pointer in the last poped up shrec pointer.
			*/
			UTCManager.aShrecEntryPointer[srcShrecPhysicalOffset] = pUtcShrecEntry;
		}
		else
		{
			/*
			  We need to remove the last shrec in cache,
			  so we don't need to pop up anything, only reseting etc...
			*/
			dstShrecPhysicalOffset = GET_SHREC_PHYSICAL_OFFSET(shrecIndex);
		}

		/*
		  Re-initialize firstShrecToRecord accordingly
		*/
		UTCManager.firstShrecToRecord = dstShrecPhysicalOffset;

		/*
		  Reset deleted entry in cache
		*/
		META_PRINT_TRACE_1(
			 		 "metaUtcHandleRmoveFilesFromCache : shrecPath[%s] have been deleted from cache",
			 		 (char*)fullPath);
		memset((void*)pUtcShrecEntry, 0, sizeof(UTC_SHREC_ENTRY));
	}

	metaUtcPrintCache();

	return;
}


/******************************************************************************
 *
 * metaUtcPerformGcStart -Delete utc entries from start of cache
 *
 * INPUTS
 *		pUtcShrecEntry		direcory path of the deleted shrec
 *		shrecPhysicalOffset		Physical offset of shrec in the array
 *		startGcLogicalOff		Logical utc start GC offset
 *		endGcLogicalOff		Logical utc end GC offset
 *
 *
 ******************************************************************************/
static void metaUtcPerformGcStart(UTC_SHREC_ENTRY	  *pUtcShrecEntry,
									   XULONG 			   shrecPhysicalOffset,
								 	   XULONG 			   startGcLogicalOff,
								 	   XULONG 			   endGcLogicalOff)
{
	META_DEBUG_DEFINE_FUNC("metaUtcPerformGcStart");

	XULONG				i;
	UTC_TIME_ENTRY	   *pUtcEntry;
	XULONG				numEntriesMoved;
	XULONG				utcPhysicalOffset;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
#endif

	numEntriesMoved = 0U;

	META_PRINT_TRACE_3(
		"metaUtcPerformGcStart : shrecPhysicalOffset=0x%lx, "
		" startGcLogicalOff = 0x%lx,  endGcLogicalOff=0x%lx ",
				 shrecPhysicalOffset,
				 startGcLogicalOff,
				 endGcLogicalOff);

	if (endGcLogicalOff > startGcLogicalOff)
	{
		if ( (endGcLogicalOff - startGcLogicalOff) > NUM_UTC_ENTRIES_PER_SHREC)
		{

			META_PRINT_ERROR_2(
				"metaUtcPerformGcStart : endGcLogicalOff=0x%lx is MUCH bigger than "
				" startGcLogicalOff = 0x%lx - NOT DOING GC OF UTC CACHE",
				 endGcLogicalOff,
				 startGcLogicalOff);

			return;
		}
	}

	if(startGcLogicalOff < endGcLogicalOff)
	{
		/*
		  NOTE - We have to keep the last utc that might be deleted in cache,
				since we need to suport utc conversion after that point.
		*/
		endGcLogicalOff--;

		/*
		  Perform the GC if needed
		*/

		for(i = startGcLogicalOff; i <= endGcLogicalOff; i++)
		{
			utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);

			pUtcEntry = &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset];
			META_PRINT_TRACE_4(
						 "metaUtcPerformGcStart : Utc[%u], shrecTime[%s]"
						 " packet[%s], have been deleted for shrecPath[%s]",
						 pUtcEntry->utcTime,
						 xint64ToHex(pUtcEntry->shrecTime, hex64Buffer),
						 xint64ToHex(pUtcEntry->pktNum, hex64Buffer2),
						 pUtcShrecEntry->dirFullPath);

			/*
			  just erase the copied entry from the top
			*/
			memset((void*)pUtcEntry, 0, sizeof(UTC_TIME_ENTRY));

			numEntriesMoved++;
		}

		/*
		  Re-initialize firstValidEntry field accordingly.
		*/
		pUtcShrecEntry->firstValidEntry = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset,(startGcLogicalOff+numEntriesMoved));
	}
}


/******************************************************************************
 *
 * metaUtcPerformGcStart -Delete utc entries from end of cache
 *
 * INPUTS
 *		pUtcShrecEntry		direcory path of the deleted shrec
 *		shrecPhysicalOffset		Physical offset of shrec in the array
 *		startGcLogicalOff		Logical utc start GC offset
 *
 *
 ******************************************************************************/
static void metaUtcPerformGcEnd(UTC_SHREC_ENTRY	  *pUtcShrecEntry,
									  XULONG 			   shrecPhysicalOffset,
									  XULONG 			   startGcLogicalOff)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("metaUtcPerformGcEnd");
#endif

	XULONG				i;
	UTC_TIME_ENTRY	   *pUtcEntry;
	XULONG				utcPhysicalOffset;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
#endif

	for(i = startGcLogicalOff; i < NUM_UTC_ENTRIES_PER_SHREC; i++)
	{
		utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);
		pUtcEntry = &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset];

		if(pUtcEntry->utcTime == UTC_INVALID_VAL)
		{
			break;
		}
		else
		{
			META_PRINT_TRACE_4(
						 "metaUtcPerformGcEnd : Utc[%u], shrecTime[%s]"
						 " packet[%s], have been deleted for shrecPath[%s]",
						 pUtcEntry->utcTime,
						 xint64ToHex(pUtcEntry->shrecTime, hex64Buffer),
						 xint64ToHex(pUtcEntry->pktNum, hex64Buffer2),
						 pUtcShrecEntry->dirFullPath);

			memset((void*)pUtcEntry, 0, sizeof(UTC_TIME_ENTRY));
		}
	}

	/*
	  Re-initialize firstUtcToRecord field accordingly.
	*/
	pUtcShrecEntry->firstUtcToRecord = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, startGcLogicalOff);
}


/******************************************************************************
 *
 * metaUtcPerformGcStart -Delete utc entries from middle of cache
 *
 * INPUTS
 *		pUtcShrecEntry		direcory path of the deleted shrec
 *		shrecPhysicalOffset		Physical offset of shrec in the array
 *		startGcLogicalOff		Logical utc start GC offset
 *		endGcLogicalOff		Logical utc end GC offset
 *
 *
 ******************************************************************************/
static void metaUtcPerformGcMiddle(UTC_SHREC_ENTRY	  *pUtcShrecEntry,
									   XULONG 			   shrecPhysicalOffset,
								 	   XULONG 			   startGcLogicalOff,
								 	   XULONG 			   endGcLogicalOff)
{
	META_DEBUG_DEFINE_FUNC("metaUtcPerformGcMiddle");

	XULONG				i;
	XULONG				j;
	UTC_TIME_ENTRY	   *pUtcEntry;
	XULONG				numEntriesMoved;
	XULONG				srcUtcPhysicalOffset;
	XULONG				dstUtcPhysicalOffset;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	numEntriesMoved = 0U;

			META_PRINT_TRACE_3(
				"metaUtcPerformGcMiddle : shrecPhysicalOffset=0x%lx, "
				" startGcLogicalOff = 0x%lx,  endGcLogicalOff=0x%lx ",
						 shrecPhysicalOffset,
						 startGcLogicalOff,
						 endGcLogicalOff);

	/*
	  NOTE - We have to keep the last utc that might be deleted in cache,
			since we need to suport utc conversion after that point.
	*/
	endGcLogicalOff--;


	if (endGcLogicalOff > startGcLogicalOff)
	{
		if ( (endGcLogicalOff - startGcLogicalOff) > NUM_UTC_ENTRIES_PER_SHREC)
		{

			META_PRINT_ERROR_2(
				"metaUtcPerformGcMiddle : endGcLogicalOff=0x%lx is MUCH bigger than "
				" startGcLogicalOff = 0x%lx - NOT DOING GC OF UTC CACHE",
				 endGcLogicalOff,
				 startGcLogicalOff);

			return;
		}
	}

	if(startGcLogicalOff <= endGcLogicalOff)
	{
		for(i = startGcLogicalOff; i <= endGcLogicalOff; i++)
		{
			dstUtcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);

			/*
			  we also need to erase the GC'ed entries
			*/
			memset((void*)&pUtcShrecEntry->aUtcEntry[dstUtcPhysicalOffset], 0, sizeof(UTC_TIME_ENTRY));
		}

		/*
		  Copy entries from tail.
		*/
		j = startGcLogicalOff;
		for(i = (endGcLogicalOff+1U);
			i < NUM_UTC_SHRECS_IN_CACHE;
			++i)
		{
			dstUtcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, j);
			srcUtcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);

			/*
				if we get to the last entry then stop copying
			 */
			if (srcUtcPhysicalOffset == pUtcShrecEntry->firstUtcToRecord)
			{
				break;
			}

			pUtcEntry = &pUtcShrecEntry->aUtcEntry[dstUtcPhysicalOffset];

			META_PRINT_TRACE_4(
						 "metaUtcPerformGcMiddle : Utc[%u], shrecTime[%s]"
						 " packet[%s], have been deleted for shrecPath[%s]",
						 pUtcEntry->utcTime,
						 xint64ToHex(pUtcEntry->shrecTime, hex64Buffer),
						 xint64ToHex(pUtcEntry->pktNum, hex64Buffer2),
						 pUtcShrecEntry->dirFullPath);

			/*
			  Copy current entry
			*/
			memcpy((void*)pUtcEntry,
				   (void*)&pUtcShrecEntry->aUtcEntry[srcUtcPhysicalOffset],
				   sizeof(UTC_TIME_ENTRY));

			/*
			  we also need to erase the copied entry from the top
			*/
			memset((void*)&pUtcShrecEntry->aUtcEntry[srcUtcPhysicalOffset], 0, sizeof(UTC_TIME_ENTRY));

			numEntriesMoved++;
			++j;
		}

		/*
		  Re-initialize firstUtcToRecord field accordingly.
		*/
		pUtcShrecEntry->firstUtcToRecord = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset,(startGcLogicalOff+numEntriesMoved));
	}
}


/******************************************************************************
 *
 * metaUtcHandleGc -remove utc entries from cache, according to the given GC'ed bounds
 *
 *
 * INPUTS
 *		masterConHandle		master context of the recording
 *		startPacket			Packet number where gc srarts
 * 		endPacket			Packet number where gc ends
 *
 *
 ******************************************************************************/
static void metaUtcHandleGc(META_CONTEXT   		masterConHandle,
								 META_PACKET_NUM		startPacket,
								 META_PACKET_NUM		endPacket,
								 XBOOL					bIsGcDueToTruncate)
{
	META_DEBUG_DEFINE_FUNC("metaUtcHandleGc");

	int					osStatus;
	META_STATUS 		metaStatus;
	xint64_t			xiStartPacket;
	xint64_t			xiEndPacket;
	XBOOL				bIsShrecFound;
	XBOOL				bSemAcquired;
	XBOOL				bSaveEndEntry;
	XBOOL				bFoundUtcEntry;
	XULONG				shrecPhysicalOffset;
	XULONG				utcPhysicalOffset;
	XULONG				startGcLogicalOff;
	XULONG				endGcLogicalOff;
	XULONG				endGcPhysicalOffset;
	XULONG				lastUtcPhysicalOffset;
	XULONG				i;
	META_PACKET_NUM		endOfContentPktNum;
	META_TIME			endOfContentAbsTime;
	UTC_TIME_ENTRY	   *pUtcEntry;
	UTC_SHREC_ENTRY	   *pUtcShrecEntry;
	char				fullPath[EMAXPATH];
	MASTER_CONTEXT_INFO	masterConInfo;

#ifdef META_FULL_MODULE_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
#endif


	metaStatus = META_SUCCESS;
	bSemAcquired = XFALSE;
	bIsShrecFound = XFALSE;
	startGcLogicalOff = META_UTC_INVALID_OFFSET;
	endGcLogicalOff = META_UTC_INVALID_OFFSET;
	pUtcShrecEntry = NULL;
	shrecPhysicalOffset = 0U;
	bSaveEndEntry = XFALSE;
	bFoundUtcEntry = XFALSE;

	/* We don't need the functions' return value, so we ignore it */
	/*lint -save -e534 */
	XI64_to_xint64_t(&startPacket, &xiStartPacket);
	XI64_to_xint64_t(&endPacket, &xiEndPacket);
	/*lint +e534 */

	memset((void*)fullPath, 0, sizeof(fullPath));

	osStatus = NDS_OS_RequestSemaphore(UTCManager.metaUtcSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
			"metaUtcHandleGc: NDS_OS_RequestSemaphore returned status %d!",
			osStatus);

		metaStatus = META_FAIL_RTOS;
	}
	else
	{
		bSemAcquired = XTRUE;
	}


	if(META_SUCCESS == metaStatus)
	{
		metaStatus = MetaGetShrecPath(masterConHandle,
									  fullPath);

		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_1(
						 "metaUtcHandleGc : MetaGetShrecPath failed,"
						 " metaStatus[0x%x]",
						 metaStatus);
		}
		else
		{
			/*
			  Cut the '\' if exists.
			*/
			/*lint -save -e923 */
			metaUtcGeneratePath((META_FILE_DIR)fullPath, fullPath);
			/*lint +e923 */

		}
	}

	if(META_SUCCESS == metaStatus)
	{
		/*
		  Search for the shrec in cache
		*/
		META_PRINT_TRACE_4(
					 "metaUtcHandleGc : shrecPath[%s]"
					 "startPacket[%s], endPacket[%s]"
					 "bIsGcDueToTruncate = %s",
					 fullPath,
					 xint64ToHex(xiStartPacket, hex64Buffer),
					 xint64ToHex(xiEndPacket, hex64Buffer2),
					 (bIsGcDueToTruncate == XTRUE)?"XTRUE":"XFALSE");

		metaUtcGetShrecEntry(fullPath,
					 		 &bIsShrecFound,
							 &shrecPhysicalOffset,
							 NULL,
							 &pUtcShrecEntry);
	}


	if(		(META_SUCCESS == metaStatus)
		&&	(XTRUE == bIsShrecFound)
			/*
			  pUtcShrecEntry must be initialized if bIsShrecFound is XTRUE
			  We add this condition in order to eliminate lint error 614
			*/
		&&	(NULL != pUtcShrecEntry)

	  )
	{
		/*
		  Check for cache bounderies.
		*/
		utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, 0U);
		pUtcEntry = &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset];
		if(xint64_t_cmp(&xiEndPacket, &pUtcEntry->pktNum) >= 0)
		{
			/*
			  Search for the start utc entry of the GC request
			*/
			for(i=0U; i < NUM_UTC_ENTRIES_PER_SHREC && !bFoundUtcEntry ; i++)
			{
				utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);
				pUtcEntry = &(pUtcShrecEntry->aUtcEntry[utcPhysicalOffset]);
				META_PRINT_TRACE_4(
							 "shrecPath[%s] "
							 "i = %d, pUtcEntry->utcTime[%d], pUtcEntry->pktNum[%s]",
							 fullPath,
							 i,
							 pUtcEntry->utcTime,
							 xint64ToHex(pUtcEntry->pktNum, hex64Buffer));

				if(UTC_INVALID_VAL == pUtcEntry->utcTime)
				{
					bFoundUtcEntry=XTRUE;
				}
				else
				{
					if(xint64_t_cmp(&xiStartPacket, &pUtcEntry->pktNum) <= 0)
					{
						if(xint64_t_cmp(&xiEndPacket, &pUtcEntry->pktNum) < 0)
						{
							/*
							  When BOTH - startPacket and endPacket of the GC request
							  is between TWO ADJACENT entries,
							  we don'y have entries to delete.
							*/
							startGcLogicalOff = META_UTC_INVALID_OFFSET;
						}
						else
						{
							startGcLogicalOff = i;
						}

						bFoundUtcEntry=XTRUE;
					}
				}
			}

			if(META_UTC_INVALID_OFFSET != startGcLogicalOff)
			{
				/*
				  Find out the last valid utc, in order to verify later which part
				  of the shrec entries we are intended to delete (start/middle/end).
				*/
				metaUtcGetLastValidUtcInShrec(pUtcShrecEntry, &lastUtcPhysicalOffset);
				META_PRINT_TRACE_2(
							 "shrecPath[%s] "
							 "LastUtcPktNum[%s]",
							 fullPath,
							 xint64ToHex(pUtcShrecEntry->aUtcEntry[lastUtcPhysicalOffset].pktNum, hex64Buffer));

				/*
				  Search for end utc entry of the GC request
				*/
				if(!MetaUtlTestInvalidUI64(&endPacket))
				{
					/*
					  Search for end-entry for deletion
					  from start-entry have been found for deletion.
					*/
					bFoundUtcEntry=XFALSE;
					for(i = startGcLogicalOff; (i < NUM_UTC_ENTRIES_PER_SHREC) && (!bFoundUtcEntry) ; i++)
					{
						utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, i);
						pUtcEntry = &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset];
						META_PRINT_TRACE_4(
									 "shrecPath[%s] "
									 "i = %d, pUtcEntry->utcTime[%d], pUtcEntry->pktNum[%s]",
									 fullPath,
									 i,
									 pUtcEntry->utcTime,
									 xint64ToHex(pUtcEntry->pktNum, hex64Buffer));
						if(UTC_INVALID_VAL == pUtcEntry->utcTime)
						{
							break;
						}
						else
						{
							if(xint64_t_cmp(&pUtcEntry->pktNum, &xiEndPacket) <= 0)
							{
								/*
								  Re-mark last entry for deletion.
								*/
								endGcLogicalOff = i;
							}
							else
							{
								bFoundUtcEntry=XTRUE;
							}
						}
					}
				}

				/*
				  endGcLogicalOff might be META_UTC_INVALID_OFFSET, in case of GC
				  at the end of the shrec (endPacket is invalid.)
				*/
				if(endGcLogicalOff == META_UTC_INVALID_OFFSET)
				{
					endGcPhysicalOffset = lastUtcPhysicalOffset;
				}
				else
				{
					endGcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, endGcLogicalOff);
				}

				if(		(startGcLogicalOff == 0U)
					&&	(endGcPhysicalOffset == lastUtcPhysicalOffset)
						/*
						  If we got here from truncate that happens during FREE
						  (MetaMstTruncateByPacket) to pkt 0, we want to call
						  metaUtcHandleRmoveFilesFromCache even though
						  bActiveRecording will still be true (it is set to FALSE
						  only during Close).
						*/
					&&	(	(pUtcShrecEntry->bActiveRecording == XFALSE)
						 || (bIsGcDueToTruncate == XTRUE)
						)
				  )
				{
					META_PRINT_DEBUG_0(
						"Calling metaUtcHandleRmoveFilesFromCache");

					/*
					  In case all entries intended to be deleted, we will remove the shrec from cache
					*/
					metaUtcHandleRmoveFilesFromCache(fullPath);
				}
				else
				{
					/*
					  We have few entries to delete
					*/
					if(startGcLogicalOff == 0U)
					{
						/*
						  GC requested from the start of cache.
						*/
						META_PRINT_DEBUG_0(
							"Calling metaUtcPerformGcStart");

						metaUtcPerformGcStart(pUtcShrecEntry, shrecPhysicalOffset, startGcLogicalOff, endGcLogicalOff);
					}
					else if(	(	(endGcLogicalOff == META_UTC_INVALID_OFFSET)
								 ||	(endGcPhysicalOffset == lastUtcPhysicalOffset)
								)
								/*
								  In case of active recording which came from GC, we have
								  to leave the last utc, so it will be handled as middle gc.
								  If we got here from truncate that happens during FREE
								  (MetaMstTruncateByPacket), we want to call
								  metaUtcPerformGcEnd even though bActiveRecording will
								  still be true (it is set to FALSE only during Close).
								*/
							&&  (	(pUtcShrecEntry->bActiveRecording == XFALSE)
								 ||	(bIsGcDueToTruncate == XTRUE)
								)
						    )
					{
						META_PRINT_DEBUG_0(
							"Calling metaUtcPerformGcEnd");


						/*
						  GC requested was from middle to end of utc cache.
						*/
						metaUtcPerformGcEnd(pUtcShrecEntry, shrecPhysicalOffset, startGcLogicalOff);

						/*
						  CQ139383 - Since we are deleting the end entry, we need to save an entry
						  			for the end of content after the GC applied.
						  			Raise a flag in order to save an entry later.
						*/
						bSaveEndEntry = XTRUE;
					}
					else
					{
						/*
						  GC requested is from the middle of the cache.
						*/
						META_PRINT_DEBUG_0(
							"calling metaUtcPerformGcMiddle");

						metaUtcPerformGcMiddle(pUtcShrecEntry, shrecPhysicalOffset, startGcLogicalOff, endGcLogicalOff);
					}
				}

				metaUtcPrintCache();
			}
		}
	}


	/*
	  CQ139383 - Save end of content entry if we needed
	*/
	if(XTRUE == bSaveEndEntry)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_1(
						"metaUtcHandleGc : MetaUtlGetMasterContextInfo"
						" faild, metaStatus[0x%x]",
						metaStatus);
		}

		if(META_SUCCESS == metaStatus)
		{
			XI64Sub(&endOfContentPktNum,
					&startPacket,
					&One64);

			metaStatus = MetaIndexGetTime(masterConInfo.playConHandle,
										  endOfContentPktNum,
										  &endOfContentAbsTime);
			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(
							 "metaUtcHandleGc : MetaIndexGetTime"
							 " faild, playCon[0x%lx], metaStatus[0x%x]",
							 masterConInfo.playConHandle,
							 metaStatus);
			}
		}

		if(META_SUCCESS == metaStatus)
		{
			/* the variables endOfContentAbsTime and endOfContentPktNum were initialized */
			/*lint -save -e645 -e644 */
			metaStatus = metaUtcSaveUTCEntry(masterConHandle,
											 endOfContentAbsTime,
											 endOfContentPktNum,
											 NULL,
											 0U);
			/*lint +e645 +e644 */
			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(
							 "metaUtcHandleGc : metaUtcSaveUTCEntry"
							 " faild, mCon[0x%lx], metaStatus[0x%x]",
							 masterConHandle,
							 metaStatus);
			}
			else
			{
				metaUtcPrintCache();
			}
		}
	}

	if(XTRUE == bSemAcquired)
	{
		osStatus = NDS_OS_ReleaseSemaphore(UTCManager.metaUtcSem);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_2(
				"metaUtcHandleGc(0x%lx): NDS_OS_ReleaseSemaphore returned status %d!",
				masterConHandle,
				osStatus);
			/*
			TBD
			*/
			/*return(META_FAIL_RTOS);*/
		}
	}

	return;
}


/******************************************************************************
 *
 * fnTruncateNotify -notification function for triggering metaUtcHandleGc
 * 				  due to truncation in shrec
 *
 *
 * INPUTS
 *		masterConHandle		master context of the recording
 *		lastPacket			last packet of shrec after truncation
 *
 *
 ******************************************************************************/
static void fnTruncateNotify(META_CONTEXT   		masterConHandle,
							   META_PACKET_NUM		lastPacket)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("fnTruncateNotify");
#endif

	META_PACKET_NUM		endPacket;
	META_PACKET_NUM		startPacketForGc;

	MetaUtlSetInvalidUI64(&endPacket);

	/*
		Since metaUtcHandleGc function is called, and the startPacket for
		GC is inclusive, we need to add 1 to lastPacket before passing
		it as startPacket of GC since lastPacket in truncate is the last
		packet kept before the truncate.
	*/

	XI64Add(&startPacketForGc, &lastPacket, &One64);

	META_PRINT_TRACE_0("fnTruncateNotify calling metaUtcHandleGc");
	metaUtcHandleGc(masterConHandle, startPacketForGc, endPacket, XTRUE);

	return;
}

/******************************************************************************
 *
 * fnTruncateNotify -notification function for triggering metaUtcHandleGc
 * 				  due to GC performed in shrec
 *
 *
 * INPUTS
 *		masterConHandle		master context of the recording
 *		startGcPacket			start packet of GC'ed area	(inclusive)
 *		endGcPacket			end packet of GC'ed area 	(inclusive)
 *
 *
 ******************************************************************************/
static void fnGcNotify	(META_CONTEXT			masterConHandle,
						 META_PACKET_NUM		startGcPacket,
						 META_PACKET_NUM		endGcPacket)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("fnGcNotify");
#endif

	META_PRINT_TRACE_0( "fnGcNotify calling metaUtcHandleGc");
	metaUtcHandleGc(masterConHandle, startGcPacket, endGcPacket, XFALSE);

	return;
}


/******************************************************************************
 *
 * fnDeleteFiles -notification function for triggering deletion of shrec's
 * 			    from cache.
 *
 *
 * INPUTS
 *		directoryHandle		direcory path of the deleted shrec
 *
 *
 ******************************************************************************/
static void fnDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("fnDeleteFiles");

	int 				osStatus;
	XBOOL				bSemAcquired;
	char				fullPath[EMAXPATH];

	bSemAcquired = XFALSE;

	/*
	  Cut the '\' if exists.
	*/
	metaUtcGeneratePath(directoryHandle, fullPath);

	osStatus = NDS_OS_RequestSemaphore(UTCManager.metaUtcSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
			"fnDeleteFiles: NDS_OS_RequestSemaphore returned status %d!",
			osStatus);

	}
	else
	{
		bSemAcquired = XTRUE;
	}

	metaUtcHandleRmoveFilesFromCache(fullPath);

	if(XTRUE == bSemAcquired)
	{
		osStatus = NDS_OS_ReleaseSemaphore(UTCManager.metaUtcSem);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1(
				"fnDeleteFiles: NDS_OS_ReleaseSemaphore returned status %d!",
				osStatus);
			/*
			TBD
			*/
			/*return(META_FAIL_RTOS);*/

		}
	}

	return;
}



/******************************************************************************
 *
 * metaUtcIsAfterEnd -- checking if given shrec time is beyond EOF
 *
 * This function is called in order to verify if given shrec time is beyond EOF.
 *
 * INPUTS
 *		fullPath		Full path of shrec directory
 *		shrecTime			Shrec time to check
 *
 * OUTPUTS
 *		bIsAfterEnd			Is shrec time is beyond EOF
 *		bIsActiveRecording		Is this shrec is active recording
 *		pEndShrecTime		In case this shrec is active recording,
 *							EOF shrec time will be set.
 *
 ******************************************************************************/
static META_STATUS metaUtcIsAfterEnd(META_FILE_DIR directoryHandle,
							  xint64_t shrecTime,
							  XBOOL *bIsAfterEnd,
							  XBOOL *bIsActiveRecording,
							  xint64_t *pEndShrecTime )
{
	META_DEBUG_DEFINE_FUNC("metaUtcIsAfterEnd");

	META_STATUS				metaStatus;
	META_CONTEXT	    	masterConHandle;
	MASTER_CONTEXT_INFO     masterConInfo;
	META_TIME				endTime;

#ifndef	META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = MetaFilesGetMasterContext((META_FILE_DIR)directoryHandle, &masterConHandle);
	if(META_SUCCESS != metaStatus)
	{
		/*
		  No active record for this directory, so the last UTC we have in cache is the last one,
		  and the given time is after end.
		*/
		*bIsAfterEnd = XTRUE;
		*bIsActiveRecording = XFALSE;

		META_PRINT_TRACE_1(
					 "metaUtcIsAfterEnd : MetaFilesGetMasterContext returned"
					 "an error which means there was no active record for"
					 "directory[%s], bIsAfterEnd=XTRUE",
					 directoryHandle);

		metaStatus = META_SUCCESS;
	}
	else
	{
		/*
		  We have an active master context for the given directory
		  so we need to check if their is ana active recording on it.
		*/

		META_PRINT_TRACE_2(
					 "metaUtcIsAfterEnd : MetaFilesGetMasterContext returns"
 					 "masterConHandle[0x%lx] for directory[%s]",
					 masterConHandle,
					 directoryHandle);

		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_WARN_1(
						"metaUtcIsAfterEnd : MetaUtlGetMasterContextInfo"
						" faild, metaStatus[0x%x]",
						metaStatus);
		}

		if(META_SUCCESS == metaStatus)
		{
			if(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
			{
				/*
				  We have an active recording for the given directotry.
				  So we need to check if given time is after end.
				*/

				*bIsActiveRecording = XTRUE;

				/*
				  Retrieve end position of the recording
				*/
				metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(	masterConHandle,
																			NULL,
																			&endTime);

				if	(META_SUCCESS != metaStatus)
				{
					META_PRINT_WARN_1(
								"MetaIndexGetLastRecordedPacketAndTimeByMaster faild metaStatus[0x%x]",
								metaStatus);
				}

				if	(META_SUCCESS == metaStatus)
				{
					/* We don't need the functions' return value, so we ignore it */
					/*lint -save -e534 */
					XI64_to_xint64_t(&endTime, pEndShrecTime);
					/*lint +e534 */

					if(xint64_t_cmp(&shrecTime, pEndShrecTime) > 0)
					{
						*bIsAfterEnd = XTRUE;

						META_PRINT_DEBUG_2(
									 "metaUtcIsAfterEnd : shrecTime[%s]"
									 " is bigger then last time recorded[%s]"
									 " bIsAfterEnd=XTRUE",
									 xint64ToHex(shrecTime, hex64Buffer),
									 xint64ToHex(*pEndShrecTime, hex64Buffer2));
					}
					else
					{
						*bIsAfterEnd = XFALSE;

						META_PRINT_DEBUG_2(
									 "metaUtcIsAfterEnd : shrecTime[%s]"
									 " is NOT bigger then last time recorded[%s]"
									 " bIsAfterEnd=XFALSE",
									 xint64ToHex(shrecTime, hex64Buffer),
									 xint64ToHex(*pEndShrecTime, hex64Buffer2));
					}
				}
			}
			else
			{
				/*
				  The master context wasn't opened for recording
				  so the last UTC we have in cache, is the last one
				  and the given time is after end.
				*/
				*bIsAfterEnd = XTRUE;
				*bIsActiveRecording = XFALSE;

				META_PRINT_TRACE_1(
							 "metaUtcIsAfterEnd : actionType of master context"
							 " have record bit set to zero. directory[%s],"
							 " bIsAfterEnd=XTRUE",
							 directoryHandle);
			}
		}
	}

	return metaStatus;
}

static void	metaUtcGeneratePath(META_FILE_DIR    directoryHandle, char	*fullPath)
{
	char		*pSlash;

	/*lint -save -e923 */
	strcpy(fullPath, (char*)directoryHandle);
	/*lint +e923 */
	pSlash = strstr(fullPath, "\\");
	if(pSlash)
	{
		*pSlash = '\0';
	}
}


/******************************************************************************
*
* metaUtcGetShrecEntry -- return the given shrec entry and offset.
*
* INPUTS
*		fullPath		Full path of shrec directory
*		shrecTime			Shrec time to check
*
* OUTPUTS
*		pbShrecFound			Is shrec found
*		pShrecPhysicalOffset		physical offset in the array
*		ShrecLogicalOff		logical offset in the array
*		ppUtcShrecEntry		pointer to the shrec in cache
*
******************************************************************************/
static void metaUtcGetShrecEntry(const char	    *fullPath,
									  XBOOL				*pbShrecFound,
									  XULONG			*pShrecPhysicalOffset,
									  XULONG			*pShrecLogicalOff,
									  UTC_SHREC_ENTRY  **ppUtcShrecEntry)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("metaUtcGetShrecEntry");
#endif

	XUSHORT				i;
	UTC_SHREC_ENTRY		*pUtcShrecEntry;

	*pbShrecFound = XFALSE;

	for(i=0U;
		(	(i<NUM_UTC_SHRECS_IN_CACHE)
		&&	 (XFALSE == *pbShrecFound)
		);
		i++)
	{
		if (NULL != pShrecLogicalOff)
		{
			*pShrecLogicalOff = i;
		}
		*pShrecPhysicalOffset   = GET_SHREC_PHYSICAL_OFFSET(i);
		pUtcShrecEntry = UTCManager.aShrecEntryPointer[*pShrecPhysicalOffset];

		if(XFALSE == (pUtcShrecEntry->bIsEntryInUse))
		{
			break;
		}

		if(0 == strcmp(fullPath, pUtcShrecEntry->dirFullPath))
		{
			/*
			We have found the appropriate shrec in the cache,
			search for the time in the UTC array.
			*/

			META_PRINT_TRACE_2(
				"metaUtcGetShrecEntry: shrec[%s] found"
				" in gUtcShrecNodes[%d]",
				pUtcShrecEntry->dirFullPath,
				i);

			*pbShrecFound = XTRUE;
			*ppUtcShrecEntry = pUtcShrecEntry;
		}
	}
}


/******************************************************************************
*
* metaUtcGetShrecEntry -- return the last valid utc entry physical  offset
*					      for a given shrec entry.
*
* INPUTS
*		pUtcShrecEntry		A shrec entry
* OUTPUTS
*		pLastUtcPhysicalOffset	Physical offset for the last valid utc entry for the given shrec
*
******************************************************************************/
static void metaUtcGetLastValidUtcInShrec(
						UTC_SHREC_ENTRY const * const	pUtcShrecEntry,
						XULONG						   *pLastUtcPhysicalOffset)
{
	if(pUtcShrecEntry->firstUtcToRecord == 0U)
	{
		/*
		  The last valid utc entry, is the last one in the array.
		*/
		*pLastUtcPhysicalOffset = (NUM_UTC_ENTRIES_PER_SHREC-1U);
	}
	else
	{
		/*
		  The last valid utc entry, is the one exist before firstUtcToRecord.
		*/
		*pLastUtcPhysicalOffset = (pUtcShrecEntry->firstUtcToRecord-1U);
	}
}


/******************************************************************************
 *
 * metaUtcSaveUTCEntry - saving UTC and shrec given in cache
 *
 *
 * INPUTS
 *		masterConHandle		master context of the recording
 *		shrecTime			Shrec time of the given utc
 * 		pktNum				Packet number of the given utc
 *		pAnsiTimeData		Utc raw data
 *		dataLen				Data length of utc raw data
 *
 *
 ******************************************************************************/
static META_STATUS metaUtcSaveUTCEntry(META_CONTEXT   		masterConHandle,
							 	 	   META_TIME			shrecTime,
							 	 	   META_PACKET_NUM		pktNum,
							 	 	   const void			*pAnsiTimeData,
							 	 	   XULONG				dataLen)
{
	META_DEBUG_DEFINE_FUNC("metaUtcSaveUTCEntry");

	XULONG					shrecPhysicalOffset;
	SYSTEMTIME_TIMEDATE		Utc;
	META_STATUS 			metaStatus;
	UTC_SHREC_ENTRY	   	   *pUtcShrecEntry;
	UTC_TIME_ENTRY		   *pLastRecorded;
	XBOOL					bIsShrecFound;
	char					fullPath[EMAXPATH];
	UTC_TIME_ENTRY		   *pUtcEntry;
	xint64_t				temp64;
	xint64_t				pktXint64;
	xint64_t				shrecTimeXint64;
	XULONG					msecDiff;
	XULONG					seconds;
	int						pktCmp;
	int						shrecTimeCmp;
	XBOOL					bReplaceEntry;
	XULONG					lastUtcPhysicalOffset;
#ifndef	META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer1;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	pUtcShrecEntry = NULL;
	bIsShrecFound = XFALSE;
	Utc = UTC_INVALID_VAL;
	bReplaceEntry = XFALSE;

	XI64_to_xint64_t(&pktNum, &pktXint64);
	XI64_to_xint64_t(&shrecTime, &shrecTimeXint64);

	metaStatus = MetaGetShrecPath(masterConHandle,
								  fullPath);

	if(META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_1(
					 "metaUtcSaveUTCEntry : MetaGetShrecPath failed,"
					 " metaStatus[0x%x]",
					 metaStatus);
	}
	else
	{
		/*
		  Cut the '\' if exists.
		*/
		/*lint -save -e923 */
		metaUtcGeneratePath((META_FILE_DIR)fullPath, fullPath);
		/*lint +e923 */
	}

	if (META_SUCCESS == metaStatus)
	{
		metaUtcGetShrecEntry(fullPath,
			&bIsShrecFound,
			&shrecPhysicalOffset,
			NULL,
			&pUtcShrecEntry);


		if(bIsShrecFound == XFALSE)
		{
			/*
			  We will create a new shrec in the cache only for REAL utc entry
			*/
			if(NULL != pAnsiTimeData)
			{
				/*
				  Shrec wasn't found, save the given shrec in the cache
				  (oldest one will poped up if needed)
				*/
				if(		(UTCManager.firstShrecToRecord == UTCManager.firstValidEntry)
					&&	(XTRUE == UTCManager.aShrecEntryPointer[UTCManager.firstValidEntry]->bIsEntryInUse)
				  )
				{
					INCREMENT_SHREC_ENTRY_CYCLIC(UTCManager.firstValidEntry);
					/*
						if the entry that we are going to pop is currentlly recording
						so leave it in cache and pop the next one - we will actually leave it
						on the end of the queue - assuming there are only 2SR no need to check
						if the next one is recording too since the shrec that we are going to
						add and this one are currently recordings
					*/
					if (XTRUE == UTCManager.aShrecEntryPointer[UTCManager.firstShrecToRecord]->bActiveRecording)
					{
						INCREMENT_SHREC_ENTRY_CYCLIC(UTCManager.firstValidEntry);

						INCREMENT_SHREC_ENTRY_CYCLIC(UTCManager.firstShrecToRecord);
					}
				}

				pUtcShrecEntry = UTCManager.aShrecEntryPointer[UTCManager.firstShrecToRecord];
				INCREMENT_SHREC_ENTRY_CYCLIC(UTCManager.firstShrecToRecord);

				/*
				  Re-initialize first shrec entry.
				*/
				memset((void*)pUtcShrecEntry, 0, sizeof(UTC_SHREC_ENTRY));
				pUtcShrecEntry->bIsEntryInUse = XTRUE;
				strcpy(pUtcShrecEntry->dirFullPath, fullPath);
			}
			else
			{
				META_PRINT_DEBUG_1(
							 "metaUtcSaveUTCEntry : shrecPath[%s], "
							 "trying to save secondary utc entry for non exits shrec",
							 fullPath);
			}
		}


		if(pUtcShrecEntry != NULL)
		{
			/*
			  Update the appropriate shrec entry with the new UTC patameters
			*/
			if(NULL == pAnsiTimeData)
			{
				/* the recording is now ends so mark the UTC as not recording*/
				pUtcShrecEntry->bActiveRecording = XFALSE;
				/*
				  The entry we need to save based on the latest entry recorded
				  so we need to compute its utc based on the latest entry recorded.
				*/
				metaUtcGetLastValidUtcInShrec(pUtcShrecEntry, &lastUtcPhysicalOffset);
				pLastRecorded = &pUtcShrecEntry->aUtcEntry[lastUtcPhysicalOffset];

				if(pLastRecorded->utcTime == 0U)
				{
					META_PRINT_WARN_0(
						"metaUtcSaveUTCEntry: No previous entry to based on");

					metaStatus = META_FAILURE;
				}
				else
				{
					temp64 = xint64_t_sub(&shrecTimeXint64, &pLastRecorded->shrecTime);
					msecDiff = (XULONG)xint64_t_low(&temp64);
					seconds = (msecDiff / 1000U);
					Utc = pLastRecorded->utcTime + (SYSTEMTIME_TIMEDATE)seconds;
				}
			}
			else
			{
				pUtcShrecEntry->bActiveRecording = XTRUE;
				/*
				  Convert utc data to utc standart time.
				*/
				metaStatus = MetaDarConvertMsbUtcToNum((const XUCHAR*)pAnsiTimeData, (unsigned int)dataLen, &Utc);
				if(META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_1(
								 "metaUtcSaveUTCEntry : MetaDarConvertMsbUtcToNum failed,"
								 " metaStatus[0x%x]",
								 metaStatus);
				}
			}

			if(META_SUCCESS == metaStatus)
			{
				/* verify that the entry is bigger/equal to the other entries at the cache */
				metaUtcGetLastValidUtcInShrec(pUtcShrecEntry, &lastUtcPhysicalOffset);
				pLastRecorded = &pUtcShrecEntry->aUtcEntry[lastUtcPhysicalOffset];

				if(pLastRecorded->utcTime != 0U)
				{
					pktCmp = xint64_t_cmp(&pktXint64, &pLastRecorded->pktNum);
					shrecTimeCmp = xint64_t_cmp(&shrecTimeXint64, &pLastRecorded->shrecTime);
					if (	(Utc < pLastRecorded->utcTime)
						||	(pktCmp < 0)
						||	(shrecTimeCmp < 0))
					{
						metaStatus = META_FAILURE;
						META_PRINT_ERROR_7(
									"[m.con=0x%lu] new entry (utc[%d], shrectime[%s], packet[%s]) "
									"is before existing (utc[%d], shrectime[%s], packet[%s])",
									masterConHandle,
									Utc,
									xint64ToHex(shrecTimeXint64, hex64Buffer),
									xint64ToHex(pktXint64, hex64Buffer1),
									pLastRecorded->utcTime,
									xint64ToHex(pLastRecorded->shrecTime, hex64Buffer2),
									xint64ToHex(pLastRecorded->pktNum, hex64Buffer3));
					}
					else if (pktCmp == 0)
					{
						/* if the entry is on the same packet as the last, replace last with the new one */
						bReplaceEntry = XTRUE;

						if (shrecTimeCmp != 0)
						{
							META_PRINT_ERROR_7(
										"[m.con=0x%lu] new entry (utc[%d], shrectime[%s], packet[%s]) "
										"replacing existing (utc[%d], shrectime[%s], packet[%s]). "
										"The time is diffrent while the packe is equal",
										masterConHandle,
										Utc,
										xint64ToHex(shrecTimeXint64, hex64Buffer),
										xint64ToHex(pktXint64, hex64Buffer1),
										pLastRecorded->utcTime,
										xint64ToHex(pLastRecorded->shrecTime, hex64Buffer2),
										xint64ToHex(pLastRecorded->pktNum, hex64Buffer3));
						}

						META_PRINT_DEBUG_7(
									"[m.con=0x%lu] new entry (utc[%d], shrectime[%s], packet[%s]) "
									"replacing existing (utc[%d], shrectime[%s], packet[%s])",
									masterConHandle,
									Utc,
									xint64ToHex(shrecTimeXint64, hex64Buffer),
									xint64ToHex(pktXint64, hex64Buffer1),
									pLastRecorded->utcTime,
									xint64ToHex(pLastRecorded->shrecTime, hex64Buffer2),
									xint64ToHex(pLastRecorded->pktNum, hex64Buffer3));
					}
					else
					{
						/* pktXint64 is bigger then pLastRecorded->pktNum*/
					}
				}
			}
			/* Record new entry in cache */
			if (metaStatus == META_SUCCESS)
			{
				if (bReplaceEntry == XFALSE)
				{
					if( 	(pUtcShrecEntry->firstUtcToRecord == pUtcShrecEntry->firstValidEntry)
						&&	(pUtcShrecEntry->aUtcEntry[pUtcShrecEntry->firstValidEntry].utcTime != 0U)
					  )
					{
						INCREMENT_UTC_ENTRY_CYCLIC(pUtcShrecEntry->firstValidEntry);
					}

					pUtcEntry = &pUtcShrecEntry->aUtcEntry[pUtcShrecEntry->firstUtcToRecord];

					INCREMENT_UTC_ENTRY_CYCLIC(pUtcShrecEntry->firstUtcToRecord);
				}
				else
				{
					pUtcEntry = pLastRecorded;
				}

				pUtcEntry->pktNum		= pktXint64;
				pUtcEntry->shrecTime	= shrecTimeXint64;
				pUtcEntry->utcTime		= Utc;

				META_PRINT_DEBUG_5(
							 "metaUtcSaveUTCEntry : mcon[0x%lx], Utc[%u],"
							 " shrecTime[%s]"
							 " have been saved for shrecPath[%s] %s",
							 masterConHandle,
							 pUtcEntry->utcTime,
							 xint64ToHex(pUtcEntry->shrecTime, hex64Buffer),
							 fullPath,
							 (NULL == pAnsiTimeData) ? "MANUALLY for end of content" : "for REAL utc");
			}

			metaUtcPrintCache();
		}
	}

	return metaStatus;
}


/******************************************************************************
 *
 * metaUtcOpenRecordNotify -- start processing for a recording
 *
 * This function is called at the start of Recording.
 *
 * INPUTS
 *		masterConHandle			Metadata Master Context
 *		connectionHandle		Xconnection for the Record
 *		src_url					source of data
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static META_STATUS metaUtcOpenRecordNotify	(META_CONTEXT			masterConHandle,
													 XCONNECTION			connectionHandle,
													 META_FILE_DIR			src_url)
{
	META_DEBUG_DEFINE_FUNC("metaUtcOpenRecordNotify");

	int 					osStatus;
	XBOOL					bSemAcquired;
	XULONG					shrecPhysicalOffset;
	XULONG					lastUtcPhysicalOffset;
	META_STATUS 			metaStatus;
	UTC_SHREC_ENTRY 	   *pUtcShrecEntry;
	UTC_TIME_ENTRY		   *pLastRecorded;
	XBOOL					bIsShrecFound;
	char					fullPath[EMAXPATH];
	MASTER_CONTEXT_INFO		masterConInfo;


	bSemAcquired = XFALSE;


		/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
											masterConHandle,
											XTRUE,
											&masterConInfo);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't get master context info for con 0x%lx!",
					masterConHandle);
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	  )
	  {
	    metaStatus = MetaGetShrecPath(masterConHandle,
								      fullPath);

	    if(META_SUCCESS != metaStatus)
	    {
		    META_PRINT_ERROR_1(
 					     "MetaGetShrecPath failed, metaStatus[0x%x]",
					     metaStatus);
	    }
	    else
	    {
		    /*
		      Cut the '\' if exists.
		    */
		    /*lint -save -e923 */
		    metaUtcGeneratePath((META_FILE_DIR)fullPath, fullPath);
		    /*lint +e923 */
	    }

	    if (META_SUCCESS == metaStatus)
	    {
		    metaUtcGetShrecEntry(fullPath,
			    &bIsShrecFound,
			    &shrecPhysicalOffset,
			    NULL,
			    &pUtcShrecEntry);


		    if(bIsShrecFound == XTRUE)
		    {
			    /*
			      In case shrec was found,
			      we need to remove the last recorded utc
			    */
			    osStatus = NDS_OS_RequestSemaphore(UTCManager.metaUtcSem);
			    if (osStatus != NDS_OS_STATUS_OK)
			    {
				    META_PRINT_FATAL_1(
					    "metaUtcOpenRecordNotify: NDS_OS_RequestSemaphore returned status %d!",
					    osStatus);

				    metaStatus = META_FAIL_RTOS;
			    }
			    else
			    {
				    bSemAcquired = XTRUE;
			    }

			    if(META_SUCCESS == metaStatus)
			    {
				    metaUtcGetLastValidUtcInShrec(pUtcShrecEntry, &lastUtcPhysicalOffset);

				    pLastRecorded = &pUtcShrecEntry->aUtcEntry[lastUtcPhysicalOffset];
				    memset((void*)pLastRecorded, 0, sizeof(UTC_TIME_ENTRY));

				    /*
				      Re-initialize firstUtcToRecord field accordingly.
				    */
				    pUtcShrecEntry->firstUtcToRecord = lastUtcPhysicalOffset;
			    }
		    }
	    }

	    if(XTRUE == bSemAcquired)
	    {
		    osStatus = NDS_OS_ReleaseSemaphore(UTCManager.metaUtcSem);
		    if (osStatus != NDS_OS_STATUS_OK)
		    {
			    META_PRINT_FATAL_2(
				    "MetaUtcGetUtcByShrecTime(0x%lx): NDS_OS_ReleaseSemaphore returned status %d!",
				    masterConHandle,
				    osStatus);
			    return(META_FAIL_RTOS);
		    }
	    }
	}

	return metaStatus;
}


/******************************************************************************
 *
 * metaUtcPrintCache -- Print out shrec nodes array
 *
 *
 ******************************************************************************/
static void	metaUtcPrintCache(void)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("metaUtcPrintCache");
#endif

	XULONG				i;
	XULONG				j;
	XULONG				utcPhysicalOffset;
	XULONG				shrecPhysicalOffset;
	UTC_TIME_ENTRY	   *pUtcEntry;
	UTC_SHREC_ENTRY	   *pUtcShrecEntry;

#ifdef META_FULL_MODULE_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
#endif


	for(i=0U; i<NUM_UTC_SHRECS_IN_CACHE; i++)
	{
		shrecPhysicalOffset = GET_SHREC_PHYSICAL_OFFSET(i);
		pUtcShrecEntry = UTCManager.aShrecEntryPointer[shrecPhysicalOffset];

		if(XFALSE == pUtcShrecEntry->bIsEntryInUse)
		{
			/*break;*/
		}

		META_PRINT_TRACE_3(
					 "metaUtcPrintCache - aShrecEntryPointer[%d], ptr[0x%lx]:"
					 " path[%s], UTCEntries:",
					 i,
					 pUtcShrecEntry,
					 pUtcShrecEntry->dirFullPath);


		for(j=0U; j<NUM_UTC_ENTRIES_PER_SHREC; j++)
		{
			utcPhysicalOffset = GET_UTC_PHYSICAL_OFFSET(shrecPhysicalOffset, j);
			pUtcEntry = &pUtcShrecEntry->aUtcEntry[utcPhysicalOffset];
			if(UTC_INVALID_VAL == pUtcEntry->utcTime)
			{
				/*break;*/
			}
			else
			{
				META_PRINT_TRACE_4(
							 "Offset[%d], utc[%d], shrectime[%s], packet[%s]",
							 utcPhysicalOffset,
							 pUtcEntry->utcTime,
							 xint64ToHex(pUtcEntry->shrecTime, hex64Buffer),
							 xint64ToHex(pUtcEntry->pktNum, hex64Buffer2));
			}
		}
	}

	return;
}

#ifndef META_NON_DEBUG
/******************************************************************************
*
* xint64ToHex -- convert a 64-bit integer to ASCII hex
*
* This function converts a 64-bit integer to an ASCII string of hex digits,
* suitable for inclusion in a debug message.  The function returns a pointer to
* the string, excluding leading 0s; either this pointer or the full buffer can
* be used as a printf argument.
*
* THIS FUNCTION IS ONLY USED FOR DEBUG MESSAGES!!!!!!!!!!!
*
*
*
* INPUTS
*		int64					the 64-bit integer
*
* OUTPUTS
*		returns				the hex string, excluding leading 0s
*		hex64					the hex string
*
******************************************************************************/
static char*	xint64ToHex	(xint64_t		int64,
							 META_HEX64		hex64)
{
	int32_t		high;
	uint32_t	low;
	const char *hex64Format = "%08x_%08x";

	high = xint64_t_high(&int64);
	low = xint64_t_low(&int64);

	sprintf(hex64, hex64Format, high, low);

	/*
	If there are leading 0s, point to the last one.
	*/
	if (*hex64 == '0')
	{
		while (*(++hex64) == '0')
		{
			/* empty loop */
		}
		--hex64;
	}

	return(hex64);
}
#endif





