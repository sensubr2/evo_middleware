/*
    Copyright (c) NDS Limited 2007

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
  Define identification string for the Hello message.
 */
#ifndef META_NON_DEBUG
#define FILE_NAME			"$Workfile: meta_pdl.c $"
static const char *helloString		= FILE_NAME;
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>      /* for string manipulation functions
						    and NULL definition */
/* project include files */
#include "meta_pdl_prj.h"
#include "meta_pdl.h"	 /* PDL external header file */
#include "meta_pdi.h"    /* PDL internal header file */
#include "meta_utl.h"    /* for MDI utilities API */
#include "meta_stb.h"    /* for definition of META_MAX_CONTEXTS */
#include "meta_var.h"
#include "meta_ind.h"    /* for MetaIndexRaspEvent */
#include "meta_rpl.h"    /* for MetaSavePmtData */
#include "meta_sri.h"    /* for MetaSrvStoreTransportType */
#include "meta_mw.h"     /* for META_TRANSPORT_STREAM_TYPE definition */
#include "meta_sup.h"    /* for MetaSupStartRecord and MetaSupStopRecord */
#include "meta_params.h"
#include "meta_mem.h"
#ifdef META_BUILD_MHA
#include "meta_clone.h"	 /* for MetaCloneStartClone and MetaCloneStopClone */
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_PDL_FILE_ID, "META_PDL");

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* The following numeric value was taken from meta_rpl */
#define META_PDL_MAX_ALLOWED_DIR_LENGTH      80U

/*
	maximal length of string value
	(including null-termination character '\0')
 */
#define META_PDL_MAX_STRING_LENGTH           256

/*
	the following frame type values were taken from table 28,
	section 6.2.3.5, GD-T138 NDS File Format Specification document
 */
#define META_PDL_VIDEO_DECODE_START_POINT    0x80U
#define META_PDL_SELF_DECODABLE_I_FRAME      0x40U
#define META_PDL_P_FRAME					 0x20U
#define META_PDL_B_FRAME                     0x10U
#define META_PDL_REFERENCE_FRAME             0x08U

/*
	the following transport type values were taken from table 18,
	section 6.2.2, GD-T138 NDS File Format Specification document
 */
typedef enum META_PDL_TS_TYPE_
{
	META_PDL_TS_TYPE_UNKNOWN = 0x00, /*!< @brief Null type */
	META_PDL_TS_TYPE_ISO_IEC_13818,  /*!< @brief MPEG-2 TS as defined
												 in ISO-IEC-13818 */
	META_PDL_TS_TYPE_DSS_1,        /*!< @brief DirecTV legacy */
	META_PDL_TS_TYPE_A3            /*!< @brief DirecTV A3*/
}META_PDL_TS_TYPE;

typedef struct META_PDL_DESC_
{
	META_CONTEXT    contextHandle;
	XBOOL			bIndexEntryStored;
}META_PDL_DESC;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static META_PDL_DESC		 *metaPdlDescs;
static XULONG				 *PMaxContexts;

#ifndef META_NON_DEBUG
static const char   *pdlEventTypeString[] = {
							"META_PDL_EVENT_TYPE_TIME_BASED",
							"META_PDL_EVENT_TYPE_VPMT",
							"META_PDL_EVENT_TYPE_PECM",
							"META_PDL_EVENT_TYPE_PCR",
							"META_PDL_EVENT_TYPE_TIMECODE",
							"META_PDL_EVENT_TYPE_FRAME",
							"META_PDL_EVENT_TYPE_SP",
							"META_PDL_EVENT_TYPE_TRANS_TYPE",
							"META_PDL_EVENT_TYPE_LAST"};

static const char   *pdlTsTypeString[] = {
							"META_PDL_TS_TYPE_UNKNOWN",
							"META_PDL_TS_TYPE_ISO_IEC_13818",
							"META_PDL_TS_TYPE_DSS_1",
							"META_PDL_TS_TYPE_A3"};
#endif /* ifndef META_NON_DEBUG */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< local (static) functions prototypes >>>>>>>>>>>>>>>>>>*/

static META_STATUS initPdlDesc(META_CONTEXT     contextHandle,
							   META_PDL_DESC    **ppContextDesc);

static META_STATUS openSession(META_FILE_DIR    directoryHandle,
							   META_PDL_CON_ID  conId,
							   META_PACKET_NUM	appendOffset,
							   META_CONTEXT	   *pContextHandle);

static META_STATUS getContextDescByHandle(META_CONTEXT    contextHandle,
										  META_PDL_DESC	  **ppContextDesc);

static XI64 returnPktZeroIfFirstEvent(XBOOL			     isFirst,
								      META_PACKET_NUM    packet);

static META_STATUS storeTransportType(META_CONTEXT	    contextHandle,
									  unsigned char     type);

static META_STATUS storeFrame(META_CONTEXT      contextHandle,
							  XBOOL			    isFirst,
							  const META_PDL_EVENT *const	pPdlEvent,
							  XBOOL				*pIsTypeSupported);

static META_STATUS indexFirstEntry(META_PDL_DESC     *pContextDesc,
								   META_PACKET_NUM    packet);

static META_STATUS getEntryType(META_CONTEXT       contextHandle,
								unsigned char	   typeBitmask,
								XBOOL			  *pIsTypeSupported,
								META_ENTRY_TYPE   *pEntryType,
								char              *pStrFrameType);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< MDI Logic interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
META_STATUS MetaPdlInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlInit");

	META_STATUS          status;

	status = META_SUCCESS;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(META_PDL_DESC)));
	META_PRINT_DEBUG_2(	"sizeof(META_PDL_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(META_PDL_DESC), (*PMaxContexts * sizeof(META_PDL_DESC)));
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

    status = MetaPdlProjInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaPdlProjInit returned status %d", status);

META_EXIT_POINT:
	if(status == META_SUCCESS)
	{
		META_PRINT_DEBUG_0(
					 "MetaPdlInit: meta_pdl_proj module initialized "
					 "successfully");
	}
	else
	{
		status = META_FAIL_INTERNAL;

		META_PRINT_ERROR_2(
					  "Error in MetaPdlInit: %d<%s>",
					  status,
					  MetaUtlStatusToString(status));
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlSecondInit");

	META_STATUS 				status;
	unsigned int				i;

	/*	  Allocate and initialize the DetectContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(META_PDL_DESC)), META_NULL_HANDLE, (void **) &metaPdlDescs);
	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for(i = 0; i < *PMaxContexts; i++)
	{
		metaPdlDescs[i].contextHandle = META_NULL_HANDLE;
		metaPdlDescs[i].bIndexEntryStored	= XFALSE;
	}

	status = MetaPdlProjSecondInit();
	META_GO_ERROR_1(status == META_SUCCESS, "MetaPdlProjSecondInit returned status %d", status);

META_EXIT_POINT:
	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlOpenSession(META_FILE_DIR    directoryHandle,
		    				   META_PDL_CON_ID  conId,
							   META_CONTEXT	   *pContextHandle)
{
	META_STATUS			status;
	META_PACKET_NUM		appendOffset;

	XI64SetLong(&appendOffset, 0, 0U);

	status = openSession (directoryHandle,
						  conId,
						  appendOffset,
						  pContextHandle);

	return (status);
}

#ifdef META_BUILD_MHA
/*===========================================================================*/
META_STATUS MetaPdlAppendSession(META_FILE_DIR    directoryHandle,
								 META_PDL_CON_ID  conId,
								 META_CONTEXT	  *pContextHandle)
{
	META_STATUS			status;
	META_PACKET_NUM		appendOffset;

	MetaUtlSetInvalidUI64(&appendOffset);

	status = openSession (directoryHandle,
						  conId,
						  appendOffset,
						  pContextHandle);

	return (status);
}
#endif

/*===========================================================================*/
META_STATUS MetaPdlCloseSession(META_CONTEXT    contextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlCloseSession");

	META_STATUS    status;
	META_STATUS    tempStatus;
	META_PDL_DESC *pContextDesc;
#ifdef META_BUILD_MHA
	META_TIME				lastTime;
	META_PACKET_NUM			lastPktNum;
	char					dirName[MHA_MAX_DIR_NAME];
#endif

	status = META_SUCCESS;
	META_ENSURE_MASTER(contextHandle);

	META_PRINT_DEBUG_1(
				  "calling MetaPdlCloseSession(con=0x%lx)",
				  contextHandle);

#ifndef META_NON_DEBUG
	MetaRecordStat(contextHandle, 1);
#endif

#ifdef META_BUILD_MHA
	status = MetaIndexGetLastRecordedPacketAndTimeByMaster(contextHandle,
														   &lastPktNum,
														   &lastTime);
	if (status == META_SUCCESS)
	{
		status = MetaGetShrecPath(contextHandle, dirName);

		if (status == META_SUCCESS)
		{
			/*	Removing the backslash from the path to get the directory name */
			dirName[strlen(dirName) - 1] = '\0';

			status = MetaCloneStopClone(contextHandle,
										dirName,
										lastPktNum);
		}
		else
		{
			META_PRINT_ERROR_1("MetaCloneGetGrecDirName con=0x%lx", contextHandle);
		}
	}
#endif

	if ((tempStatus = MetaPdlProjCloseSession(contextHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	if ((tempStatus = getContextDescByHandle(contextHandle,
										     &pContextDesc)) != META_SUCCESS)
	{
		status = tempStatus;
  	    META_PRINT_ERROR_3(
					  "MetaPdlCloseSession(con=0x%lx): no matching "
					  "PDL descriptor to deallocate status=%d<%s>",
					  contextHandle,
	                  status,
					  MetaUtlStatusToString(status));
	}
	else
	{
		pContextDesc->bIndexEntryStored	= XFALSE;
		pContextDesc->contextHandle = META_NULL_HANDLE;
	}

	if ((tempStatus = MetaSupCloseRecord(contextHandle,META_ACTION_TYPE_PDL)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	if(status == META_SUCCESS)
	{
		META_PRINT_DEBUG_1(
					  "MetaPdlCloseSession(con=0x%lx):"
					  " was deallocated successfully",
					  contextHandle);
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaPdlDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlDeleteFiles");

	META_STATUS    status;

	status = META_SUCCESS;

	status = MetaSupDeleteFiles(directoryHandle);

	if(status == META_SUCCESS)
	{
		META_PRINT_DEBUG_1(
					  "MetaPdlDeleteFiles(dir=%s):MDI files deleted "
					  "successfully from the given directory",
					  (char*)directoryHandle);
	}
	else /* MetaSupDeleteFiles failed */
	{
		META_PRINT_ERROR_3(
					  "Error in MetaPdlDeleteFiles(dir=%s): "
					  "MetaSupDeleteFiles returned status=%d<%s>",
					  (char*)directoryHandle,
					  status,
					  MetaUtlStatusToString(status));
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaPdlStoreEventData(META_CONTEXT	    contextHandle,
								  XBOOL             isFirst,
								  const META_PDL_EVENT * const	pPdlEvent)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlStoreEventData");

	META_STATUS			status;
#if defined (META_BUILD_LEGACY) || defined (META_BUILD_MHA)
	XI64				packetNum;
#endif
	XBOOL				bIsTypeSupported;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(pdlTsTypeString);
	UNUSED_ARGUMENT(pdlEventTypeString);
#endif

	status = META_SUCCESS;
	bIsTypeSupported = XTRUE;

	switch(pPdlEvent->type)
	{
		case META_PDL_EVENT_TYPE_TIME_BASED:
		case META_PDL_EVENT_TYPE_FRAME:
			status = storeFrame(contextHandle,
								isFirst,
								pPdlEvent,
								&bIsTypeSupported);
			break;
		case META_PDL_EVENT_TYPE_VPMT:
#if defined (META_BUILD_LEGACY) || defined (META_BUILD_MHA)
			packetNum = returnPktZeroIfFirstEvent(
									     isFirst,
										 pPdlEvent->packet);
			status = MetaSavePmtData(contextHandle,
									 pPdlEvent->data.pmtData.payload,
									 pPdlEvent->data.pmtData.payloadLength,
									 packetNum);
#endif
#ifdef META_BUILD_FUSION
			status = META_FAILURE;
#endif
			break;
		case META_PDL_EVENT_TYPE_PECM:
			status = MetaPdlProjStorePecm(contextHandle,
										  isFirst,
									      pPdlEvent);
			break;
		case META_PDL_EVENT_TYPE_SP:
			status = MetaPdlProjStoreScramblingPolarity(contextHandle,
														pPdlEvent);
			break;
		case META_PDL_EVENT_TYPE_TRANS_TYPE:
			status = storeTransportType(contextHandle,
									    pPdlEvent->data.tTypeData.type);
			break;
#ifdef META_BUILD_MHA
		case META_PDL_EVENT_TYPE_ENCODING_TYPE:
			status = MetaPdlProjStoreEncodingType(contextHandle,
												  pPdlEvent);
			break;
#endif
		case META_PDL_EVENT_TYPE_PCR:
		case META_PDL_EVENT_TYPE_TIMECODE:
			/*
				Currently, the implementation DOES NOT support
				storing of PCR or TIMECODE and just return META_SUCCESS
				in those cases
			 */
			META_PRINT_TRACE_2(
						  "MetaPdlStoreEventData(con=0x%lx):"
					      "Currently, no implementation for storing %s",
					      contextHandle,
						  pdlEventTypeString[pPdlEvent->type]);
			bIsTypeSupported = XFALSE;
			break;
		default:
			status = META_FAIL_INTERNAL;
			break;
	}

	if (bIsTypeSupported == XTRUE)
	{
		if(status == META_SUCCESS)
		{

			META_PRINT_TRACE_7(
						  "MetaPdlStoreEventData(con=0x%lx): "
						  "isFirst=%d, type=%d <%s>,"
						  "pkt=%s, time=%s, pid=%d)",
						  contextHandle,
						  isFirst,
						  pPdlEvent->type,
						  pdlEventTypeString[pPdlEvent->type],
						  MetaUtlXi64ToHex(pPdlEvent->packet,hex64Buffer),
						  MetaUtlXi64ToHex(pPdlEvent->timeOffset,hex64Buffer2),
						  pPdlEvent->pid);
		}
		else /* error! */
		{
			META_PRINT_ERROR_1(
						 "MetaPdlStoreEventData(con=0x%lx): PDL event was"
						 " NOT stored",
						 contextHandle);

			META_PRINT_ERROR_7(
						  "MetaPdlStoreEventData failed(con=0x%lx)"
						  "isFirst=%d, type=%d <%s>,"
						  "pkt=%s, time=%s, pid=%d)",
						  contextHandle,
						  isFirst,
						  pPdlEvent->type,
						  pdlEventTypeString[pPdlEvent->type],
						  MetaUtlXi64ToHex(pPdlEvent->packet,hex64Buffer),
						  MetaUtlXi64ToHex(pPdlEvent->timeOffset,hex64Buffer2),
						  pPdlEvent->pid);
		}
	}

	return(status);
}

#if defined (META_BUILD_FUSION) || defined (META_BUILD_MHA)
/*===========================================================================*/
META_STATUS MetaPdlStoreEventDataByName(META_CONTEXT     contextHandle,
									   const char *const			pVarName,
									   XBOOL             isFirstEventOfItsType,
									   const META_PDL_EVENT *const	pPdlEvent)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlStoreEventDataByName");

	META_STATUS			status;
	META_VARIABLE		varHandle;
	META_STORE_POLICY	storePolicy;
	XI64				packetNum;
	const void		   *pData;
	META_VALUE_LENGTH	valueLength;

	status = META_SUCCESS;

	switch(pPdlEvent->type)
	{
#ifdef META_BUILD_FUSION
	case META_PDL_EVENT_TYPE_VPMT:
		packetNum = returnPktZeroIfFirstEvent(
									 isFirstEventOfItsType,
									 pPdlEvent->packet);
		pData		= pPdlEvent->data.pmtData.payload;
		valueLength = pPdlEvent->data.pmtData.payloadLength;
		break;
#endif
	case META_PDL_EVENT_TYPE_GENERAL:
		packetNum	= pPdlEvent->packet;
		pData		= pPdlEvent->data.generalData.payload;
		valueLength = pPdlEvent->data.generalData.payloadLength;
		break;
	default:
		META_PRINT_ERROR_1(
					"MetaPdlStoreEventDataByName got unexcpected event type %d",
					pPdlEvent->type);
		status = META_FAILURE;
		break;
	}

#ifndef META_BUILD_MHA
	if(status == META_SUCCESS)
	{
		status = MetaDefineVariable(contextHandle,
									(META_NAME_LENGTH)strlen(pVarName),
								   pVarName,
								   META_NULL_HANDLE,
								   &varHandle);
	}

	if(status == META_SUCCESS)
	{
		storePolicy = META_STORE_POLICY_DEFAULT;

		/* The variables packetNum, pData, varHandle & valueLength were initialized */
		/*lint -save -e644 */
		status = MetaAssignValueByPacket(
								  contextHandle,
								  varHandle,
								  valueLength,
								  pData,
								  packetNum,
								  storePolicy);
		/*lint +e644 */
	}
#else
	/*	In MHA, this is used for storing APS blocks (using META_PDL_EVENT_TYPE_GENERAL)
		and it is needed to be notified during playback.

		When calling MetaSrvRegRecStartData the variable is under services group and
		during playback the client will get notifications (when calling MetaPdlStoreEventDataByName
		the variable has no group - so no notifications will be received during playback). */
	if(status == META_SUCCESS)
	{
		status = MetaSrvStoreRecStartData (contextHandle,
											pVarName,
											pData,
											valueLength,
											packetNum);
	}
#endif
	return (status);
}
#endif

/*===========================================================================*/
META_STATUS MetaPdlPrepare(META_CONTEXT					contextHandle,
						   META_PDL_PMT_FORMAT			pmtFormat,
						   unsigned int							PMTDataLength,
						   const void				   *pPmtData,
						   META_PDL_PREPARE_INFO	   *pPrepareInfo)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlPrepare");

	META_STATUS  status;

    META_PRINT_DEBUG_1(
				  "calling MetaPdlPrepare(con=0x%lx)",
				  contextHandle);

	status = MetaPdlProjPrepare (contextHandle,
						         pmtFormat,
					             PMTDataLength,
					             pPmtData,
					             pPrepareInfo);

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlStoreInitialIndexingData(
								  META_CONTEXT				contextHandle,
								  META_PACKET_NUM			packet,
								  META_TIME					timeMilli,
								  META_PDL_PMT_FORMAT		pmtFormat,
								  unsigned int				PMTDataLength,
								  const void			   *pPmtData)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlStoreInitialIndexingData");

   META_STATUS status;

   META_PRINT_DEBUG_1(
				 "calling MetaPdlStoreInitialIndexingData(con=0x%lx)",
				 contextHandle);

   status =  MetaPdlProjStoreInitialData(
								  contextHandle,
								  packet,
								  timeMilli,
								  pmtFormat,
								  (XULONG)PMTDataLength,
								  pPmtData);

   return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlWrapUp(META_CONTEXT		contextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlWrapUp");

	META_STATUS status;

	META_PRINT_DEBUG_1(
				 "calling MetaPdlWrapUp(con=0x%lx)",
				 contextHandle);

	status =  MetaPdlProjWrapUp(contextHandle);

	return (status);
}

/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
/**   @brief Initialize a new PDL descriptor with the given MDI context
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[out] ppPdlDescIndex allocated PDL descriptor
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAIL_INTERNAL If this request failed due to
  *           an identical PDL session that was already opened OR due to
  *			  lack of available PDL desctiptors
  *	  @pre a MDI context was opened for this PDL session
  */
/*---------------------------------------------------------------------------*/
static META_STATUS initPdlDesc(META_CONTEXT     contextHandle,
							   META_PDL_DESC    **ppPdlDescIndex)
{
	META_DEBUG_DEFINE_FUNC("initPdlDesc");

	META_STATUS    status;
	XBOOL		   foundDescForMdiCon;
	int			   freeMdiConDescIndex;
	int			   i;

	status = META_SUCCESS;
	foundDescForMdiCon = XFALSE;
	/* initialized to remove compiler warning*/
	freeMdiConDescIndex = 0;

	/*
		search for a free descriptor for the new MDI context, and
		make sure that this session was not already been opened
	 */
	for(i = 0;   (status == META_SUCCESS)
			  && (i < *PMaxContexts); i++)
	{
		/* if there is a free descriptor for the new MDI context */
		if(	  (foundDescForMdiCon == XFALSE)
		   && (metaPdlDescs[i].contextHandle == META_NULL_HANDLE))
		{
			/* save the index of the free descriptor */
			foundDescForMdiCon = XTRUE;
			freeMdiConDescIndex = i;
		}

		/* if the new MDI context was already attached to a PDL session */
		if(metaPdlDescs[i].contextHandle == contextHandle)
		{
			status = META_FAIL_INTERNAL;

			META_PRINT_ERROR_1(
						  "initPdlDesc(con=0x%lx): trying "
						  "to allocate PDL descriptor for given context which"
						  " is already attached to different PDL session",
						  contextHandle);
		}
	} /* end of for loop */

	/* if found a free descriptor for the new MDI context */
	if(   (status == META_SUCCESS)
	   && (foundDescForMdiCon == XTRUE))
	{
		/* The variable freeMdiConDescIndex was initialized */
		/*lint -save -e644 */
		metaPdlDescs[freeMdiConDescIndex].contextHandle = contextHandle;
		/*lint +e644 */
		metaPdlDescs[freeMdiConDescIndex].bIndexEntryStored	= XFALSE;
     	*ppPdlDescIndex = &(metaPdlDescs[freeMdiConDescIndex]);
	}
	else /* !foundDescForMdiCon */
	{
		status = META_FAIL_INTERNAL;

		META_PRINT_ERROR_1(
					  "initPdlDesc(con=0x%lx): no available "
					  "PDL descriptor to allocate",
					  contextHandle);
	}

	return (status);
}

/*===========================================================================*/
static META_STATUS openSession(META_FILE_DIR    directoryHandle,
							   META_PDL_CON_ID  conId,
							   META_PACKET_NUM	appendOffset,
							   META_CONTEXT	   *pContextHandle)
{
	META_DEBUG_DEFINE_FUNC("openSession");

	META_STATUS				status;
	unsigned int			dirLength;
	static char				dirString[META_PDL_MAX_ALLOWED_DIR_LENGTH];
	META_PDL_DESC			*pContextDesc;
	XBOOL					mdiContextAlloc;
#ifdef META_BUILD_MHA
	META_PACKET_NUM			pktNum;
#endif

	status = META_SUCCESS;
	mdiContextAlloc = XFALSE;
	pContextDesc=NULL;

	/*
	the casting between long and char* is forbidden
	but we live it because it's old code
	*/
	/*lint -save -e923 */
	dirLength = strlen((char *)directoryHandle);

	/* convert directoryHandle to string */
	if(dirLength < META_PDL_MAX_ALLOWED_DIR_LENGTH)
	{
		strcpy(dirString, (char *)directoryHandle);
		/*lint +e923 */
	}
	else
	{
		strcpy(dirString, "*** dir name is too long ***");
		status = META_FAILURE;
	}

	META_PRINT_DEBUG_2(
					"calling MetaPdlOpenSession(dir=0x%08x<%s>)",
					(int)directoryHandle,
					dirString);

	if (status == META_SUCCESS)
	{
		status = MetaSupOpenRecord(NULL,   /* ptr to XCONNECTION */
									directoryHandle,
									appendOffset,
									NULL,   /* start record nfy func. */
									NULL,   /* stop record nfy func. */
									NULL,   /* error nfy func. */
									NULL,   /* state nfy func. */
									META_ACTION_TYPE_PDL,
									pContextHandle);
	}

#ifdef META_BUILD_MHA
	if (MetaUtlTestInvalidUI64(&appendOffset))
	{
		/*	Adding support for PDL append in MHA:

		    In case of append the offset is set to invalid (above), as a
		    result it will be set to invalid in meta_var and
		    will be set to lastRecordedEntry in meta_ind.
		    In case of PDL append, we need to update the append packet in
		    meta_var and in meta_ind to be ZERO after calling MetaSupOpenRecord...

		    It is the caller responsibility to make sure the indexing is
		    continuous for PDL append. Meaning, after append the packets given
		    to MDI will be absolute and will not start again from zero,
		    thus initialPacketNum should be zero.
		    For example:
		    if the session stopped when last packet was 100, after append the next
		    packet that MDI will get should be > 100. */

		/*	There is no padding on MHA - thus both get recInitialPkt */
		status = MetaVarUpdateAppendPacketOffset(*pContextHandle,
												 Zero64,
												 Zero64);
		if (status != META_SUCCESS)
		{
			META_PRINT_ERROR_1("MetaVarUpdateAppendPacketOffset failed for MDI con=0x%lx",
								*pContextHandle);
		}

	    if(status == META_SUCCESS)
	    {
		    status = MetaIndexUpdateRecInitialPktAndTime(*pContextHandle,
													     Zero64,
													     Zero64);
		    if (status != META_SUCCESS)
		    {
			    META_PRINT_ERROR_1("MetaIndexUpdateRecInitialPktAndTime failed for MDI con=0x%lx",
								    *pContextHandle);
		    }
	    }
	}
#endif

	/*
	if a MDI context was allocated successfully for this PDL session:
	look for an unused PDL context; If found, initialize and return
	it; If this MDI context was already attached to a PDL session -
	return internal MDI error
	*/
	if(status == META_SUCCESS)
	{
		mdiContextAlloc = XTRUE;
		status = initPdlDesc(*pContextHandle, &pContextDesc);
	}

	if (status == META_SUCCESS)
	{
		status = MetaPdlProjOpenSession(*pContextHandle, conId);
		if (status != META_SUCCESS)
		{
			/* The variable pContextDesc were initialized */
			/*lint -save -e644 */
			pContextDesc->contextHandle = META_NULL_HANDLE;
			/*lint +e644 */
		}
	}

#ifdef META_BUILD_MHA
	if (status == META_SUCCESS)
	{
		if (XI64Equal0(&appendOffset))
		{
			XI64SetLong(&pktNum, 0, 0);
		}
		else
		{
			/*	Since this is PDL event and in MHA PDL - cFile==grec, we can
				use the lastRecordedPacket+1 as the next cFile start packet number */
			status = MetaCloneGetGrecPacketAndTimeBeforeLastAppend(*pContextHandle,
																   &pktNum,
																   NULL);
			if (status == META_SUCCESS)
			{
				XI64Add(&pktNum, &pktNum, &One64);
			}

			/*	Assumption: since this is append - the first entry was already stored
				in MHA - all PDL is time base indexing */
			pContextDesc->bIndexEntryStored = XTRUE;
		}
		if (status == META_SUCCESS)
		{
			status = MetaCloneStartClone(*pContextHandle,
										 directoryHandle,
										 pktNum);
		}
	}
#endif

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_3(
						"dir=0x%08x<%s>)successful. Returning context 0x%lx",
						(int)directoryHandle,
						dirString,
						*pContextHandle);
	}
	else if (mdiContextAlloc == XTRUE)
	{
		/*
		We are ignoring the return value of the function
		because the status already different from META_SUCCESS
		*/
		/*lint -save -e534 */
		MetaSupCloseRecord(*pContextHandle, META_ACTION_TYPE_PDL);
		/*lint +e534 */
	}
	else
	{
		/*
		There is no any special care for this case
		But Misra demands to add else after if-else-if statement
		*/
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Gets a pointer to the context descriptor for the given context
  *          handle
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[out] ppContextDesc a pointer to the pointer of the contest
  *				  descriptor for the given context handle
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to
  *           invalid context parameter
  */
/*---------------------------------------------------------------------------*/
static META_STATUS getContextDescByHandle(META_CONTEXT    contextHandle,
										  META_PDL_DESC	  **ppContextDesc)

{
	META_DEBUG_DEFINE_FUNC("getContextDescByHandle");

	META_STATUS    status;
	XBOOL		   foundMatchingDesc;
	int			   i;

	status = META_SUCCESS;
	foundMatchingDesc = XFALSE;

	/* search for the PDL descriptor matching the given MDI context */
	for(i = 0;   (i < *PMaxContexts)
		      && (foundMatchingDesc == XFALSE); i++)
	{
		/* if the PDL descriptor was found */
		if(metaPdlDescs[i].contextHandle == contextHandle)
		{
			foundMatchingDesc = XTRUE;
			*ppContextDesc = &metaPdlDescs[i];
		}
	}

	/* the given MDI context was not found */
	if(foundMatchingDesc == XFALSE)
	{
		status = META_FAIL_INVALID_CONTEXT;

		META_PRINT_ERROR_1(
					  "getContextDescByHandle(con=0x%lx): "
					  "can't locate PDL descriptor for given MDI context",
					  contextHandle);
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Evaluates the packet number according to the given parameters
  *   @param[in] isFirst a flag indicating if this event is the
  *				 first event, of its type, to be stored
  *   @param[in] packet the packet number given with this PDL event
  *	  @return the appropriate packet number for this PDL event:
  *			  zero if first event of its type,
  *			  otherwise, the given packet
  */
/*---------------------------------------------------------------------------*/
static XI64 returnPktZeroIfFirstEvent(XBOOL			     isFirst,
								      META_PACKET_NUM    packet)
{
	XI64		   zero64;
	static XI64    pktNum;

	XI64SetLong(&zero64, 0, 0U);

	if(isFirst == XTRUE)
	{
		XI64Set(&pktNum, &zero64);
	}
	else /* isFirst = XFALSE */
	{
		XI64Set(&pktNum, &packet);
	}

	return pktNum;
}

/*---------------------------------------------------------------------------*/
/**   @brief Converts the given transport type value to a
  *			 META_TRANSPORT_STREAM_TYPE value, and stores it
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] type transport type (as defined in GD-T138 NDS File Format
  *					  Specification document)
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS storeTransportType(META_CONTEXT	    contextHandle,
									  unsigned char     type)
{
	META_DEBUG_DEFINE_FUNC("storeTransportType");

	META_STATUS					  status;
	META_TRANSPORT_STREAM_TYPE    tType;

	status = META_SUCCESS;

	/*
		convert the given transport type value to a
		META_TRANSPORT_STREAM_TYPE value
	 */
	switch(type)
	{
		case META_PDL_TS_TYPE_ISO_IEC_13818: /* MPEG-2 */
			tType = META_TRANSPORT_STREAM_MPEG2;
			break;
		case META_PDL_TS_TYPE_DSS_1: /* DirecTV legacy */
			tType = META_TRANSPORT_STREAM_DSS;
			break;
		case META_PDL_TS_TYPE_A3: /* DirecTV A3 */
			tType = META_TRANSPORT_STREAM_MPEG2;
			break;
		default:
			status = META_FAILURE;
			META_PRINT_ERROR_3(
						  "storeTransportType(con=0x%lx, "
						  "transport type=%c<%s>): Invalid transport type",
						  contextHandle,
						  type,
						  pdlTsTypeString[(META_PDL_TS_TYPE)type]);
			break;
	}

	/* if the transport type conversion succeeded, store it */
	if(status == META_SUCCESS)
	{
		/* The variable tType was initialized */
		/*lint -save -e644 */
		status = MetaSrvStoreTransportType(contextHandle,tType);
		/*lint +e644 */
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Stores the given frame as index entry
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] isFirst a flag indicating if this event is the
  *				 first event, of its type, to be stored
  *   @param[in] pPdlEvent the frame PDL event to be stored
  *   @param[out] pIsTypeSupported XTRUE is this type is supported and should
  *				  be stored
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS storeFrame(META_CONTEXT      contextHandle,
							  XBOOL			    isFirst,
							  const META_PDL_EVENT *const	pPdlEvent,
							  XBOOL				*pIsTypeSupported)
{
	META_DEBUG_DEFINE_FUNC("storeFrame");

	META_STATUS        status;
	META_ENTRY_TYPE    entryType;
	char               strFrameType[META_PDL_MAX_STRING_LENGTH];
	XULONG			   frameLength;
	META_PDL_DESC     *pContextDesc;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64	       hex64Buffer;
	META_HEX64		   hex64Buffer2;
#endif

	status				= META_SUCCESS;
	*pIsTypeSupported	= XFALSE;

	status = getContextDescByHandle(contextHandle,
									&pContextDesc);

	/* if a matching PDL descriptor was found */
	if(status == META_SUCCESS)
	{
		/*
		  We cannot count on the parameter isFirst since if
		  a non stored frame such as P frame is given at packet 0 then it is
		  not stored and indexFirstEntry won't store an entry either and since
		  isFirst won't be XTRUE again, we end up with no entry at packet 0.
		  So Instead we use the field bIndexEntryStored to know whether we
		  stored an entry at packet 0.
		*/
		if (pContextDesc->bIndexEntryStored == XFALSE)
		{
			status = indexFirstEntry(pContextDesc,
						     		 pPdlEvent->packet);
		}
	}

	/* if first index entry stored successfully, determine entry type */
	if(status == META_SUCCESS)
	{
		if(pPdlEvent->type == META_PDL_EVENT_TYPE_TIME_BASED)
		{
			entryType = (META_ENTRY_TYPE)META_ENTRY_TYPE_TIME;
			strcpy(strFrameType,"TIME BASED");
			frameLength = 0U;
			*pIsTypeSupported = XTRUE;
		}
		else /* pPdlEvent->type == META_PDL_EVENT_TYPE_FRAME */
		{
			status = getEntryType(contextHandle,
								  pPdlEvent->data.frameData.typeBitmask,
								  pIsTypeSupported,
								  &entryType,
								  (char *)strFrameType);

			frameLength = pPdlEvent->data.frameData.length;
		}
	}

	/* if succeeded to determine the entry type */
	if(status == META_SUCCESS)
	{
		/* Only if this type should be stored, store it */
		if (*pIsTypeSupported == XTRUE)
		{
			/* The variables entryType & frameLength were initialized */
			/*lint -save -e644 */
			status = MetaIndexRecordEntry(contextHandle,
										  pPdlEvent->timeOffset,
										  pPdlEvent->packet,
										  entryType,
     									  frameLength,
     									  Invalid64);
			/*lint +e644 */

		    /* if indexing succeeded */
		    if(status == META_SUCCESS)
		    {
				pContextDesc->bIndexEntryStored = XTRUE;

			    META_PRINT_TRACE_6(
							    "storeFrame(con=0x%lx) succeeded: isFirst=%d"
							    ", time=%s, pkt=%s, type=%s, length=%u",
							    contextHandle,
							    isFirst,
							    MetaUtlXi64ToHex(pPdlEvent->timeOffset,hex64Buffer),
							    MetaUtlXi64ToHex(pPdlEvent->packet,hex64Buffer2),
							    strFrameType,
							    frameLength);
		    }
		    else /* failed to index the entry */
		    {
			    META_PRINT_ERROR_4(
							    "storeFrame(con=0x%lx):MetaIndexRecordEntry "
							    " returned status=%d<%s>. isFirst =%d",
							    contextHandle,
							    status,
							    MetaUtlStatusToString(status),
							    isFirst);
		    }
    	}
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Stores the first index entry at packet and time 0
  *   @param[in] pContextDesc a PDL context
  *   @param[in] packet the packet of the PDL event to be stored
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS indexFirstEntry(META_PDL_DESC     *pContextDesc,
								   META_PACKET_NUM    packet)
{
	META_DEBUG_DEFINE_FUNC("indexFirstEntry");

	META_STATUS        status;
	META_PACKET_NUM    zeroPacket;
    META_TIME          zeroTime;
#ifndef META_NON_DEBUG
	META_HEX64	       hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	status = META_SUCCESS;

	META_PRINT_DEBUG_1(
				  "indexFirstEntry(MDI context=0x%lx)",
				  pContextDesc->contextHandle);

	/*
		For time-based activities (jumping to a position)
        we need to have an index entry at packet number zero.
        If this entry's packet is greater then zero, we will
        manually add a META_ENTRY_TYPE_TIME entry at time zero
        and packet zero
     */
	if(!(XI64Equal0(&packet)))
	{
		/* create zero time and packet, and index first time entry */
		XI64SetLong(&zeroTime, 0, 0U);
		XI64SetLong(&zeroPacket, 0, 0U);
		status = MetaIndexRecordEntry(pContextDesc->contextHandle,
									  zeroTime,
									  zeroPacket,
									  (META_ENTRY_TYPE)META_ENTRY_TYPE_TIME,
									  0U,
									  Invalid64);
		if(status != META_SUCCESS)
		{
			META_PRINT_ERROR_3(
				"indexFirstEntry(con=0x%lx, pkt=%s):"
				"MetaIndexRecordEntry returned status=%d "
				"(failed to store the first index entry)",
				pContextDesc->contextHandle,
				MetaUtlXi64ToHex(packet, hex64Buffer),
				status);
		}
		else
		{
			META_PRINT_DEBUG_1(
				"indexFirstEntry(con=0x%lx) storing entry at 0",
				pContextDesc->contextHandle);

			pContextDesc->bIndexEntryStored = XTRUE;
		}
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Determine the type of the entry by the given bitmask
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] typeBitmask the given frame type bitmask
  *
  *   @param[out] pIsTypeSupported XTRUE is this type is supported and should
  *				  be stored
  *   @param[out] pEntryType the returned entry type
  *   @param[out] pStrFrameType a string representation of the returned
  *								 entry type
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS getEntryType(META_CONTEXT        contextHandle,
								unsigned char		typeBitmask,
								XBOOL			   *pIsTypeSupported,
								META_ENTRY_TYPE    *pEntryType,
								char               *pStrFrameType)
{
	META_DEBUG_DEFINE_FUNC("getEntryType");

	META_STATUS    status;
	XBOOL		   isTypeLegal;

	status				= META_SUCCESS;
	isTypeLegal			= XFALSE;
	*pIsTypeSupported	= XFALSE;
	*pEntryType			= (META_ENTRY_TYPE)META_ENTRY_TYPE_UNDEFINED;

	/* check bitmask for B frame */
	if(typeBitmask & META_PDL_B_FRAME)
	{
		isTypeLegal = XTRUE;
		META_PRINT_TRACE_1(
					  "getEntryType(con=0x%lx): "
					  "Currently, no implementation for B frame indexing",
					  contextHandle);
	}

	/* check bitmask for reference frame */
	if(typeBitmask & META_PDL_REFERENCE_FRAME)
	{
		isTypeLegal = XTRUE;
		META_PRINT_TRACE_1(
					  "getEntryType(con=0x%lx): "
					  "Currently, no implementation for reference "
					  "frame indexing",
					  contextHandle);
	}

	/* check bitmask for video decode start point */
	if(typeBitmask & META_PDL_VIDEO_DECODE_START_POINT)
	{
		isTypeLegal			= XTRUE;
		*pIsTypeSupported	= XTRUE;
		*pEntryType			= (META_ENTRY_TYPE)META_ENTRY_TYPE_APOINT;

		strcpy(pStrFrameType,"RAP");
	}

	/* check bitmask for self decodable frame (I frame) */
	if(typeBitmask & META_PDL_SELF_DECODABLE_I_FRAME)
	{
		isTypeLegal			= XTRUE;
		*pIsTypeSupported	= XTRUE;

		if(*pEntryType != (META_ENTRY_TYPE)META_ENTRY_TYPE_UNDEFINED)
		{
			*pEntryType |= (META_ENTRY_TYPE)META_ENTRY_TYPE_IFRAME;
			strcat(pStrFrameType," and I_FRAME");
		}
		else /* *pEntryType = META_ENTRY_TYPE_UNDEFINED */
		{
			*pEntryType  = (META_ENTRY_TYPE)META_ENTRY_TYPE_IFRAME;
			strcpy(pStrFrameType,"I_FRAME");
		}
	}

	/* check bitmask for P frame */
	if(typeBitmask & META_PDL_P_FRAME)
	{
		isTypeLegal			= XTRUE;

		/*********** CURRENTLY WE DO NOT STORE P-FRAMES ***********/
#if 0
		*pIsTypeSupported	= XTRUE;

		if(*pEntryType != META_ENTRY_TYPE_UNDEFINED)
		{
			*pEntryType |= META_ENTRY_TYPE_PFRAME;
			strcat(pStrFrameType," and P_FRAME");

		}
		else /* *pEntryType = META_ENTRY_TYPE_UNDEFINED */
		{
			*pEntryType = META_ENTRY_TYPE_PFRAME;
			strcpy(pStrFrameType,"P_FRAME");
		}
#endif
	}

	/* if entry type is still unknown */
	if (   (*pEntryType == (META_ENTRY_TYPE)META_ENTRY_TYPE_UNDEFINED)
		&& (isTypeLegal == XFALSE))
	{
		status = META_FAILURE;

		META_PRINT_ERROR_2(
					  "getEntryType(con=0x%lx, frame type bitmask=%c):"
					  "Invalid frame type",
					  contextHandle,
					  typeBitmask);
	}

	return (status);
}





/* EOF */
