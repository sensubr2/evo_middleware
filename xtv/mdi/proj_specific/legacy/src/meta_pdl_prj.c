/******************************************************************************
 *
 * meta_pdl_proj.c -- Project specific PDL implementation file
 *
 * This file contains the source code that implements project specific 
 * functionality for PDL.
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_pdl_proj.c"
static const char *helloString		= FILE_NAME;
#endif

/* for XDEBUG API */
#include "xdebug_ng.h"

#include "meta_def.h"
#include "meta_stb.h"    /* for definition of META_MAX_PDL_CONTEXTS */
#include "meta_utl.h"
#include "meta_sri.h"    /* for MetaSrvStoreVideoEncodingType */

#include "meta_sri.h"
#include "meta_var.h"
#include "ndstypes.h"    /* needed for meta_ver.h include */
#include "meta_srv.h"    /* for META_SESSION defined in meta_ver.h */
#include "meta_ver.h"
#include "meta_pdl_prj.h"
#include "meta_pdl.h"
#include "meta_pdi.h"
#include "meta_pmt.h"    /* for PMT parsing functionality */
#include "rasp_com.h"    /* for definitions of 
                            COMMON_CHANGES_ES_TO_NOT_SCRAMBLED, 
							COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED and 
							COMMON_CHANGES_ES_TO_ODD_SCRAMBLED */
#include "ca_meta.h"     /* for CAMETA API */
#include "meta_mw.h"     /* for META_ENCODING_STREAM_TYPE type definition */
#include "porting.h"     /* for semaphores API */

XDEBUG_DEFINE_FILE("meta_pdl_prj",MDI)

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_ECMS (10)

typedef struct _STREAM_PIDS {
	int					   uniqueEcmPidsLength;
	XUSHORT				   uniqueEcmPids[MAX_ECMS];
	int					   pidInfoArrSize;									
	META_PDL_PID_INFO	   pPidInfoArr[META_PDL_MAX_PID_NUM_PER_SESSION];	
} STREAM_PIDS;

typedef struct META_PDL_PROJ_DESC_
{
	META_CONTEXT			contextHandle;
	XCONNECTION				connectionHandle;
	NDS_ULONG				verConHandle;
	META_STATUS				verOpEndStatus;
	STREAM_PIDS				stream_pids;
} META_PDL_PROJ_DESC;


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
static META_MESSAGE_LEVEL		moduleDebug		= META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		fullModuleDebug	= META_MESSAGE_NONE;
#endif

static META_PDL_PROJ_DESC		metaPdlProjDescs[META_MAX_PDL_CONTEXTS];

/*
	Define a semaphore (for each PDL context) to convert the asynchronous
	meta_ver API into the synchronous PDL API
 */
static META_OS_SEMAPHORE     pdlSemaphores[META_MAX_PDL_CONTEXTS];

#ifndef META_NON_DEBUG
static const char   *pdlEncTypeString[] = {
							"META_PDL_ENC_TYPE_UNDEF",
							"META_PDL_ENC_TYPE_VIDEO_MPEG2",
							"META_PDL_ENC_TYPE_VIDEO_AVC",
                                                        "META_PDL_ENC_TYPE_VIDEO_HEVC",
							"META_PDL_ENC_TYPE_AUDIO",
							"META_PDL_ENC_TYPE_LAST"};

static const char   *pdlPolValString[] = {
							"META_PDL_POL_VAL_CLEAR",
							"META_PDL_POL_VAL_ODD",
							"META_PDL_POL_VAL_EVEN",
							"META_PDL_POL_VAL_LAST"};
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< local (static) functions prototypes >>>>>>>>>>>>>>>>>>*/



static META_STATUS initPdlProjDesc(META_CONTEXT			 contextHandle,
								   XCONNECTION			 connectionHandle,
								   META_PDL_PROJ_DESC    **ppContextDesc);

static META_STATUS getEncodingType (PMT_PARSED_PMT *parsedPmt, 
									META_PDL_ENC_TYPE *encType);

static META_STATUS storeEncodingType(META_CONTEXT	      contextHandle,
									 META_PDL_ENC_TYPE    type);

static META_STATUS getContextProjDescByHandle(META_CONTEXT          contextHandle,
										      META_PDL_PROJ_DESC  **ppContextDesc,
											  int				   *pPdlProjDescIndex);
										   

static void verifierProcessingDoneNotify(META_CONTEXT			contextHandle,
										 META_VER_OP_TYPE       opType,
										 META_STATUS			opEndStatus);

static void getStreamPids(PMT_PARSED_PMT				*parsedPmt, 
					      STREAM_PIDS			        *pids);

static void getEcmPidFromDescriptorLoop(PMT_PARSER_DESCRIPTOR *descriptorLoop,
                                        int					  descriptorCount,
									    XUSHORT				  *ecmPid);

static META_STATUS addCaComp(META_CONTEXT    contextHandle,
							 XUSHORT  		 ecmPid);

static META_STATUS addStreamComp(META_CONTEXT    contextHandle,
								 XUSHORT         esPid,
								 XUSHORT 	     ecmPid);

static META_STATUS removeCaComp(META_CONTEXT    contextHandle,
								XUSHORT  		ecmPid);


static META_STATUS removeStreamComp(META_CONTEXT    contextHandle,
									XUSHORT         esPid,
									XUSHORT 	    ecmPid);


static XI64 returnPktZeroIfFirstEvent(XBOOL			     isFirstEventOfItsType,
								      META_PACKET_NUM    packet);

static META_STATUS convertPdlPolValToScramblingType(
								META_PDL_POL_VAL    pdlPolVal,
								XUCHAR              *pScramblingType);


static META_STATUS acquirePDLSem(META_CONTEXT    contextHandle);

static META_STATUS releasePDLSem(META_CONTEXT    contextHandle);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< MDI Logic interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/

META_STATUS MetaPdlProjInit	(void)
{

	META_STATUS			 status;
	int					 i;
	int					 osStatus;
	META_OS_SEMAPHORE    *pSemaphore;

	XDEBUG_DEFINE_FUNC(MetaPdlProjInit)

	status = META_SUCCESS;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	for(i = 0; i < META_MAX_PDL_CONTEXTS; i++)
	{
		metaPdlProjDescs[i].contextHandle = META_NULL_HANDLE;
		metaPdlProjDescs[i].verConHandle = META_NULL_HANDLE;
		metaPdlProjDescs[i].verOpEndStatus = META_SUCCESS;
	}

	/* create a semaphore for each Context, initially available */
	for(pSemaphore = &pdlSemaphores[0];
		   (status == META_SUCCESS) 
		&& (pSemaphore < &pdlSemaphores[META_MAX_PDL_CONTEXTS]);
		pSemaphore++)
	{
		XDEBUG_EXTBEFORE_0(0u, "NDS_OS_CreateSemaphore "
					"of pdl semaphore");

		osStatus = NDS_OS_CreateSemaphore(pSemaphore, 1);

		XDEBUG_EXTAFTER_1(0u, "NDS_OS_CreateSemaphore "
					"of pdl semaphore returned %d",
					osStatus);

		if(osStatus != NDS_OS_STATUS_OK)
		{
			status = META_FAIL_RTOS;

			META_PRINT_1 (META_MESSAGE_FATAL,
				          "MetaPdlProjInit:NDS_OS_CreateSemaphore "
						  "returned OS status=%d",
						  osStatus);						  
		}
	}

    if (status == META_SUCCESS)
	{
		status = MetaVerifierRegProcessingDoneNotify(
						verifierProcessingDoneNotify);
	}
	if(status == META_SUCCESS)
	{
		META_PRINT_0 (moduleDebug, 
					  "MetaPdlProjInit: meta_pdl_prj module initialized "
					  "successfully");
	}
	else /* MetaVerifierRegProcessingDoneNotify failed */
	{
		status = META_FAIL_INTERNAL;

		META_PRINT_2 (META_MESSAGE_FATAL,
					  "Error in MetaPdlProjInit: %d<%s>",
					  status,
					  MetaUtlStatusToString(status));
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjOpenSession(META_CONTEXT	     contextHandle,
					     	       META_PDL_CON_ID   conId)
{

	META_STATUS		     status;
	META_PDL_PROJ_DESC   *pContextDesc;


	META_PRINT_2 (moduleDebug,
				  "Calling MetaPdlProjOpenSession(con=%#x, conId=%u",
				  contextHandle, 
				  conId);

	status = initPdlProjDesc(contextHandle,
		                    (XCONNECTION) conId, 
							&pContextDesc);

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjCloseSession(META_CONTEXT	     contextHandle)
{

	META_STATUS				status;
	META_PDL_PROJ_DESC	   *pContextDesc;
	int				    	pdlProjDescIndex;

	META_PRINT_1 (moduleDebug,
				  "calling MetaPdlProjCloseSession(con=%#x)",
				  contextHandle);

	status = getContextProjDescByHandle(contextHandle,
							    	    &pContextDesc,
										&pdlProjDescIndex);

	if (status == META_SUCCESS)
	{
        /* terminate the session */
		pContextDesc->contextHandle = META_NULL_HANDLE;
		pContextDesc->verConHandle = META_NULL_HANDLE;
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjStoreInitialData(
								  META_CONTEXT				contextHandle,
								  META_PACKET_NUM			packet,
								  META_TIME					time,
								  META_PDL_PMT_FORMAT		pmtFormat,
								  int						PMTDataLength,
								  const void			   *pPmtData)

{

    META_STATUS				status;
	META_PDL_ENC_TYPE	    encType;
	META_PDL_PROJ_DESC	   *pContextDesc;
	XBOOL					bSemAcq;
	PMT_PARSED_PMT			parsedPmt;
	int				    	pdlProjDescIndex;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(packet);
	UNUSED_ARGUMENT(time);
	UNUSED_ARGUMENT(pmtFormat);

	bSemAcq = XFALSE;

	status = MetaPdlPmtParsePmt ((char *)pPmtData, PMTDataLength, &parsedPmt);

	if (status == META_SUCCESS)
	{
        status = getEncodingType (&parsedPmt, &encType);
	}

	if (status == META_SUCCESS)
	{
		status = storeEncodingType(contextHandle, encType);
	}


	status = acquirePDLSem(contextHandle);

	if (status == META_SUCCESS)
	{
		bSemAcq = XTRUE;
		/* 
			search the matching PDL descriptor for the given MDI context 
		 */
		status = getContextProjDescByHandle(contextHandle,
									    	&pContextDesc,
											&pdlProjDescIndex);									    
	}
	if(status == META_SUCCESS)
	{
		status = MetaVerifierStoreFixedData(contextHandle);
	}
	
	if(status == META_SUCCESS)
	{
		/* 
			lock on the semaphore until verifierProcessingDoneNotify
			- the fixed Data storing notification function - will
			release it
		 */
		status = acquirePDLSem(contextHandle);
	}
	else 
	{
		META_PRINT_3 (META_MESSAGE_FATAL,
					  "MetaPdlProjStoreInitialData(con=%#x): "
					  "MetaVerifierStoreFixedData returned status=%d<%s>",
					  contextHandle,						  
					  status,
					  MetaUtlStatusToString(status));
	}
		
	/* 
		if we are here, the fixed data storing notification returned,
		the PDL context semaphore was released,
		and now we must release the semaphore again to make it
		available for next time
	 */
	if (status == META_SUCCESS)
	{
		status = releasePDLSem(contextHandle);

		/*
			Setting bSemAcq to XFALSE in order to prevent releasing the
			sem twice - if we are here then it is either releasePDLSem
			(for the 2nd call to acquire) was already called and no
			need to call again. Even if the call failed - there
			is no point in calling releasePDLSem again.
		*/
		bSemAcq = XFALSE;
	}

	/* 
		return the status which was returned by the 
		fixed Data storing notification function
	 */
	if (status == META_SUCCESS)
	{
		status = pContextDesc->verOpEndStatus;
	}

	if (bSemAcq == XTRUE)
	{
		releasePDLSem(contextHandle);
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjPrepare (META_CONTEXT					contextHandle,
							    META_PDL_PMT_FORMAT				pmtFormat,
						        int								PMTDataLength,
						        const void					   *pPmtData,
							    META_PDL_PREPARE_INFO		   *pPrepareInfo)
{	
    META_STATUS			    status;
	PMT_PARSED_PMT			parsedPmt;
	META_PDL_PROJ_DESC	   *pContextDesc;
	STREAM_PIDS            *pStreamPids;
	int                     i;
	int						j;
	int					    index;
	int				    	pdlProjDescIndex;

	/* To avoid compiler warnings, index is initialized to 0 */
	index = 0;
	/* UNUSED_ARGUMENT macro bellow is intended to silence the compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(pmtFormat);
	
	status = MetaPdlPmtParsePmt ((char *) pPmtData, PMTDataLength, &parsedPmt);

	/* search the matching PDL project descriptor for the given MDI context */
	if(status == META_SUCCESS)
	{
		status = getContextProjDescByHandle(contextHandle,
							    			&pContextDesc,
											&pdlProjDescIndex);
	}

	if(status == META_SUCCESS)
	{
		pStreamPids = &(pContextDesc->stream_pids);
		getStreamPids(&parsedPmt, pStreamPids);

		/* if content has ECMS it is scrambled, so add CA/Stream components */
		if (pStreamPids->uniqueEcmPidsLength > 0)
		{
			/* 
				if no verifier context was allocated for this session yet -
				allocate it (this scenario will occur only on the first call to 
				addCaComp for a certain PDL session)
			 */
			if(pContextDesc->verConHandle == META_NULL_HANDLE)
			{
				status = MetaVerifierReqCaComponentHandle(
							contextHandle,
							META_ACTION_TYPE_PDL,
							&pContextDesc->verConHandle);
			}
			if (status == META_SUCCESS)
			{
				for (i=0; (i < pStreamPids->uniqueEcmPidsLength) && (status == META_SUCCESS); i++)
				{
					index = i;
					status = addCaComp(contextHandle, pStreamPids->uniqueEcmPids[i]);
				}
				if (status != META_SUCCESS)
				{
					for (j=0; (j < index); j++) 
					{
						removeCaComp(contextHandle, pStreamPids->uniqueEcmPids[j]);
					}

				}

			}

			if (status == META_SUCCESS)
			{
				for (i=0; (i < pStreamPids->pidInfoArrSize) && (status == META_SUCCESS); i++)
				{
					if (pStreamPids->pPidInfoArr[i].ecmPid != META_PDL_INVALID_PID)
					{
						index = i;
						status = addStreamComp(contextHandle, 
											   pStreamPids->pPidInfoArr[i].esPid,
											   pStreamPids->pPidInfoArr[i].ecmPid);
					}
				}
				if (status != META_SUCCESS)
				{
					for (j=0; (j < index); j++) 
					{
						if (pStreamPids->pPidInfoArr[i].ecmPid != META_PDL_INVALID_PID)
						{
							removeStreamComp(contextHandle,
											  pStreamPids->pPidInfoArr[j].esPid,
											  pStreamPids->pPidInfoArr[j].ecmPid);
						}
					}
					for (j=0; (j < pStreamPids->uniqueEcmPidsLength); j++) 
					{
						removeCaComp(contextHandle, pStreamPids->uniqueEcmPids[j]);
					}
				}
			}
		}
	}

	if (status == META_SUCCESS)
	{
		pPrepareInfo->pidInfoArrSize = pStreamPids->pidInfoArrSize;
        for (i = 0; i < pStreamPids->pidInfoArrSize; i++)
		{
			pPrepareInfo->pPidInfoArr[i].esPid = pStreamPids->pPidInfoArr[i].esPid;
			pPrepareInfo->pPidInfoArr[i].ecmPid = pStreamPids->pPidInfoArr[i].ecmPid;
		}
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjStorePecm(META_CONTEXT      contextHandle,
								 XBOOL			   isFirst,
								 META_PDL_EVENT    *pPdlEvent)
{
	META_STATUS			   status;
	int					   caMetaStatus;
	META_PDL_PROJ_DESC    *pContextDesc;
	XUCHAR				   tag[META_TAG_MAX];
	META_PACKET_NUM		   pecmPacket;
	XBOOL		           bSemAcq;
	int				       pdlProjDescIndex;



	bSemAcq = XFALSE;

	status = acquirePDLSem(contextHandle);

	if(status == META_SUCCESS)
	{
		bSemAcq = XTRUE;
		/* search the matching PDL descriptor for the given MDI context */
		status = getContextProjDescByHandle(contextHandle,
									    	&pContextDesc,
											&pdlProjDescIndex);
	}

	if(status == META_SUCCESS)
	{
		pecmPacket = returnPktZeroIfFirstEvent(isFirst,
											   pPdlEvent->packet);

		/* 
			convert PDL event packet number to tag,
			and zero the packet if first PECM
		 */
		status = MetaUtlIntToMsb(&pecmPacket,
								 tag,
								 META_TAG_MAX);
	}

	if (status == META_SUCCESS)
	{
		caMetaStatus = CAMETA_StoreControlPacket(
						   pContextDesc->verConHandle,
						   (NDS_BYTE*)pPdlEvent->data.pecmData.payload,
						   pPdlEvent->data.pecmData.payloadLength,
						   pPdlEvent->pid,
						   (NDS_BYTE)pPdlEvent->data.pecmData.polarity,
						   (NDS_BYTE*)tag,
						   META_TAG_MAX, /* tag length */
						   (NDS_BYTE*)pPdlEvent->data.pecmData.indexInfo,
						   pPdlEvent->data.pecmData.indexInfoLength);

		if(caMetaStatus == CAMETA_OK)
		{
			/* 
				lock on the semaphore until 
				verifierProcessingDoneNotify - the PECM storing 
				notification function - will
				release it
			 */
			status = acquirePDLSem(contextHandle);
			
			/* 
				if we are here, the PECM storing notification returned,
				the PDL context semaphore was released,
				and now we must release the semaphore again to make it
				available for next time
			 */
			if (status == META_SUCCESS)
			{
				status = releasePDLSem(contextHandle);
			}

			/*
				Setting bSemAcq to XFALSE in order to prevent releasing the
				sem twice - if we are here than it is either 
				releasePDLSem (for the 2nd call to acquire) was 
				already called and no need to call again. Even if the call
				failed - there is no point in calling releasePDLSem
				again.
			*/
			bSemAcq = XFALSE;
			
			/* 
				return the status which was returned by the PECM
				storing notification function
			 */
			if (status == META_SUCCESS)
			{
				status = pContextDesc->verOpEndStatus;
			}
		}
		else /* CAMETA_StoreControlPacket failed */
		{
			status = META_FAIL_INTERNAL;

			META_PRINT_3(
				META_MESSAGE_FATAL,
				"storePecm(con=%#x): CAMETA_StoreControlPacket returned "
				"status=%d. isFirst=%d",
				contextHandle,
				caMetaStatus,
				isFirst);
		}
	}

	if (bSemAcq == XTRUE)
	{
		releasePDLSem(contextHandle);
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjStoreScramblingPolarity(META_CONTEXT      contextHandle,
							                   META_PDL_EVENT    *pPdlEvent)
{
	META_STATUS		       status;
	META_PDL_PROJ_DESC    *pContextDesc;
	XUCHAR			       pidScrambling;	
	XBOOL		           bSemAcq;
	int				       pdlProjDescIndex;



	bSemAcq = XFALSE;

	/* convert the PDL event polarity to scrambling polarity values */
	status = convertPdlPolValToScramblingType(
					pPdlEvent->data.scramble_polarity_data.polarity,
					&pidScrambling);

	if(status == META_SUCCESS)
	{
		status = acquirePDLSem(contextHandle);
	}

	if (status == META_SUCCESS)
	{
		bSemAcq = XTRUE;
		/* 
			search the matching PDL descriptor 	for the given MDI context 
		 */
		status = getContextProjDescByHandle(contextHandle,
							    			&pContextDesc,
										    &pdlProjDescIndex);
	}

	if(status == META_SUCCESS)
	{
		status = MetaVerifierStoreScramblingPolarity(
											contextHandle,
											pPdlEvent->pid,
											pidScrambling,
											pPdlEvent->packet);
	}
	
	if(status == META_SUCCESS)
	{
		/* 
			lock on the semaphore until verifierProcessingDoneNotify
			- the scrambling polarity storing notification function - 
			will release it
		 */
		status = acquirePDLSem(contextHandle);
	}
	else /* MetaVerifierStoreScramblingPolarity failed */
	{
		META_PRINT_3(
			META_MESSAGE_FATAL,
			"storeScramblingPolarity(con=%#x "
			"MetaVerifierStoreScramblingPolarity returned status=%d<%s>",
			contextHandle,
			status,
			MetaUtlStatusToString(status));
	}	

	/* 
		if we are here, the scrambling polarity storing 
		notification returned, the PDL context semaphore was 
		released, and now we must release the semaphore again 
		to make it available for next time
	 */
	if (status == META_SUCCESS)
	{
		status = releasePDLSem(contextHandle);
		
		/*
			Setting bSemAcq to XFALSE in order to prevent releasing the
			sem twice - if we are here than it is either
			releasePDLSem (for the 2nd call to acquire) was
			already called and no need to call again. Even if the call
			failed - there is no point in calling releasePDLSem 
			again.
		*/
		bSemAcq = XFALSE;
	}



	/* 
		return the status which was returned by the 
		scrambling polarity storing notification function
	 */
	if (status == META_SUCCESS)
	{
		status = pContextDesc->verOpEndStatus;
	}

	if (bSemAcq == XTRUE)
	{
		releasePDLSem(contextHandle);
	}

	return (status);
}
/*===========================================================================*/

META_STATUS MetaPdlProjWrapUp(META_CONTEXT		contextHandle)
{
	META_STATUS				status;
	META_STATUS				tempStatus;
	META_PDL_PROJ_DESC	   *pContextDesc;
	STREAM_PIDS            *pStreamPids;
	int                     i;
	int				    	pdlProjDescIndex;

	META_PRINT_1 (moduleDebug,
				  "calling MetaPdlProjWrapUp(con=%#x)",
				  contextHandle);

	status = getContextProjDescByHandle(contextHandle,
							    	    &pContextDesc,
										&pdlProjDescIndex);

	if (status == META_SUCCESS)
	{
		pStreamPids = &(pContextDesc->stream_pids);

		/* make sure stream is scrambled */
		if (pStreamPids->uniqueEcmPidsLength > 0) 
		{
			/* when removing Stream/CA components, continue despite errors */
			for (i=0; (i < pStreamPids->pidInfoArrSize); i++) 
			{
				if (pStreamPids->pPidInfoArr[i].ecmPid != META_PDL_INVALID_PID)
				{
					tempStatus = removeStreamComp(contextHandle,
								   	      pStreamPids->pPidInfoArr[i].esPid,
										  pStreamPids->pPidInfoArr[i].ecmPid);
					if (tempStatus != META_SUCCESS)
					{
						status = tempStatus;
					}
				}
			}

			for (i=0; (i < pStreamPids->uniqueEcmPidsLength); i++) 
			{
				tempStatus = removeCaComp(contextHandle, pStreamPids->uniqueEcmPids[i]);
				if (tempStatus != META_SUCCESS)
				{
					status = tempStatus;
				}
			}
		}
		else
		{
            META_PRINT_0 (moduleDebug, 
				          "MetaPdlProjWrapUp: Stream is not scrambled!");
		}
	}

	return (status);
}


/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
/**   @brief Initialize a new PDL project descriptor with the given MDI context
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] connectionHandle xconnection for the PDL context
  *   @param[out] ppPdlProjDescIndex allocated PDL project descriptor
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAIL_INTERNAL If this request failed due to
  *           an identical PDL project session that was already opened OR due to
  *			  lack of available PDL project desctiptors
  *	  @pre a MDI context was opened for this PDL project session
  */
/*---------------------------------------------------------------------------*/
static META_STATUS initPdlProjDesc(META_CONTEXT			contextHandle,
								   XCONNECTION			connectionHandle,
							       META_PDL_PROJ_DESC   **ppPdlProjDescIndex)
{
	META_STATUS    status;
	XBOOL		   foundDescForMdiCon;
	int			   freeMdiConDescIndex;
	int			   i;

	status = META_SUCCESS;
	foundDescForMdiCon = XFALSE;
	freeMdiConDescIndex = 0;

	/* 
		search for a free descriptor for the new MDI context, and 
		make sure that this session was not already been opened
	 */
	for(i = 0;   (status == META_SUCCESS) 
			  && (i < META_MAX_PDL_CONTEXTS); i++)
	{
		/* if there is a free descriptor for the new MDI context */
		if(	  (foundDescForMdiCon == XFALSE)
		   && (metaPdlProjDescs[i].contextHandle == META_NULL_HANDLE))
		{
			/* save the index of the free descriptor */
			foundDescForMdiCon = XTRUE;
			freeMdiConDescIndex = i;
		}

		/* if the new MDI context was already attached to a PDL session */
		if(metaPdlProjDescs[i].contextHandle == contextHandle)
		{
			status = META_FAIL_INTERNAL;

			META_PRINT_1 (META_MESSAGE_FATAL,
						  "initPdlProjDesc(con=%#x): trying to allocate "
						  " PDL descriptor for given context which is already"
						  " attached to different PDL project session",
						  contextHandle);
		}
	} /* end of for loop */

	/* if found a free descriptor for the new MDI context */
	if(   (status == META_SUCCESS) 
	   && foundDescForMdiCon == XTRUE)
	{
		metaPdlProjDescs[freeMdiConDescIndex].contextHandle = contextHandle;
		metaPdlProjDescs[freeMdiConDescIndex].connectionHandle = connectionHandle;
		metaPdlProjDescs[freeMdiConDescIndex].verConHandle = META_NULL_HANDLE;
	    *ppPdlProjDescIndex = &(metaPdlProjDescs[freeMdiConDescIndex]);

	}
	else /* !foundDescForMdiCon */
	{
		status = META_FAIL_INTERNAL;

		META_PRINT_1 (META_MESSAGE_FATAL,
					  "initPdlProjDesc(con=%#x): no available "
					  "PDL project descriptor to allocate",
					  contextHandle);
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief notification function for end of verifier processing for a given
  *          verifier operation
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] opType the Verifier operation type
  *   @param[in] status the end of processing status for the given operation
  */
/*---------------------------------------------------------------------------*/
static void verifierProcessingDoneNotify(META_CONTEXT			contextHandle,
										 META_VER_OP_TYPE       opType,
										 META_STATUS			opEndStatus)
{
	META_STATUS					status;
	META_PDL_PROJ_DESC		   *pContextDesc;
	MASTER_CONTEXT_INFO			masterConInfo;
	int				    	    pdlProjDescIndex;


	/*	get master context info - 
		to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(contextHandle, XTRUE, &masterConInfo);

	if(status == META_SUCCESS)
	{
		/* sanity checks */
		if(masterConInfo.actionType != META_ACTION_TYPE_PDL)
		{
			META_PRINT_3(
				META_MESSAGE_FATAL,
				"verifierProcessingDoneNotify(con=%#x, "
				"action type=%d, opType=%d): Invalid action type",
				contextHandle,
				masterConInfo.actionType,
				opType);
		}
		else if(   (opType != META_VER_OP_TYPE_STORE_PECM)
				&& (opType != META_VER_OP_TYPE_STORE_SP)
				&& (opType != META_VER_OP_TYPE_STORE_FIXED_DATA)
				&& (opType != META_VER_OP_ADD_CA_COMP)
				&& (opType != META_VER_OP_ADD_STREAM_COMP)
				&& (opType != META_VER_OP_REM_CA_COMP)
				&& (opType != META_VER_OP_REM_STREAM_COMP))
		{
			META_PRINT_2 (META_MESSAGE_FATAL,
						  "verifierProcessingDoneNotify(con=%#x, opType=%d):"
						  " Invalid Verifier operation type",
						  contextHandle,
						  opType);
		}
		else /* passed sanity checks */
		{
			/* search the matching PDL descriptor for the given MDI context */
			status = getContextProjDescByHandle(contextHandle,
												&pContextDesc,
												&pdlProjDescIndex);

			if(status == META_SUCCESS)
			{
				/* 
					set the Verifier-operation's end of processing status 
					in the PDL context 
				 */
				pContextDesc->verOpEndStatus = opEndStatus;

				/* release the PDL context semaphore */
				status = releasePDLSem(contextHandle);
				
				if(status == META_SUCCESS)
				{
					META_PRINT_2 (moduleDebug,
								  "verifierProcessingDoneNotify(con=%#x, "
								  "opType=%d): Verifier's "
								  "end of operation processing status was "
								  "successfully set, and context sem. released",
								  contextHandle,
								  opType);				
				}
			}
		} /* end of else (sanity checks passed) */
	}
	else
	{
		return;
	}
}

/*===========================================================================*/
/**   @brief Retrieve encoding type of PMT
  *
  *   Retrieves encoding type of video stream in PMT.  If no video stream is available,
  *   the encoding type of an audio stream is returned.
  *
  *   @param[in] parsedPmt Pointer to the parsed PMT
  *
  *   @param[out] encType  The encoding type
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *
  */
/*---------------------------------------------------------------------------*/
static META_STATUS getEncodingType (PMT_PARSED_PMT *parsedPmt, 
									META_PDL_ENC_TYPE *encType)
{

	META_STATUS			status = META_SUCCESS;
	int					i = 0;
	META_PDL_ENC_TYPE	lastAVType = META_PDL_ENC_TYPE_UNDEF;
    XBOOL				foundVideoStream = XFALSE;


	/* Requirement: if there's a video encoding type sent it. if not, send the audio one. */
	if (parsedPmt->ComponentCount <= 0) 
	{
       META_PRINT_1(META_MESSAGE_FATAL, 
		            "MetaPdlPmtGetEncodingType: Component count is %d!", 
					parsedPmt->ComponentCount);
	   status = META_FAIL_INTERNAL;

	}

	if (status == META_SUCCESS)
	{

		for (i=0; (i <parsedPmt->ComponentCount) && (foundVideoStream == XFALSE); i++)
		{
			switch (parsedPmt->components[i].streamType) {

				case STREAM_TYPE_ITU_U_REC_H_262:
					lastAVType = META_PDL_ENC_TYPE_VIDEO_MPEG2;				
					break;

				case STREAM_TYPE_DVB_AVC_HD_REF_SVC:
					lastAVType = META_PDL_ENC_TYPE_VIDEO_AVC;				
					break;
			
				case STREAM_TYPE_ITU_T_H_265_HEVC_VIDEO:
					lastAVType = META_PDL_ENC_TYPE_VIDEO_HEVC;				
					break;
			
				case STREAM_TYPE_ISO_IEC_11172_AUDIO:
				case STREAM_TYPE_ISO_IEC_13818_3_AUDIO:
				case STREAM_TYPE_ISO_IEC_13818_7_AUDIO_WITH_ADTS_TRANSPORT_SYNTAX:
					lastAVType = META_PDL_ENC_TYPE_AUDIO;
					break;

				default:
					META_PRINT_1(META_MESSAGE_FATAL,
								 "MetaPdlPmtGetEncodingType: Stream type %d not supported",
								 parsedPmt->components[i].streamType);
			}
			if (IS_VIDEO_STREAM_TYPE(parsedPmt->components[i].streamType))
			{
				foundVideoStream = XTRUE;
			}
		}
	}

	*encType = lastAVType;

	return status;
}

/*---------------------------------------------------------------------------*/
/**   @brief Converts the given encoding type value to a 
  *			 META_ENCODING_STREAM_TYPE value, and stores it
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] type encoding type
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS storeEncodingType(META_CONTEXT	      contextHandle,
									 META_PDL_ENC_TYPE    type)
{
	META_STATUS					  status;
	META_ENCODING_STREAM_TYPE	  eType;

	status 	= META_SUCCESS;
	eType	= META_ENCODING_STREAM_UNDEF;

	/* 
		convert the given encoding type value to a 
		META_ENCODING_STREAM_TYPE value
	 */
	switch(type)
	{
		case META_PDL_ENC_TYPE_VIDEO_MPEG2:
			eType = META_ENCODING_STREAM_MPEG2;
			break;
		case META_PDL_ENC_TYPE_VIDEO_AVC:
			eType = META_ENCODING_STREAM_AVC;
			break;
		case META_PDL_ENC_TYPE_VIDEO_HEVC:
			eType = META_ENCODING_STREAM_HEVC;
			break;
		case META_PDL_ENC_TYPE_AUDIO:
			eType = META_ENCODING_STREAM_AUDIO;
			break;
		default:
			status = META_FAILURE;
			META_PRINT_3 (META_MESSAGE_FATAL,
						  "storeEncodingType(con=%#x, "
						  "encoding type=%d<%s>): Invalid encoding type",
						  contextHandle,
						  type,
						  pdlEncTypeString[type]);
			break;
	}

	/* if the encoding type conversion succeeded, store it */
	if(status == META_SUCCESS)
	{
		status = MetaSrvStoreVideoEncodingType(contextHandle,
											   eType);
	}

	return (status);
}

/*===========================================================================*/
/**   @brief Informs Metadata Indexer with a new ECM stream for the content
  *			 being downloaded
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] ecmPid the identifier of an ECM stream of the post-processed
  *				 CA-related data
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
static META_STATUS addCaComp(META_CONTEXT    contextHandle,
							 XUSHORT  		 ecmPid)
{
	META_STATUS			     status;
	META_PDL_PROJ_DESC		*pContextDesc;
	int					     caMetaStatus;
	XBOOL			     	 bSemAcq;
	int				    	 pdlProjDescIndex;


	
	META_PRINT_2(moduleDebug,
				 "Calling addCaComp (con=%#x,ECM PID=%d)", 
				 contextHandle, 
				 ecmPid);

	bSemAcq = XFALSE;

	status = acquirePDLSem(contextHandle);

	if(status == META_SUCCESS)
	{
		bSemAcq = XTRUE;
		/* search the matching PDL descriptor for the given MDI context */
		status = getContextProjDescByHandle(contextHandle,
										    &pContextDesc,
											&pdlProjDescIndex);
	}

	if(status == META_SUCCESS)
	{
		caMetaStatus = CAMETA_AddCaComponent(
					pContextDesc->verConHandle,
					CAMETA_WRITE, /* same operation ID that we use for record */
					ecmPid);

		if(caMetaStatus == CAMETA_OK)
		{
			/* 
				lock on the semaphore until 
				verifierProcessingDoneNotify - the add CA component 
				notification function - will
				release it
			 */
			status = acquirePDLSem(contextHandle);

			/* 
				if we are here, the add CA component notification 
				returned, the PDL context semaphore was released,
				and now we must release the semaphore again to make it
				available for next time
			 */
			if (status == META_SUCCESS)
			{
				status = releasePDLSem(contextHandle);
			}
			
			/*
				Setting bSemAcq to XFALSE in order to prevent releasing the
				sem twice - if we are here than it is either releasePDLSem
				(for the 2nd call to acquire) was already called and no
				need to call again. Even if the call failed - there
				is no point in calling releasePDLSem again.
			*/
			bSemAcq = XFALSE;
		}
		else
		{
			status = META_FAILURE;
			META_PRINT_3 (META_MESSAGE_FATAL,
						  "addCaComp(con=%#x, ECM PID=%d): "
						  "CAMETA_AddCaComponent returned status=%d",
						  contextHandle,
						  ecmPid,
						  caMetaStatus);
		}
	}

	/* 
		return the status which was returned by the add CA
		component notification function
	 */
	if (status == META_SUCCESS)
	{
		status = pContextDesc->verOpEndStatus;

		META_PRINT_3 (moduleDebug, 
					  "addCaComp(con=%#x, ECM PID=%d, status=%d):"
					  " CA component was added successfully",
					  contextHandle,
					  ecmPid,
                      status);
	}

	/* if the semaphore is still acquired, this is an error condition */
	if (bSemAcq == XTRUE)
	{
		releasePDLSem(contextHandle);
	}

	return(status);
}

/*===========================================================================*/
/**   @brief Informs Metadata Indexer with a new scrambled elementary stream
  *			 of the content being downloaded and the specified ECM stream 
  *          that it is processed with
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] esPid the identifier of the elementary stream that is 
  *				 scrambled using the specified ecmPid
  *   @param[in] ecmPid The identifier of the ECM stream used for scrambling
  *				 the specified esPid
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
static META_STATUS addStreamComp(META_CONTEXT    contextHandle,
								 XUSHORT         esPid,
								 XUSHORT 	     ecmPid)
{

	META_STATUS		        status;
	META_PDL_PROJ_DESC	   *pContextDesc;
	int				   	    caMetaStatus;
	XBOOL			    	bSemAcq;
	int				    	pdlProjDescIndex;

 
	META_PRINT_3(
		moduleDebug, 
		"Calling addStreamComp(con=#x, ES PID=%d, ECM PID=%d)",
		contextHandle,
		esPid,
		ecmPid);

	bSemAcq = XFALSE;
	
	status = acquirePDLSem(contextHandle);

	if(status == META_SUCCESS)
	{
		bSemAcq = XTRUE;
		/* search the matching PDL descriptor for the given MDI context */
		status = getContextProjDescByHandle(contextHandle,
									    	&pContextDesc,
										    &pdlProjDescIndex);
	}

	/* if a matching PDL descriptor was found */
	if(status == META_SUCCESS)
	{
		/* 
			if no verifier context was allocated for this session yet -
			this is an error (because it was supposed to be allocated
			on the first call to MetaPdlAddCaComp that preceded this 
			addStreamComp call)
		 */
		if(pContextDesc->verConHandle == META_NULL_HANDLE)
		{
			status = META_FAIL_INTERNAL;
			META_PRINT_3 (META_MESSAGE_FATAL,
						  "addStreamComp(con=%#x, ES PID=%d, ECM PID=%d)"
						  ": No Verifier con was allocated for this session yet",
						  contextHandle,
						  esPid,
						  ecmPid);
		}
	}

	if(status == META_SUCCESS)
	{

		caMetaStatus = CAMETA_AddStreamComponent(
						   pContextDesc->verConHandle, 
						   esPid,
						   ecmPid);

		if(caMetaStatus == CAMETA_OK)
		{
			/* 
				lock on the semaphore until 
				verifierProcessingDoneNotify - the add stream 
				component notification function - will release it
			 */
			status = acquirePDLSem(contextHandle);
	
			/* 
				if we are here, the add stream component notification 
				returned, the PDL context semaphore was released,
				and now we must release the semaphore again to make it
				available for next time
			 */
			if (status == META_SUCCESS)
			{
				status = releasePDLSem(contextHandle);
			}
			
			/*
				Setting bSemAcq to XFALSE in order to prevent releasing the
				sem twice - if we are here than it is either releasePDLSem
				(for the 2nd call to acquire) was already called and no
				need to call again. Even if the call failed - there
				is no point in calling releasePDLSem again.
			*/
			bSemAcq = XFALSE;
		}
		else
		{
			status = META_FAILURE;
			META_PRINT_4 (META_MESSAGE_FATAL,
						  "addStreamComp(con=%#x, ES PID=%d, ECM PID=%d):"
						  " CAMETA_AddStreamComponent returned status=%d",
						  contextHandle,
						  esPid,
						  ecmPid,
						  caMetaStatus);
		}
	}

	/* 
		return the status which was returned by the add
		stream component notification function
	 */
	if (status == META_SUCCESS)
	{
		status = pContextDesc->verOpEndStatus;

		META_PRINT_4(
			moduleDebug, 
			"addStreamComp(con=%#x, ES PID=%d, ECM PID=%d, status=%d):",
			contextHandle,
			esPid,
			ecmPid,
            status);
	}

	/* if the semaphore is still acquired, this is an error condition */
	if (bSemAcq == XTRUE)
	{
		releasePDLSem(contextHandle);
	}

	return(status);
}



/*===========================================================================*/
/**   @brief Informs Metadata Indexer that the post-processing of CA 
  *			 packets for the given ECM stream has finished
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] ecmPid the identifier of an ECM stream of the post-processed
  *				 CA-related data
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
static META_STATUS removeCaComp(META_CONTEXT    contextHandle,
								XUSHORT  		ecmPid)
{
	META_STATUS            status;
	META_PDL_PROJ_DESC    *pContextDesc;
	int				       caMetaStatus;
	XBOOL			       bSemAcq;
	int				       pdlProjDescIndex;


	META_PRINT_2  (moduleDebug,
					"Calling removeCaComp (con=%#x,ECM PID=%d)", 
					contextHandle, 
					ecmPid);

	bSemAcq = XFALSE;

	status = acquirePDLSem(contextHandle);

	if(status == META_SUCCESS)
	{
		bSemAcq = XTRUE;
		/* search the matching PDL descriptor for the given MDI context */
		status = getContextProjDescByHandle(contextHandle,
											&pContextDesc,
											&pdlProjDescIndex);
	}

	/* if a matching PDL descriptor was found */
	if(status == META_SUCCESS)
	{
		/* 
			if no verifier context was allocated for this session yet -
			this is an error (because it was supposed to be allocated
			on the first call to addCaComp that preceded this 
			removeCaComp call)
		 */
		if(pContextDesc->verConHandle == META_NULL_HANDLE)
		{
			status = META_FAIL_INTERNAL;

			META_PRINT_2 (META_MESSAGE_FATAL,
						  "removeCaComp(con=%#x, ECM PID=%d): "
						  "No Verifier context was allocated "
						  "for this session yet",
						  contextHandle,
						  ecmPid);
		}
	}
	
	if(status == META_SUCCESS)
	{
		caMetaStatus = CAMETA_RemoveCaComponent(
						   pContextDesc->verConHandle,
						   ecmPid);
		
		if(caMetaStatus == CAMETA_OK)
		{
			/* 
				lock on the semaphore until 
				verifierProcessingDoneNotify - the remove CA 
				component notification function - will release it
			 */
			status = acquirePDLSem(contextHandle);

			/* 
				if we are here, the remove CA component notification 
				returned, the PDL context semaphore was released,
				and now we must release the semaphore again to make it
				available for next time
			 */
			if (status == META_SUCCESS)
			{
				status = releasePDLSem(contextHandle);	

				/*
					Setting bSemAcq to XFALSE in order to prevent releasing the
					sem twice - if we are here than it is either
					releasePDLSem (for the 2nd call to acquire) was 
					already called and no need to call again. Even if the call 
					failed - there is no point in calling releasePDLSem 
					again.
				*/
				bSemAcq = XFALSE;

				/* 
					return the status which was returned by the remove
					CA component notification function
				 */
				if (status == META_SUCCESS)
				{
					status = pContextDesc->verOpEndStatus;

					META_PRINT_2 (moduleDebug, 
								  "removeCaComp(con=%#x, ECM PID=%d): "
								  "CA component was removed successfully",
								  contextHandle,
								  ecmPid);
				}
			}
		}
		else
		{
			status = META_FAIL_INTERNAL;

			META_PRINT_3 (META_MESSAGE_FATAL,
						  "MetaPdlRemoveCaComp(con=%#x, ECM PID=%d): "
						  "removeCaComp returned status=%d",
						  contextHandle,
						  ecmPid,
						  caMetaStatus);		
		}
	}

	/* if the semaphore is still acquired, this is an error condition */
	if (bSemAcq == XTRUE)
	{
		releasePDLSem(contextHandle);
	}

	return(status);
}

/*===========================================================================*/
/**   @brief Informs Metadata Indexer that the given scrambled elementary 
  *          stream was removed from post-processing
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] esPid the identifier of the elementary stream that is 
  *				 scrambled using the specified ecmPid
  *   @param[in] ecmPid The identifier of the ECM stream used for scrambling
  *				 the specified esPid
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAILURE If this request failed due to general error
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to 
  *           invalid context parameter
  */
/*===========================================================================*/
static META_STATUS removeStreamComp(META_CONTEXT    contextHandle,
									XUSHORT         esPid,
									XUSHORT 	    ecmPid)

{

	META_STATUS		       status;
	META_PDL_PROJ_DESC    *pContextDesc;
	int	                   caMetaStatus;
	XBOOL 		           bSemAcq;
	int				       pdlProjDescIndex;



	META_PRINT_3(
		moduleDebug,
		"Calling removeStreamComp (con=%#x, ES PID=%d, ECM PID=%d)", 
		contextHandle,
		esPid,
		ecmPid);

	bSemAcq = XFALSE;

	status = acquirePDLSem(contextHandle);

	if(status == META_SUCCESS)
	{
		bSemAcq = XTRUE;
		/* search the matching PDL descriptor for the given MDI context */
		status = getContextProjDescByHandle(contextHandle,
											&pContextDesc,
											&pdlProjDescIndex);
	}

	/* if a matching PDL descriptor was found */
	if(status == META_SUCCESS)
	{
		/* 
			if no verifier context was allocated for this session yet -
			this is an error (because it was supposed to be allocated
			on the first call to addCaComp that preceded this 
			removeStreamComp call)
		 */
		if(pContextDesc->verConHandle == META_NULL_HANDLE)
		{
			status = META_FAIL_INTERNAL;

			META_PRINT_3(
				META_MESSAGE_FATAL,
				"removeStreamComp(con=%#x, ES PID=%d, ECM PID=%d): "
				"No Verifier context was allocated for this session yet",
				contextHandle,
				esPid,
				ecmPid);
		}
	}

	if(status == META_SUCCESS)
	{
		caMetaStatus = CAMETA_RemoveStreamComponent(
						   pContextDesc->verConHandle, 
						   esPid,
						   ecmPid);

		if(caMetaStatus == CAMETA_OK)
		{
			/* 
				lock on the semaphore until 
				verifierProcessingDoneNotify - the remove stream 
				component notification function - will release it
			 */
			status = acquirePDLSem(contextHandle);

			/* 
				if we are here, the remove stream component 
				notification returned, the PDL context semaphore was
				released, and now we must release the semaphore again
				to make it available for next time
			 */
			if (status == META_SUCCESS)
			{
				status = releasePDLSem(contextHandle);

				/*
					Setting bSemAcq to XFALSE in order to prevent releasing the
					sem twice - if we are here than it is either
					releasePDLSem (for the 2nd call to acquire) was
					already called and no need to call again. Even if the call 
					failed - there is no point in calling releasePDLSem 
					again.
				*/
				bSemAcq = XFALSE;
				
				/* 
					return the status which was returned by the remove
					stream component notification function
				 */
				if (status == META_SUCCESS)
				{
					status = pContextDesc->verOpEndStatus;

					META_PRINT_3(
						moduleDebug, 
						"removeStreamComp(con=%#x, ES PID=%d, ECM PID=%d):"
						" Stream component was removed successfully",
						contextHandle,
						esPid,
						ecmPid);
				}
			}
		}
		else /* CAMETA_RemoveStreamComponent failed */
		{
			status = META_FAIL_INTERNAL;

			META_PRINT_4(
				META_MESSAGE_FATAL,
				"removeStreamComp(con=%#x, ES PID=%d, ECM PID=%d):"
				"CAMETA_RemoveStreamComponent returned status=%d",
				contextHandle,
				esPid,
				ecmPid,
				caMetaStatus);
		}
	}

	/* if the semaphore is still acquired, this is an error condition */
	if (bSemAcq == XTRUE)
	{
		releasePDLSem(contextHandle);
	}

	return(status);
	
}


/*===========================================================================*/
/**   @brief Parses descriptor loop in PMT looking for CA descriptor/ECM pid 
  *
  *   In case for some reason CA descriptor is found but no valid ecm pid is 
  *   found, we return that we found a CA desriptor for purposes in indicating
  *   that content is scrambled   
  *
  *   @param[in] descriptorLoop Pointer to descriptor loop in the PMT
  *   @param[in] descriptorCount Number of descriptors in the loop
  *   @param[out] ecmPid Value of ecm pid if exists in descriptor loop
  *   @param[out] foundCADesc Value of ecm pid if exists in descriptor loop
  */
/*===========================================================================*/

static void getEcmPidFromDescriptorLoop(PMT_PARSER_DESCRIPTOR *descriptorLoop,
                                        int					  descriptorCount,
									    XUSHORT				  *ecmPid)
{
	int		i = 0;
	XBOOL   foundCADesc = XFALSE;

	*ecmPid = META_PDL_INVALID_PID;

	META_PRINT_1  (moduleDebug, 
				   "getEcmPidFromDescriptorLoop: descriptorCount %d",
				   descriptorCount);

	for (i=0; ((i < descriptorCount) && (foundCADesc == XFALSE)); i++)
	{
		if (descriptorLoop[i].descriptorTag == (XUCHAR)E_PMT_PARSER_DESCRIPTOR_TAGS_CA) 
		{
			*ecmPid = descriptorLoop[i].payload.ca.caPid;
			META_PRINT_1  (moduleDebug, 
						   "getEcmPidFromDescriptorLoop: found ECM pid %d",
						   *ecmPid);
			foundCADesc = XTRUE;
		}
	}
}


/*===========================================================================*/
/**   @brief Retrieve ecm and es pids from PMT information 
  *
  *   @param[in] parsedPmt Pointer to structure of PMT which has been parsed
  *   @param[out] pids Pointer to structure containing information about the
  *                    ecm and es pids in the PMT 
  */
/*===========================================================================*/
static void getStreamPids(PMT_PARSED_PMT				*parsedPmt, 
					      STREAM_PIDS			        *pids)
{

	XUSHORT defaultEcm = META_PDL_INVALID_PID;
	XUSHORT oneEcmPid = META_PDL_INVALID_PID;
	XBOOL ecmPidFound = XFALSE;
	int i = 0;
	int j = 0;

	/* init pids struct */
	pids->pidInfoArrSize = 0;
	pids->uniqueEcmPidsLength = 0;
	for (i = 0; i < MAX_ECMS; i++) {
		pids->pPidInfoArr[i].esPid = META_PDL_INVALID_PID;
		pids->pPidInfoArr[i].ecmPid = META_PDL_INVALID_PID;
	}
	
	/* look for an ecm pid (ca) descriptor is the outer Pmt loop */
	getEcmPidFromDescriptorLoop(parsedPmt->descriptors,
								parsedPmt->descriptorCount,
							    &defaultEcm);

	/* get pids for each elementry stream */
	pids->pidInfoArrSize = parsedPmt->ComponentCount;
	for (i = 0; i< parsedPmt->ComponentCount; i++)
	{
		pids->pPidInfoArr[i].esPid = parsedPmt->components[i].elementryPid;
		if (defaultEcm != META_PDL_INVALID_PID) 
		{
			pids->pPidInfoArr[i].ecmPid = defaultEcm;
		}
		else  /* get ecm pid from 'inner' desriptor loop */
		{
			getEcmPidFromDescriptorLoop(parsedPmt->components[i].descriptors,
										parsedPmt->components[i].descriptorCount,
									    &(pids->pPidInfoArr[i].ecmPid));
		}
	}
		
	/* go through the ecm pids array to create the unique ecm array */
	for (i = 0; (i < pids->pidInfoArrSize); i++) {
        oneEcmPid = pids->pPidInfoArr[i].ecmPid;
        if (oneEcmPid != META_PDL_INVALID_PID)
		{
			ecmPidFound = XFALSE;
			for (j = 0; (j < pids->uniqueEcmPidsLength) && (ecmPidFound == XFALSE); j++) 
			{
				if (pids->uniqueEcmPids[j] == oneEcmPid) 
				{
					ecmPidFound = XTRUE;
				}
			}
			if (ecmPidFound == XFALSE)  /* add ecm pid to unique ecm list */
			{
				pids->uniqueEcmPids[pids->uniqueEcmPidsLength] = oneEcmPid;
				(pids->uniqueEcmPidsLength)++;
			}
		}
	}
}	

/*---------------------------------------------------------------------------*/
/**   @brief Converts the given META_PDL_POL_VAL enum to a meta_ver's
  *			 SCRAMBLING_TYPE value (meta_ver's values are taken from RASP
  *			 common)
  *   @param[in] pdlPolVal a META_PDL_POL_VAL enum
  *   @param[out] pScramblingType a scrambling polarity type value
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS convertPdlPolValToScramblingType(
	META_PDL_POL_VAL    pdlPolVal,
	XUCHAR              *pScramblingType)
{
	META_STATUS      status;

	status = META_SUCCESS;	

	switch(pdlPolVal)
	{
		case META_PDL_POL_VAL_CLEAR:
			*pScramblingType = COMMON_CHANGES_ES_TO_NOT_SCRAMBLED;
			break;

		case META_PDL_POL_VAL_ODD:
			*pScramblingType = COMMON_CHANGES_ES_TO_ODD_SCRAMBLED;
			break;

		case META_PDL_POL_VAL_EVEN:
			*pScramblingType = COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED;
			break;

		default:
			status = META_FAILURE;

			META_PRINT_2 (META_MESSAGE_FATAL,
						  "Error in convertPdlPolValToScramblingType(polarity "
						  "type=%d<%s>): Invalid polarity type",
						  pdlPolVal,
						  pdlPolValString[pdlPolVal]);
			break;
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
/**   @brief Gets a pointer to the context project descriptor for the given context 
  *          handle
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[out] ppContextDesc a pointer to the pointer of the context 
  *				  descriptor for the given context handle
  *   @param[out] pPdlProjDescIndex index of the terminated PDL descriptor
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAIL_INVALID_CONTEXT If this request failed due to
  *           invalid context parameter
  */
/*---------------------------------------------------------------------------*/
static META_STATUS getContextProjDescByHandle(META_CONTEXT		  	 contextHandle,
										      META_PDL_PROJ_DESC   **ppContextDesc,
											  int				    *pPdlProjDescIndex)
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
		if(metaPdlProjDescs[i].contextHandle == contextHandle)
		{
			foundMatchingDesc = XTRUE;
			*ppContextDesc = &metaPdlProjDescs[i];
			*pPdlProjDescIndex = i;
		}
	}

	/* the given MDI context was not found */
	if(foundMatchingDesc == XFALSE)
	{
		status = META_FAIL_INVALID_CONTEXT;

		META_PRINT_1 (META_MESSAGE_FATAL,
					  "getContextProjDescByHandle(con=%#x): "
					  "can't locate PDL project descriptor for given MDI context",
					  contextHandle);
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Acquire the context semaphore
  *   @param[in] contextHandle a handle identifying the PDL context
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS acquirePDLSem(META_CONTEXT    contextHandle)
{
	META_STATUS          status;
	int					 osStatus;
	META_OS_SEMAPHORE    sem;
	META_PDL_PROJ_DESC  *pContextDesc;
	int				     pdlProjDescIndex;

	status = META_SUCCESS;

	/* search the matching PDL descriptor for the given MDI context */
	status = getContextProjDescByHandle(contextHandle,
									&pContextDesc,
									&pdlProjDescIndex);

	if(status == META_SUCCESS)
	{
		sem = pdlSemaphores[pdlProjDescIndex];

		osStatus = NDS_OS_RequestSemaphore(sem);

		if(osStatus == NDS_OS_STATUS_OK)
		{
			META_PRINT_2 (fullModuleDebug,
						  "acquirePDLSem(con=%#x):"
						  "semaphore %d acquired successfully",
						  contextHandle,
						  pdlProjDescIndex);
		}
		else /* NDS_OS_RequestSemaphore failed */
		{
			status = META_FAIL_RTOS;

			META_PRINT_2 (META_MESSAGE_FATAL,
						  "acquirePDLSem(con=%#x): "
						  "NDS_OS_RequestSemaphore returned OS status=%d",
						  contextHandle,
						  osStatus);
		}
	}

	return (status);
}

/*---------------------------------------------------------------------------*/
/**   @brief Release the context semaphore
  *   @param[in] contextHandle a handle identifying the PDL context
  *	  @return META_SUCCESS If this request was successfully processed
  */
/*---------------------------------------------------------------------------*/
static META_STATUS releasePDLSem(META_CONTEXT    contextHandle)
{
	META_STATUS		         status;
	int						 osStatus;
	META_OS_SEMAPHORE		 sem;
	META_PDL_PROJ_DESC       *pContextDesc;
	int						 pdlProjDescIndex;

	status = META_SUCCESS;

	/* search the matching PDL descriptor for the given MDI context */
	status = getContextProjDescByHandle(contextHandle,
									&pContextDesc,
									&pdlProjDescIndex);

	if(status == META_SUCCESS)
	{
		sem = pdlSemaphores[pdlProjDescIndex];

		osStatus = NDS_OS_ReleaseSemaphore(sem);

		if(osStatus == NDS_OS_STATUS_OK)
		{
			META_PRINT_2 (fullModuleDebug,
						  "releasePDLSem(con=%#x): "
						  "semaphore %d released successfully",
						  contextHandle,
						  pdlProjDescIndex);
		}
		else /* NDS_OS_RequestSemaphore failed */
		{
			status = META_FAIL_RTOS;

			META_PRINT_2 (META_MESSAGE_FATAL,
						  "releasePDLSem(con=%#x):"
						  "NDS_OS_ReleaseSemaphore returned OS status=%d",
						  contextHandle,
						  osStatus);
		}
	}

	return (status);
}
