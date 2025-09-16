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
#define FILE_NAME			"meta_pdl.c"
static const char *helloString		= FILE_NAME;
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>      /* for string manipulation functions 
						    and NULL definition */
/* for XDEBUG API */
#include "xdebug_ng.h"
/* project include files */
#include "meta_pdl_prj.h"
#include "meta_pdl.h"	 /* PDL external header file */
#include "meta_pdi.h"    /* PDL internal header file */
#include "meta_utl.h"    /* for MDI utilities API */
#include "meta_stb.h"    /* for definition of META_MAX_PDL_CONTEXTS */
#include "meta_var.h"
#include "meta_ind.h"    /* for MetaIndexRaspEvent */
#include "meta_rpl.h"    /* for MetaSavePmtData */
#include "meta_sri.h"    /* for MetaSrvStoreTransportType */
#include "meta_mw.h"     /* for META_TRANSPORT_STREAM_TYPE definition */
#include "meta_sup.h"    /* for MetaSupStartRecord and MetaSupStopRecord */
#include "meta_man.h"    /* for MetaManDeleteFiles */
#include "meta_utl.h"    /* for MetaUtlStatusToString */


XDEBUG_DEFINE_FILE("meta_pdl",MDI)

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* The following numeric value was taken from meta_rpl */
#define META_PDL_MAX_ALLOWED_DIR_LENGTH      80

/* 
	maximal length of string value 
	(including null-termination character '\0') 
 */
#define META_PDL_MAX_STRING_LENGTH           256

/* 
	the following frame type values were taken from table 28,
	section 6.2.3.5, GD-T138 NDS File Format Specification document
 */
#define META_PDL_VIDEO_DECODE_START_POINT    0x80
#define META_PDL_SELF_DECODABLE_I_FRAME      0x40
#define META_PDL_P_FRAME					 0x20
#define META_PDL_B_FRAME                     0x10
#define META_PDL_REFERENCE_FRAME             0x08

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

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL    moduleDebug = META_MESSAGE_DEBUG;
#endif

static META_PDL_DESC		 metaPdlDescs[META_MAX_PDL_CONTEXTS];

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

static META_STATUS getContextDescByHandle(META_CONTEXT    contextHandle,
										  META_PDL_DESC	  **ppContextDesc);

static XI64 returnPktZeroIfFirstEvent(XBOOL			     isFirst,
								      META_PACKET_NUM    packet);

static META_STATUS storeTransportType(META_CONTEXT	    contextHandle,
									  unsigned char     type);

static META_STATUS storeFrame(META_CONTEXT      contextHandle,
							  XBOOL			    isFirst,
							  META_PDL_EVENT    *pPdlEvent,
							  XBOOL				*pIsTypeSupported);

static META_STATUS indexFirstEntry(META_PDL_DESC     *pContextDesc,
								   META_PACKET_NUM    packet);

static META_STATUS getEntryType(META_CONTEXT       contextHandle,
								char               typeBitmask,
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
	META_STATUS          status;
	int					 i;

	status = META_SUCCESS;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	for(i = 0; i < META_MAX_PDL_CONTEXTS; i++)
	{
		metaPdlDescs[i].contextHandle = META_NULL_HANDLE;
		metaPdlDescs[i].bIndexEntryStored	= XFALSE;
	}

    status = MetaPdlProjInit();

	if(status == META_SUCCESS)
	{
		META_PRINT_0 (moduleDebug, 
					  "MetaPdlInit: meta_pdl_proj module initialized "
					  "successfully");
	}
	else 
	{
		status = META_FAIL_INTERNAL;

		META_PRINT_2 (META_MESSAGE_ERROR,
					  "Error in MetaPdlInit: %d<%s>",
					  status,
					  MetaUtlStatusToString(status));
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlOpenSession(META_FILE_DIR    directoryHandle,
		    				   META_PDL_CON_ID  conId,
							   META_CONTEXT	   *pContextHandle)
{
	META_STATUS      status;
	XI64		     zero64;
	int			     dirLength;
	static char      dirString[META_PDL_MAX_ALLOWED_DIR_LENGTH];
	META_PDL_DESC    *pContextDesc;
	XBOOL			 mdiContextAlloc;

	XDEBUG_DEFINE_FUNC(MetaPdlOpenSession)

	XDEBUG_APIENTER_2(0u, 
					"dir=%s, conId=%u", 
					directoryHandle,
					conId);

	status = META_SUCCESS;
	mdiContextAlloc = XFALSE;
	XI64SetLong(&zero64, 0, 0);
	dirLength = strlen((char *)directoryHandle);

	/* convert directoryHandle to string */
	if(dirLength < META_PDL_MAX_ALLOWED_DIR_LENGTH)
	{
		strcpy(dirString, (char *)directoryHandle);
	}
	else
	{
		strcpy(dirString, "*** dir name is too long ***");
		status = META_FAILURE;
	}

#ifndef XDEBUG_LEVEL_API_ENABLED
	META_PRINT_2  (moduleDebug,
				  "MetaPdlOpenSession(dir=0x%08x<%s>)",
				  directoryHandle,
				  dirString);
#endif

    if (status == META_SUCCESS)
	{
	/* 
	Currently Evolution is PDL is CA based, so we are passing
	content encryption type as CA by default.
	In case if in future, this API will be used, then caller has to pass teh encryption type
	*/
		status = MetaSupStartRecord(NULL,   /* ptr to XCONNECTION */
									directoryHandle,
									zero64, /* append offset */
									NULL,   /* start record nfy func. */
									NULL,   /* stop record nfy func. */
									NULL,   /* error nfy func. */
									META_ACTION_TYPE_PDL,
									META_CONTENT_ENCRYPTION_TYPE_CA,
									pContextHandle);
	}
	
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
			pContextDesc->contextHandle = META_NULL_HANDLE;
		}
	}

	if (status != META_SUCCESS)
	{
		if (mdiContextAlloc == XTRUE)
		{
	   		MetaSupStopRecord(*pContextHandle);
		}
	}
#ifndef XDEBUG_LEVEL_API_ENABLED
	else
	{
		META_PRINT_3 (moduleDebug,
			          "dir=(0x%08x<%s>) successful. Returning context %#x",
				      directoryHandle,
				      dirString,
				      *pContextHandle);
	}
#endif

	XDEBUG_APIEXIT_2(0u,
				"*pContextHandle=%#x returns %s",
				(status == META_SUCCESS) ? *pContextHandle : 0,
				MetaUtlStatusToString(status));

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlCloseSession(META_CONTEXT    contextHandle)
{
	META_STATUS    status;
	META_STATUS    tempStatus;
	META_PDL_DESC *pContextDesc;

	XDEBUG_DEFINE_FUNC(MetaPdlCloseSession)

	XDEBUG_APIENTER_1(0u, 
					"contextHandle=%#x", 
					contextHandle);

	status = META_SUCCESS;
	META_ENSURE_MASTER(contextHandle);

#ifndef XDEBUG_LEVEL_API_ENABLED
	META_PRINT_1  (moduleDebug,
				  "calling MetaPdlCloseSession(con=%#x)",
				  contextHandle);
#endif

	MetaRecordStat(contextHandle, 1);

	if ((tempStatus = MetaPdlProjCloseSession(contextHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	if ((tempStatus = getContextDescByHandle(contextHandle,
										     &pContextDesc)) != META_SUCCESS)
	{
	   status = tempStatus;
  	   META_PRINT_3  (META_MESSAGE_ERROR,
					  "MetaPdlCloseSession(con=%#x): no matching"
					  " PDL descriptor to deallocate %d<%s>",
					  contextHandle,
	                  status,
					  MetaUtlStatusToString(status));
	}
	else
	{
		pContextDesc->bIndexEntryStored	= XFALSE;
		pContextDesc->contextHandle = META_NULL_HANDLE;
	}

	if ((tempStatus = MetaSupStopRecord(contextHandle)) != META_SUCCESS)
	{
		status = tempStatus;
	}

#ifndef XDEBUG_LEVEL_API_ENABLED
	if(status == META_SUCCESS)
	{
		META_PRINT_1 (moduleDebug, 
					  "MetaPdlCloseSession(con=%#x):"
					  " was deallocated successfully",
					  contextHandle);
	}
#endif

	XDEBUG_APIEXIT_2(0u,
					"(con=%#x) returns %s",
					contextHandle,
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaPdlDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_STATUS    status;

	XDEBUG_DEFINE_FUNC(MetaPdlDeleteFiles)

	XDEBUG_APIENTER_1(0u, 
					"dir=%s", 
					directoryHandle);
	
	status = META_SUCCESS;

	status = MetaManDeleteFiles(directoryHandle);

	if(status == META_SUCCESS)
	{
		META_PRINT_1  (moduleDebug,
					  "MetaPdlDeleteFiles(dir=%d):MDI files deleted "
					  "successfully from the given directory",
					  directoryHandle);
	}
	else /* MetaManDeleteFiles failed */
	{
		META_PRINT_3  (META_MESSAGE_ERROR,
					  "Error in MetaPdlDeleteFiles(dir=%d): "
					  "MetaManDeleteFiles returned status=%d<%s>",
					  directoryHandle,
					  status,
					  MetaUtlStatusToString(status));
	}

	XDEBUG_APIEXIT_1(0u,
					"returns %s",
					MetaUtlStatusToString(status));

	return(status);
}

/*===========================================================================*/
META_STATUS MetaPdlStoreEventData(META_CONTEXT	    contextHandle,
								  XBOOL             isFirst,
								  META_PDL_EVENT    *pPdlEvent)
{
	META_STATUS			status;
	XI64				packetNum;
	XBOOL				bIsTypeSupported;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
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
			packetNum = returnPktZeroIfFirstEvent(
									     isFirst,
										 pPdlEvent->packet);
			status = MetaSavePmtData(contextHandle,
									 pPdlEvent->data.pmtData.pPayload,
									 pPdlEvent->data.pmtData.payloadLength,
									 packetNum);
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
		case META_PDL_EVENT_TYPE_PCR:
		case META_PDL_EVENT_TYPE_TIMECODE:
			/* 
				Currently, the implementation DOES NOT support 
				storing of PCR or TIMECODE and just return META_SUCCESS
				in those cases
			 */
			META_PRINT_2 (META_MESSAGE_ALL, 
						  "MetaPdlStoreEventData(con=%#x):"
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

			META_PRINT_7 (META_MESSAGE_ALL,
						  "MetaPdlStoreEventData(con=%#x): "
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
			META_PRINT_1(
				META_MESSAGE_ERROR,
				"MetaPdlStoreEventData(con=%#x): PDL event was NOT stored",
				contextHandle);
		
			META_PRINT_7 (META_MESSAGE_ERROR,
						  "MetaPdlStoreEventData failed(con=%#x)"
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

/*===========================================================================*/
META_STATUS MetaPdlStoreEventDataByName(META_CONTEXT     contextHandle,
									   char				*pVarName,
									   XBOOL             isFirstEventOfItsType,
									   META_PDL_EVENT   *pPdlEvent)
{
	META_STATUS  status;

	XDEBUG_DEFINE_FUNC(MetaPdlStoreEventDataByName)

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(contextHandle);
	UNUSED_ARGUMENT(pVarName);
	UNUSED_ARGUMENT(isFirstEventOfItsType);
	UNUSED_ARGUMENT(pPdlEvent);

	XDEBUG_APIENTER_1(0u, 
					"con=%#x - "
					"API in not supported",
					contextHandle);

	status = META_FAILURE;

	XDEBUG_APIEXIT_1(0u,
					"returns %s",
					MetaUtlStatusToString(status));

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlPrepare(META_CONTEXT					contextHandle,
						   META_PDL_PMT_FORMAT			pmtFormat,
						   int							PMTDataLength,
						   const void				   *pPmtData,
						   META_PDL_PREPARE_INFO	   *pPrepareInfo)
{

	META_STATUS  status;

	XDEBUG_DEFINE_FUNC(MetaPdlPrepare)

	XDEBUG_APIENTER_1(0u, 
					"con=%#x",
					contextHandle);

#ifndef XDEBUG_LEVEL_API_ENABLED
    META_PRINT_1 (moduleDebug,
				  "calling MetaPdlPrepare(con=%#x)",
				  contextHandle);
#endif

	status = MetaPdlProjPrepare (contextHandle,
						         pmtFormat,
					             PMTDataLength,
					             pPmtData,
					             pPrepareInfo);

	XDEBUG_APIEXIT_1(0u,
					"returns %s",
					MetaUtlStatusToString(status));

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlStoreInitialIndexingData(
								  META_CONTEXT				contextHandle,
								  META_PACKET_NUM			packet,
								  META_TIME					time,
								  META_PDL_PMT_FORMAT		pmtFormat,
								  int						PMTDataLength,
								  const void			   *pPmtData)
{

   META_STATUS status;
#if (!defined META_NON_DEBUG) && (defined XDEBUG_LEVEL_API_ENABLED)
	META_HEX64	       hex64Buffer;
	META_HEX64		   hex64Buffer2;
#endif	

   XDEBUG_DEFINE_FUNC(MetaPdlStoreInitialIndexingData)
	
   XDEBUG_APIENTER_3(0u, 
					"con=%#x "
					"packet=%s, time=%s",
					contextHandle,
					MetaUtlXi64ToHex(packet, hex64Buffer),
					MetaUtlXi64ToHex(time,hex64Buffer2));

#ifndef XDEBUG_LEVEL_API_ENABLED
   META_PRINT_1 (moduleDebug,
				 "calling MetaPdlStoreInitialIndexingData(con=%#x)",
				 contextHandle);
#endif

   status =  MetaPdlProjStoreInitialData(
								  contextHandle,
								  packet,
								  time,
								  pmtFormat,
								  PMTDataLength,
								  pPmtData);

   XDEBUG_APIEXIT_1(0u,
					"returns %s",
					MetaUtlStatusToString(status));

   return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlWrapUp(META_CONTEXT		contextHandle)
{
	META_STATUS status;

	XDEBUG_DEFINE_FUNC(MetaPdlWrapUp)

	XDEBUG_APIENTER_1(0u, 
					"con=%#x",
					contextHandle);

#ifndef XDEBUG_LEVEL_API_ENABLED
	META_PRINT_1 (moduleDebug,
				  "calling MetaPdlWrapUp(con=%#x)",
				  contextHandle);
#endif

	status =  MetaPdlProjWrapUp(contextHandle);

   XDEBUG_APIEXIT_1(0u,
					"returns %s",
					MetaUtlStatusToString(status));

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
	META_STATUS    status;
	XBOOL		   foundDescForMdiCon;
	int			   freeMdiConDescIndex;
	int			   i;

	status = META_SUCCESS;
	foundDescForMdiCon = XFALSE;
	freeMdiConDescIndex = 0; /* initialized to prevent compiler warning */

	/* 
		search for a free descriptor for the new MDI context, and 
		make sure that this session was not already been opened
	 */
	for(i = 0;   (status == META_SUCCESS) 
			  && (i < META_MAX_PDL_CONTEXTS); i++)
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

			META_PRINT_1  (META_MESSAGE_ERROR,
						  "initPdlDesc(con=%#x): trying "
						  "to allocate PDL descriptor for given context which"
						  " is already attached to different PDL session",
						  contextHandle);
		}
	} /* end of for loop */

	/* if found a free descriptor for the new MDI context */
	if(   (status == META_SUCCESS) 
	   && (foundDescForMdiCon == XTRUE))
	{
		metaPdlDescs[freeMdiConDescIndex].contextHandle = contextHandle;
		metaPdlDescs[freeMdiConDescIndex].bIndexEntryStored	= XFALSE;
     	*ppPdlDescIndex = &(metaPdlDescs[freeMdiConDescIndex]);
	}
	else /* !foundDescForMdiCon */
	{
		status = META_FAIL_INTERNAL;

		META_PRINT_1  (META_MESSAGE_ERROR,
					  "initPdlDesc(con=%#x): no available "
					  "PDL descriptor to allocate",
					  contextHandle);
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
	META_STATUS    status;
	XBOOL		   foundMatchingDesc;
	int			   i;

	status = META_SUCCESS;
	foundMatchingDesc = XFALSE;

	/* search for the PDL descriptor matching the given MDI context */
	for(i = 0;   (i < META_MAX_PDL_CONTEXTS) 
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

		META_PRINT_1  (META_MESSAGE_ERROR,
					  "getContextDescByHandle(con=%#x): "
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

	XI64SetLong(&zero64, 0, 0);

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
	META_STATUS					  status;
	META_TRANSPORT_STREAM_TYPE    tType;

	status = META_SUCCESS;
	tType = META_TRANSPORT_STREAM_UNDEF;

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
			META_PRINT_3  (META_MESSAGE_ERROR,
						  "storeTransportType(con=%#x, "
						  "transport type=%c<%s>): Invalid transport type",
						  contextHandle,
						  type,
						  pdlTsTypeString[(META_PDL_TS_TYPE)type]);
			break;
	}

	/* if the transport type conversion succeeded, store it */
	if(status == META_SUCCESS)
	{
		status = MetaSrvStoreTransportType(contextHandle,
										   tType);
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
							  META_PDL_EVENT    *pPdlEvent,
							  XBOOL				*pIsTypeSupported)
{
	META_STATUS        status;
	META_ENTRY_TYPE    entryType;
	char               strFrameType[META_PDL_MAX_STRING_LENGTH];
	XULONG			   frameLength;
	META_PDL_DESC     *pContextDesc;
	META_PTS			invalidPts;
#ifndef META_NON_DEBUG
	META_HEX64	       hex64Buffer;
	META_HEX64		   hex64Buffer2;
#endif	

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(isFirst);

	status				= META_SUCCESS;
	*pIsTypeSupported	= XFALSE;
	MetaUtlSetInvalidUI64(&invalidPts);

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
			entryType = META_ENTRY_TYPE_TIME;
			strcpy(strFrameType,"TIME BASED");
			frameLength = 0;
			*pIsTypeSupported = XTRUE;
		}
		else /* pPdlEvent->type == META_PDL_EVENT_TYPE_FRAME */
		{
			status = getEntryType(contextHandle,
								  pPdlEvent->data.frameData.typeBitmask,
								  pIsTypeSupported,
								  &entryType,
								  (char *)&strFrameType);

			frameLength = pPdlEvent->data.frameData.length;
		}
	}

	/* if succeeded to determine the entry type */
	if(status == META_SUCCESS)
	{
		/* Only if this type should be stored, store it */
		if (*pIsTypeSupported == XTRUE)
		{
			status = MetaIndexRecordEntry(contextHandle,
										  pPdlEvent->timeOffset,
										  pPdlEvent->packet,
										  entryType,
     									  frameLength,
									      invalidPts);
		}

		/* if indexing succeeded */
		if(status == META_SUCCESS)
		{
			pContextDesc->bIndexEntryStored = XTRUE;

			META_PRINT_6(
				META_MESSAGE_ALL,
				"storeFrame(con=%#x) succeeded: isFirst=%d"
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
			META_PRINT_4(
				META_MESSAGE_ERROR,
				"storeFrame(con=%#x):MetaIndexRecordEntry "
				" returned status=%d<%s>. isFirst =%d",
				contextHandle,
				status,
				MetaUtlStatusToString(status),
				isFirst);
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
	META_STATUS        status;
	META_PACKET_NUM    zeroPacket;
    META_TIME          zeroTime;
	META_PTS			invalidPts;
#ifndef META_NON_DEBUG
	META_HEX64	       hex64Buffer;
#endif	

	status = META_SUCCESS;
	MetaUtlSetInvalidUI64(&invalidPts);

	META_PRINT_1 (moduleDebug, 
				  "indexFirstEntry(MDI context=%#x)",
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
	     XI64SetLong(&zeroTime, 0, 0);
         XI64SetLong(&zeroPacket, 0, 0);

		 status = MetaIndexRecordEntry(pContextDesc->contextHandle,
									   zeroTime,
                                       zeroPacket,
                                       META_ENTRY_TYPE_TIME,
                                       0,
									   invalidPts);
        if(status != META_SUCCESS)
        {
            META_PRINT_3(
				META_MESSAGE_ERROR, 
				"indexFirstEntry(con=%#x, pkt=%s):"
				" MetaIndexRecordEntry returned status=%d"
				" (failed to store the first index entry)",
                pContextDesc->contextHandle,
				MetaUtlXi64ToHex(packet, hex64Buffer),
				status);
        }
        else
        {
            META_PRINT_2(
				moduleDebug, 
				"indexFirstEntry(con=%#x, pkt=%s) storing entry at 0",
                pContextDesc->contextHandle,
				MetaUtlXi64ToHex(packet, hex64Buffer));
	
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
								char				typeBitmask,
								XBOOL			   *pIsTypeSupported,
								META_ENTRY_TYPE    *pEntryType,
								char               *pStrFrameType)
{
	META_STATUS    status;
	XBOOL		   isTypeLegal;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(contextHandle);

	status				= META_SUCCESS;
	isTypeLegal			= XFALSE;
	*pIsTypeSupported	= XFALSE;
	*pEntryType			= META_ENTRY_TYPE_UNDEFINED;

	/* check bitmask for B frame */
	if(typeBitmask & META_PDL_B_FRAME)
	{
		isTypeLegal = XTRUE;
		META_PRINT_1 (META_MESSAGE_ALL, 
					  "getEntryType(con=%#x): "
					  "Currently, no implementation for B frame indexing",
					  contextHandle);				
	}

	/* check bitmask for reference frame */
	if(typeBitmask & META_PDL_REFERENCE_FRAME)
	{
		isTypeLegal = XTRUE;
		META_PRINT_1 (META_MESSAGE_ALL, 
					  "getEntryType(con=%#x): "
					  "Currently, no implementation for reference "
					  "frame indexing",
					  contextHandle);				
	}		

	/* check bitmask for video decode start point */
	if(typeBitmask & META_PDL_VIDEO_DECODE_START_POINT)
	{
		isTypeLegal			= XTRUE;
		*pIsTypeSupported	= XTRUE;
		*pEntryType			= META_ENTRY_TYPE_APOINT;
		
		strcpy(pStrFrameType,"RAP");		
	}

	/* check bitmask for self decodable frame (I frame) */
	if(typeBitmask & META_PDL_SELF_DECODABLE_I_FRAME)
	{
		isTypeLegal			= XTRUE;
		*pIsTypeSupported	= XTRUE;

		if(*pEntryType != META_ENTRY_TYPE_UNDEFINED)
		{
			*pEntryType |= META_ENTRY_TYPE_IFRAME;
			strcat(pStrFrameType," and I_FRAME");
		}
		else /* *pEntryType = META_ENTRY_TYPE_UNDEFINED */
		{
			*pEntryType  = META_ENTRY_TYPE_IFRAME;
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
	if (   (*pEntryType == META_ENTRY_TYPE_UNDEFINED)
		&& (isTypeLegal == XFALSE))
	{
		status = META_FAILURE;

		META_PRINT_2 (META_MESSAGE_ERROR, 
					  "getEntryType(con=%#x, frame type bitmask=%c):"
					  "Invalid frame type",
					  contextHandle,
					  typeBitmask);
	}

	return (status);
}





/* EOF */
