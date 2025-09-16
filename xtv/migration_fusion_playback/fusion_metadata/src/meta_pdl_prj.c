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

#include <string.h>

#include "msm_common.h"
#include "msm_rec_ca_offline.h"
#include "xi64_conversion.h"

#include "meta_stb.h"
#include "meta_pdl_prj.h" /* must be included before meta_pdl.h*/
#include "meta_pdl.h"
#include "meta_pdi.h"
#include "meta_pmt.h"
#include "meta_utl.h"
#include "meta_var.h"
#include "meta_mw.h"
#include "meta_sri.h"
#include "meta_mem.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_PDL_PRJ_FILE_ID, "META_PDL_PRJ");

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct META_PDL_PROJ_DESC_
{
	META_CONTEXT							contextHandle;
	MCM_MEDIACONN_HANDLE					MCMHandle;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE		offlineHandle;
	uint32_t						        maxDataLength;
	uint32_t						        maxRecordInfoArrayLen;
}META_PDL_PROJ_DESC;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static META_PDL_PROJ_DESC		*metaPdlProjDescs;
static XULONG					*PMaxContexts;

static uint32_t		AllocationSize; /* in order to avoid fragmentation all the memory
									allocation (in this module) are in the same size */
static uint32_t		NumOfAllocations;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< local (static) functions prototypes >>>>>>>>>>>>>>>>>>*/



static META_STATUS initPdlProjDesc(META_CONTEXT				contextHandle,
								   MCM_MEDIACONN_HANDLE		MCMHandle,
								   META_PDL_PROJ_DESC		**ppContextDesc);

static META_STATUS getEncodingType (const PMT_PARSED_PMT *parsedPmt,
									META_PDL_ENC_TYPE *encType);

static META_STATUS storeEncodingType(META_CONTEXT	      contextHandle,
									 META_PDL_ENC_TYPE    type);

static META_STATUS convertPdlPolValToScramblingType(
	META_PDL_POL_VAL    pdlPolVal,
	XUCHAR              *pScramblingType);

static META_STATUS getContextDescByHandle(META_CONTEXT		   contextHandle,
										  META_PDL_PROJ_DESC  **ppContextDesc);

static XI64 returnPktZeroIfFirstEvent(XBOOL			     isFirstEventOfItsType,
								      META_PACKET_NUM    packet);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< MDI Logic interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/

META_STATUS MetaPdlProjInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjInit");

	META_STATUS		status;
	int				i;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(META_PDL_PROJ_DESC)));
	META_PRINT_DEBUG_2(	"sizeof(META_PDL_PROJ_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(META_PDL_PROJ_DESC), (*PMaxContexts * sizeof(META_PDL_PROJ_DESC)));
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	/* the allocation size (and num of allocations ) is determined according to the data that
		will be received from carng during the prepare (MSM_REC_CA_Offline_Prepare).
		at MetaPdlProjPrepare we'll verify the assumption below.
		The allocation is done in few functions, but the memory is released between the functions,
		so two functions won't use the memory in parallel. */
	AllocationSize		= 1024U;
	NumOfAllocations	= 4U;
	for (i=0; (i<(int)NumOfAllocations) && (status==META_SUCCESS); i++)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT, AllocationSize);
	}

	MetaPmtInit();

META_EXIT_POINT:
	return(status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjSecondInit");

	META_STATUS 				metaStatus;
	int							i;

	/*	  Allocate and initialize the metaPdlProjDescs.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(META_PDL_PROJ_DESC)), META_NULL_HANDLE, (void **) &metaPdlProjDescs);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for(i = 0; i < (*PMaxContexts); i++)
	{
		metaPdlProjDescs[i].contextHandle	= META_NULL_HANDLE;
		metaPdlProjDescs[i].MCMHandle		= MCM_MEDIACONN_HANDLE_INVALID;
		metaPdlProjDescs[i].offlineHandle	= MSM_REC_CA_OFFLINE_ILLEGAL_SESSION_HANDLE;
	}

META_EXIT_POINT:
	return (metaStatus);
}



/*===========================================================================*/
META_STATUS MetaPdlProjOpenSession(META_CONTEXT	     contextHandle,
					     	       META_PDL_CON_ID   conId)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjOpenSession");

	META_STATUS				status;
	SYSTEM_STATUS			sysStatus;
	META_PDL_PROJ_DESC	   *pContextDesc;

	pContextDesc=NULL;
	status = initPdlProjDesc(contextHandle,
		                    (MCM_MEDIACONN_HANDLE) conId,
							&pContextDesc);

	if (status == META_SUCCESS)
	{
		sysStatus = MSM_REC_CA_OFFLINE_OpenSession(
								   (MCM_MEDIACONN_HANDLE)conId,
								   MSM_REC_CA_OFFLINE_ACTIVITY_PDL,
								   &(pContextDesc->offlineHandle));

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			status = META_FAILURE;
			META_PRINT_ERROR_1(
				"MSM_REC_CA_OFFLINE_OpenSession has failed for con=0x%lx",
				contextHandle);
		}
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjCloseSession(META_CONTEXT	     contextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjCloseSession");

	META_STATUS				status;
	SYSTEM_STATUS			sysStatus;
	META_PDL_PROJ_DESC	   *pContextDesc;

	status = getContextDescByHandle(contextHandle,
									&pContextDesc);

	if(status == META_SUCCESS)
	{
		sysStatus = MSM_REC_CA_OFFLINE_CloseSession(pContextDesc->offlineHandle);

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			status = META_FAILURE;
			META_PRINT_ERROR_2(
				"MSM_REC_CA_OFFLINE_CloseSession has failed for con=0x%lx and session %d",
				contextHandle,
				pContextDesc->offlineHandle);
		}

		/* still release the descriptor even if failed to close session */
		pContextDesc->contextHandle	= META_NULL_HANDLE;
		pContextDesc->MCMHandle		= MCM_MEDIACONN_HANDLE_INVALID;
		pContextDesc->offlineHandle	= MSM_REC_CA_OFFLINE_ILLEGAL_SESSION_HANDLE;
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjStorePecm(META_CONTEXT      contextHandle,
								 XBOOL			   isFirst,
								 const META_PDL_EVENT    *pPdlEvent)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjStorePecm");

	META_STATUS								status;
	META_STATUS								tmpStatus;
	SYSTEM_STATUS							sysStatus;
	META_PDL_PROJ_DESC					   *pContextDesc;
	xint64_t								xint64Packet;
	META_PACKET_NUM							pecmPacket;
	META_TIME								pecmTime;
	XUCHAR									polarity;
	META_PACKET_NUM							packetNumber;
	xint64_t								xint64Time;
	MSM_REC_CA_OFFLINE_PID					pid;
	uint8_t									recordInfoArrayLength;
	MSM_REC_CA_OFFLINE_RECORD_INFO		    recordInfoArray[4]; /* assuming pContextDesc->maxRecordInfoArrayLen < 4 */
	uint8_t									indexNameArr[4][MSM_INDEXER_MAX_NAME_SIZE+1];
	META_VARIABLE							varHandle;
	META_STORE_POLICY						storePolicy;
	unsigned int							i;
	unsigned int							j;
	XBOOL									bIsMemoryAllocated;
	uint32_t								caDataLength;
	uint8_t								   *pCaData;
	XBOOL									bIsCaDataAllocated;
	uint8_t									tmp;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	bIsMemoryAllocated	= XFALSE;
	bIsCaDataAllocated	= XFALSE;
	polarity			= (XUCHAR)SCRAMBLING_UNDEFINED;
	pid					= (MSM_REC_CA_OFFLINE_PID)META_PDL_INVALID_PID;

	status = getContextDescByHandle(contextHandle,
									&pContextDesc);

	if(status == META_SUCCESS)
	{
		pecmPacket = returnPktZeroIfFirstEvent(isFirst,
											   pPdlEvent->packet);

		pecmTime = returnPktZeroIfFirstEvent(isFirst,
											 pPdlEvent->timeOffset);

		/* We don't need the functions' return value, so we ignore it */
		/*lint -save -e534 */
		XI64_to_xint64_t(&pecmPacket, &xint64Packet);
		XI64_to_xint64_t(&pecmTime, &xint64Time);
		/*lint +e534 */
		pid = pPdlEvent->pid;

		if (pContextDesc->maxRecordInfoArrayLen > 4U)
		{
			META_PRINT_ERROR_1(
					"MetaPdlProjStoreInitialData: arrayLen %d > 4",
					pContextDesc->maxRecordInfoArrayLen);
			status = META_FAILURE;
		}
	}

	if(status == META_SUCCESS)
	{
	    /* convert the PDL event polarity to scrambling polarity values */
		status = convertPdlPolValToScramblingType(
								pPdlEvent->data.pecmData.polarity,
								&polarity);
	}

	if(status == META_SUCCESS)
	{
		recordInfoArrayLength = (uint8_t)(pContextDesc->maxRecordInfoArrayLen);

		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
		{
			recordInfoArray[i].data_length	= AllocationSize;
			memset(indexNameArr[i],
					'\0',
					(size_t)MSM_INDEXER_MAX_NAME_SIZE+1U);
			recordInfoArray[i].index_name	= indexNameArr[i];

			/*AllocationSize is bigger (or equal) to maxDataLength, using AllocationSize to avoid fragmentation */
			status = META_MEM_ALLOC(
						AllocationSize,
						contextHandle,
						(void**)&(recordInfoArray[i].pData));

			if(status != META_SUCCESS)
			{
				META_PRINT_ERROR_0(
					"MetaPdlProjStoreInitialData: failed to allocate memory");

				for (j=0U; j<i; ++j)
				{
					META_MEM_FREE(contextHandle, (void**)&(recordInfoArray[j].pData)); /*lint !e534 We ignore of the value of META_MEM_FREE because the status already indicated that we failed */
				}
			}
		}
	}

	if(status == META_SUCCESS)
	{
		bIsMemoryAllocated = XTRUE;
		/*
		  The CA data is:
		  1 - for polarity
		  1 - index info length
		  index info (size of indexInfoLength)
		  control packet (size of payloadLength)
		 */
		caDataLength =	(uint32_t)1 +
						(uint32_t)1 +
						pPdlEvent->data.pecmData.indexInfoLength +
						pPdlEvent->data.pecmData.payloadLength;

		/* In order to avoid fragmantation we allocate AllocationSize */
		if (caDataLength <= AllocationSize)
		{
			status = META_MEM_ALLOC(
							AllocationSize,
							contextHandle,
							(void**)&pCaData);
		}
		else
		{
			META_PRINT_ERROR_2(
					"MetaPdlProjStoreInitialData: caDataLength %d >"
					" pContextDesc->maxDataLength %d",
					caDataLength,
					pContextDesc->maxDataLength);

			status = META_FAILURE;
		}

	}

	/* Call to get data from CA kernel */
	if(status == META_SUCCESS)
	{
		bIsCaDataAllocated = XTRUE;

		i = 0U;
		/* the variable polarity was initialized */
		/*lint -save -e645 -e644*/
		tmp=(uint8_t)(polarity);
		/*lint +e645 +e644 */

		/* the variables pCaData was initialized */
		/*lint -save -e645 -e644 */
		memcpy(&(pCaData[i]), &(tmp), sizeof(uint8_t));
		/*lint +e645 +e644 */
		i += sizeof(uint8_t);

		tmp=(uint8_t)(pPdlEvent->data.pecmData.indexInfoLength);
		memcpy(&(pCaData[i]), &tmp, sizeof(uint8_t));
		i += sizeof(uint8_t);

		memcpy(&(pCaData[i]),
			   (uint8_t*)pPdlEvent->data.pecmData.indexInfo,
				(size_t)pPdlEvent->data.pecmData.indexInfoLength);
		i += (unsigned int)pPdlEvent->data.pecmData.indexInfoLength;
		memcpy(&(pCaData[i]),
			   (uint8_t*)pPdlEvent->data.pecmData.payload,
				(size_t)pPdlEvent->data.pecmData.payloadLength);

		/* the variables xint64Packet, xint64Time, pid and caDataLength have been initialized */
		/*lint -save -e644 */
		sysStatus = MSM_REC_CA_OFFLINE_GetStoreData(
				pContextDesc->offlineHandle,
				MSM_REC_CA_OFFLINE_CA_DATA_TYPE_CA_PACKET,
				xint64Packet,
				xint64Time,
				pid,
				caDataLength,
				(void *)pCaData,
				&recordInfoArrayLength,
				(MSM_REC_CA_OFFLINE_RECORD_INFO*)recordInfoArray);
		/*lint +e644 */
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			status = META_FAILURE;
			META_PRINT_ERROR_2(
					"MSM_REC_CA_OFFLINE_GetInitialIndexingData has failed for"
					" con=0x%lx and session %d",
					contextHandle,
					pContextDesc->offlineHandle);
		}
	}

	if(status == META_SUCCESS)
	{
		/* the variable recordInfoArrayLength and recordInfoArray have been initialized */
		/*lint -save -e644 */
		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
		{
			status = MetaDefineVariable(
						pContextDesc->contextHandle,
				(META_NAME_LENGTH)strlen((const char *)(recordInfoArray[i].index_name)),
						(const char *)(recordInfoArray[i].index_name),
						META_NULL_HANDLE,
						&varHandle);
			/*lint +e644 */

			if(status == META_SUCCESS)
			{
				storePolicy = META_STORE_POLICY_DEFAULT;
				/* We don't need the function's return value, so we ignore it */
				/*lint -save -e534 */
				xint64_t_to_XI64(&(recordInfoArray[i].position_by_packet), &packetNumber);
				/*lint +e534 */
				status = MetaAssignValueByPacket(
										pContextDesc->contextHandle,
										varHandle,
										recordInfoArray[i].data_length,
										recordInfoArray[i].pData,
										packetNumber,
										storePolicy);

				if (status == META_SUCCESS)
				{
					META_PRINT_DEBUG_4(
						"Store value for con=0x%lx offline session %u var %s and pkt %s",
						contextHandle,
						pContextDesc->offlineHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
				else
				{
					META_PRINT_ERROR_3(
						"MetaAssignValueByPacket has failed for con=0x%lx var %s pkt %s",
						contextHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
			}
			else
			{
				META_PRINT_ERROR_2(
					"MetaDefineVariable has failed for con=0x%lx var %s",
					contextHandle,
					recordInfoArray[i].index_name);
			}
		}
	}

	if (bIsMemoryAllocated == XTRUE)
	{
		for (i=0U; i<pContextDesc->maxRecordInfoArrayLen; ++i)
		{
			tmpStatus = META_MEM_FREE(contextHandle, (void**)&(recordInfoArray[i].pData));

			if ( (tmpStatus != META_SUCCESS) && (status == META_SUCCESS) )
			{
				status = tmpStatus;
				META_PRINT_ERROR_1(
					"META_MEM_FREE Failed, returned value was: %d",
					tmpStatus);
			}
		}
	}

	if (bIsCaDataAllocated == XTRUE)
	{
		tmpStatus = META_MEM_FREE(contextHandle, (void**)&pCaData);

		if ( (tmpStatus != META_SUCCESS) && (status == META_SUCCESS) )
		{
			status = tmpStatus;
			META_PRINT_ERROR_1(
				"META_MEM_FREE Failed, returned value was: %d",
				tmpStatus);
		}
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjStoreScramblingPolarity(META_CONTEXT      contextHandle,
											   const META_PDL_EVENT    *pPdlEvent)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjStoreScramblingPolarity");

	META_STATUS								status;
	META_STATUS								tmpStatus;
	SYSTEM_STATUS							sysStatus;
	META_PDL_PROJ_DESC					   *pContextDesc;
	xint64_t								xint64Packet;
	META_PACKET_NUM							packetNumber;
	xint64_t								xint64Time;
	MSM_REC_CA_OFFLINE_PID					pid;
	uint8_t									recordInfoArrayLength;
	MSM_REC_CA_OFFLINE_RECORD_INFO		    recordInfoArray[4];  /* assuming pContextDesc->maxRecordInfoArrayLen < 4 */
	uint8_t									indexNameArr[4][MSM_INDEXER_MAX_NAME_SIZE+1];
	META_VARIABLE							varHandle;
	META_STORE_POLICY						storePolicy;
	unsigned int							i;
	unsigned int							j;
	XBOOL									bIsMemoryAllocated;
	XUCHAR									pidScrambling;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	bIsMemoryAllocated = XFALSE;
	pidScrambling = (XUCHAR)SCRAMBLING_NONE;

	status = getContextDescByHandle(contextHandle,
									&pContextDesc);

	if(status == META_SUCCESS)
	{
		/* We don't need the functions' return value, so we ignore it */
		/*lint -save -e534 */
		XI64_to_xint64_t(&(pPdlEvent->packet), &xint64Packet);
		XI64_to_xint64_t(&(pPdlEvent->timeOffset), &xint64Time);
		/*lint +e534 */

		pid = pPdlEvent->pid;

		if (pContextDesc->maxRecordInfoArrayLen > 4U)
		{
			META_PRINT_ERROR_1(
					"MetaPdlProjStoreInitialData: arrayLen %d > 4",
					pContextDesc->maxRecordInfoArrayLen);
			status = META_FAILURE;
		}
	}

	if(status == META_SUCCESS)
	{
		recordInfoArrayLength = (uint8_t)(pContextDesc->maxRecordInfoArrayLen);
		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
		{
			recordInfoArray[i].data_length	= AllocationSize;
			memset(indexNameArr[i],
					'\0',
					(size_t)MSM_INDEXER_MAX_NAME_SIZE+1U);
			recordInfoArray[i].index_name	= indexNameArr[i];

			/*AllocationSize is bigger (or equal) to maxDataLength, using AllocationSize to avoid fragmentation */
			status = META_MEM_ALLOC(
						AllocationSize,
						contextHandle,
						(void**)&(recordInfoArray[i].pData));

			if(status != META_SUCCESS)
			{
				META_PRINT_ERROR_0(
					"MetaPdlProjStoreInitialData: failed to allocate memory");

				for (j=0U; j<i; ++j)
				{
					META_MEM_FREE(contextHandle, (void**)(&(recordInfoArray[j].pData))); /*lint !e534 We ignore the value of META_MEM_FREE because the status already indicated that we failed */
				}
			}
		}
	}

	if(status == META_SUCCESS)
	{
		bIsMemoryAllocated = XTRUE;

		/* convert the PDL event polarity to scrambling polarity values */
		status = convertPdlPolValToScramblingType(
					pPdlEvent->data.scramble_polarity_data.polarity,
					&pidScrambling);
	}

	/* Call to get data from CA kernel */
	if(status == META_SUCCESS)
	{
		/* the variables xint64Packet, xint64Time and pid have been initialized */
		/*lint -save -e644 */
		sysStatus = MSM_REC_CA_OFFLINE_GetStoreData(
				pContextDesc->offlineHandle,
				MSM_REC_CA_OFFLINE_CA_DATA_TYPE_POLARITY,
				xint64Packet,
				xint64Time,
				pid,
				sizeof(XUCHAR),
				&pidScrambling,
				&recordInfoArrayLength,
				(MSM_REC_CA_OFFLINE_RECORD_INFO*)recordInfoArray);
		/*lint +e644 */

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			status = META_FAILURE;
			META_PRINT_ERROR_2(
					"MSM_REC_CA_OFFLINE_GetInitialIndexingData has failed for"
					" con=0x%lx and session %d",
					contextHandle,
					pContextDesc->offlineHandle);
		}
	}

	if(status == META_SUCCESS)
	{

		/* the variables recordInfoArray and recordInfoArrayLength have been initialized */
		/*lint -save -e644 */
		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
		{
			status = MetaDefineVariable(
						pContextDesc->contextHandle,
				(META_NAME_LENGTH)strlen((const char *)(recordInfoArray[i].index_name)),
						(const char *)(recordInfoArray[i].index_name),
						META_NULL_HANDLE,
						&varHandle);
			/*lint +e644 */

			if(status == META_SUCCESS)
			{
				storePolicy = META_STORE_POLICY_DEFAULT;

				/* We don't need the function's return value, so we ignore it */
				/*lint -save -e534 */
				xint64_t_to_XI64(&(recordInfoArray[i].position_by_packet), &packetNumber);
				/*lint +e534 */
				status = MetaAssignValueByPacket(
										pContextDesc->contextHandle,
										varHandle,
										recordInfoArray[i].data_length,
										recordInfoArray[i].pData,
										packetNumber,
										storePolicy);

				if (status == META_SUCCESS)
				{
					META_PRINT_DEBUG_4(
						"Store value for con=0x%lx offline session %u var %s and pkt %s",
						contextHandle,
						pContextDesc->offlineHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
				else
				{
					META_PRINT_ERROR_3(
						"MetaAssignValueByPacket has failed for con=0x%lx var %s pkt %s",
						contextHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
			}
			else
			{
				META_PRINT_ERROR_2(
					"MetaDefineVariable has failed for con=0x%lx var %s",
					contextHandle,
					recordInfoArray[i].index_name);
			}
		}
	}

	if (bIsMemoryAllocated == XTRUE)
	{
		for (i=0U; i<pContextDesc->maxRecordInfoArrayLen; ++i)
		{
			tmpStatus = META_MEM_FREE(contextHandle, (void**)&(recordInfoArray[i].pData));

			if ( (tmpStatus != META_SUCCESS) && (status == META_SUCCESS) )
			{
				status = tmpStatus;
				META_PRINT_ERROR_1(
					"META_MEM_FREE Failed, returned value was: %d",
					tmpStatus);
			}
		}
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjPrepare (META_CONTEXT				contextHandle,
								META_PDL_PMT_FORMAT			pmtFormat,
								unsigned int				PMTDataLength,
								const void				   *pPmtData,
								META_PDL_PREPARE_INFO	   *pPrepareInfo)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjPrepare");

    META_STATUS							status;
	SYSTEM_STATUS						sysStatus;
	META_PDL_PROJ_DESC				   *pContextDesc;
	MSM_REC_CA_OFFLINE_PMT_FORMAT		offlinePMTFormat;
	MSM_REC_CA_OFFLINE_PREPARE_INFO		offlinePrepareInfo;
	MSM_REC_CA_OFFLINE_PID_INFO		    pidInfoArr[MSM_REC_CA_OFFLINE_MAX_PID_NUM_PER_SESSION];
	unsigned int									i;

	status = getContextDescByHandle(contextHandle,
									&pContextDesc);

	/* Call CA kernel to get the fixed data */
	if(status == META_SUCCESS)
	{
		switch (pmtFormat)
		{
		case META_PDL_PMT_FORMAT_DVB:
			offlinePMTFormat = MSM_REC_CA_OFFLINE_PMT_FORMAT_DVB;
			break;
		default:
			META_PRINT_ERROR_2(
				"MetaPdlProjPrepare invalid PMT format %d for con=0x%lx",
				pmtFormat,
				contextHandle);

			status = META_FAILURE;
			break;
		}
	}

	if(status == META_SUCCESS)
	{
		if (pPrepareInfo->pidInfoArrSize != META_PDL_MAX_PID_NUM_PER_SESSION)
		{
			META_PRINT_ERROR_2(
				"MetaPdlProjPrepare invalid pPrepareInfo.pidInfoArrSize %d"
				" for con=0x%lx",
				pPrepareInfo->pidInfoArrSize,
				contextHandle);

			status = META_FAILURE;
		}
	}

	if(status == META_SUCCESS)
	{
		offlinePrepareInfo.pid_info_arr_len = (uint8_t)MSM_REC_CA_OFFLINE_MAX_PID_NUM_PER_SESSION;
		offlinePrepareInfo.pPid_info_arr	= (MSM_REC_CA_OFFLINE_PID_INFO*)pidInfoArr;

		/* the variable offlinePMTFormat was initialized */
		/*lint -save -e644 */
		sysStatus = MSM_REC_CA_Offline_Prepare(
				pContextDesc->offlineHandle,
				offlinePMTFormat,
				(uint32_t)PMTDataLength,
				(void *)pPmtData,
				&offlinePrepareInfo,
				&(pContextDesc->maxDataLength),
				&(pContextDesc->maxRecordInfoArrayLen));
		/*lint +e644 */

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			META_PRINT_ERROR_2(
					"MSM_REC_CA_Offline_Prepare has failed for con=0x%lx and session %d",
					contextHandle,
					pContextDesc->offlineHandle);
			status = META_FAILURE;
		}
		else
		{
			if (pContextDesc->maxDataLength > AllocationSize)
			{
				/* the assumption of the allocation size was too small, so the allocation won't be enough */
				META_PRINT_FATAL_3 ("maxDataLength > AllocationSize [%d>%d], need to increase "
					"AllocationSize contextHandle=0x%lx",
					pContextDesc->maxDataLength,
					AllocationSize,
					contextHandle);

				status = META_FAILURE;
			}
			if ((pContextDesc->maxRecordInfoArrayLen+1U) > NumOfAllocations)
			{
				/* the assumption of NumOfAllocations was to small, so the allocation won't be enough.
					NumOfAllocations needs to be bigger by one (at least) than maxRecordInfoArrayLen,
					since at MetaPdlProjStorePecm the num of allocations is (maxRecordInfoArrayLen+1) */
				META_PRINT_FATAL_3 ("(pContextDesc->maxRecordInfoArrayLen+1U) > NumOfAllocations [(%d+1)>%d], "
					"need to increase NumOfAllocations contextHandle=0x%lx",
					pContextDesc->maxRecordInfoArrayLen,
					NumOfAllocations,
					contextHandle);

				status = META_FAILURE;
			}
		}
	}

	if(status == META_SUCCESS)
	{
		/* the variable offlinePrepareInfo was initialized */
		/*lint -save -e644 */
		pPrepareInfo->pidInfoArrSize = (int)offlinePrepareInfo.pid_info_arr_len;
		/*lint +e644 */

		for (i = 0U; i < offlinePrepareInfo.pid_info_arr_len; ++i)
		{
			(pPrepareInfo->pPidInfoArr)[i].esPid =
									(offlinePrepareInfo.pPid_info_arr)[i].es_pid;
			if (MSM_REC_CA_OFFLINE_INVALID_PID == (offlinePrepareInfo.pPid_info_arr)[i].ecm_pid)
			{
				(pPrepareInfo->pPidInfoArr)[i].ecmPid = META_PDL_INVALID_PID;
			}
			else
			{
				(pPrepareInfo->pPidInfoArr)[i].ecmPid =
									(offlinePrepareInfo.pPid_info_arr)[i].ecm_pid;

			}
		}
	}

	if(status == META_SUCCESS)
	{
		META_PRINT_DEBUG_5(
				"MSM_REC_CA_Offline_Prepare for con=0x%lx session=%d returned"
				" with pidArrSize=%u, data len=%u array len=%u",
				contextHandle,
				pContextDesc->offlineHandle,
				offlinePrepareInfo.pid_info_arr_len,
				pContextDesc->maxDataLength,
				pContextDesc->maxRecordInfoArrayLen);
	}
	return(status);
}

/*===========================================================================*/
META_STATUS MetaPdlProjStoreInitialData(
								  META_CONTEXT				contextHandle,
								  META_PACKET_NUM			packet,
										META_TIME				timeMilli,
								  META_PDL_PMT_FORMAT		pmtFormat,
										XULONG					PMTDataLength,
								  const void			   *pPmtData)

{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjStoreInitialData");

    META_STATUS								status;
	META_STATUS								tmpStatus;
	SYSTEM_STATUS							sysStatus;
	META_PDL_PROJ_DESC					   *pContextDesc;
	xint64_t								xint64Packet;
	META_PACKET_NUM							packetNumber;
	xint64_t								xint64Time;
	MSM_REC_CA_OFFLINE_PMT_FORMAT			offlinePMTFormat;
	PMT_PARSED_PMT							parsedPmt;
	META_PDL_ENC_TYPE						encType;
	uint8_t									recordInfoArrayLength;
	MSM_REC_CA_OFFLINE_RECORD_INFO		    recordInfoArray[4];
	uint8_t									indexNameArr[4][MSM_INDEXER_MAX_NAME_SIZE+1];
	META_VARIABLE							varHandle;
	META_STORE_POLICY						storePolicy;
	unsigned int							i;
	unsigned int							j;
	XBOOL									bIsMemoryAllocated;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	bIsMemoryAllocated = XFALSE;

	status = getContextDescByHandle(contextHandle,
									&pContextDesc);

	/* We don't need the functions' return value, so we ignore it */
	/*lint -save -e534 */
		XI64_to_xint64_t(&packet, &xint64Packet);
	XI64_to_xint64_t(&timeMilli, &xint64Time);
	/*lint +e534 */

	if (status == META_SUCCESS)
	{
		switch (pmtFormat)
		{
		case META_PDL_PMT_FORMAT_DVB:
			offlinePMTFormat = MSM_REC_CA_OFFLINE_PMT_FORMAT_DVB;
			break;
		default:
			status = META_FAILURE;
			break;
		}
	}

	/* Call to get encoding type and then call meta_srv to store */
	if(status == META_SUCCESS)
	{
		status = MetaPdlPmtParsePmt (	(char *)pPmtData,
			PMTDataLength,
			&parsedPmt);
	}
	if (status == META_SUCCESS)
	{
		/* the variable parsedPmt was initialized */
		/*lint -save -e645 */
		status = getEncodingType (&parsedPmt, &encType);
		/*lint +e645 */
	}
	if (status == META_SUCCESS)
	{
		/* the variable encType was initialized */
		/*lint -save -e644 */
		status = storeEncodingType(contextHandle, encType);
		/*lint +e644 */
	}

	if(status == META_SUCCESS)
	{
		recordInfoArrayLength = (uint8_t)pContextDesc->maxRecordInfoArrayLen;
		if (recordInfoArrayLength > 4U)
		{
			META_PRINT_ERROR_1(
				"MetaPdlProjStoreInitialData: arrayLen %d > 4",
				recordInfoArrayLength);
				status = META_FAILURE;
		}
	}

	if(status == META_SUCCESS)
	{
		/* the variable recordInfoArrayLength was initialized */
		/*lint -save -e644 */
		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
			/*lint +e644 */
		{
			recordInfoArray[i].data_length	= AllocationSize;
			memset(indexNameArr[i],
					'\0',
					(size_t)MSM_INDEXER_MAX_NAME_SIZE+1U);
			recordInfoArray[i].index_name	= indexNameArr[i];

			/*AllocationSize is bigger (or equal) to maxDataLength, using AllocationSize to avoid fragmentation */
			status = META_MEM_ALLOC(
						AllocationSize,
						contextHandle,
						(void**)&(recordInfoArray[i].pData));

			if(status != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
				"MetaPdlProjStoreInitialData: arrayLen %d > 4",
				recordInfoArrayLength);
				for (j=0U; j<i; ++j)
				{
					META_MEM_FREE(contextHandle, (void**)(&(recordInfoArray[j].pData))); /*lint !e534 We ignore of the value of META_MEM_FREE because the status already indicated that we failed */
				}
			}
		}
	}

	/* Call to get data from CA kernel */
	if(status == META_SUCCESS)
	{
		bIsMemoryAllocated = XTRUE;
		/* the variables offlinePMTFormat, xint64Time and xint64Packet have been initialized */
		/*lint -save -e644 */
		sysStatus = MSM_REC_CA_OFFLINE_GetInitialIndexingData(
				pContextDesc->offlineHandle,
				xint64Packet,
				xint64Time,
				offlinePMTFormat,
			(uint32_t)PMTDataLength,
				(void *)pPmtData,
				&recordInfoArrayLength,
				(MSM_REC_CA_OFFLINE_RECORD_INFO*)recordInfoArray);
		/*lint +e644 */

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			status = META_FAILURE;
			META_PRINT_ERROR_2(
					"MSM_REC_CA_OFFLINE_GetInitialIndexingData has failed for"
					" con=0x%lx and session %d",
					contextHandle,
					pContextDesc->offlineHandle);
		}
	}

	if(status == META_SUCCESS)
	{
		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
		{
			/* the variable recordInfoArray was initialized */
			/*lint -save -e644 */
			status = MetaDefineVariable(
						pContextDesc->contextHandle,
				(META_NAME_LENGTH)strlen((const char *)(recordInfoArray[i].index_name)),
						(const char *)(recordInfoArray[i].index_name),
						META_NULL_HANDLE,
						&varHandle);
			/*lint +e644 */

			if(status == META_SUCCESS)
			{
				storePolicy = META_STORE_POLICY_DEFAULT;
				/* We don't need the function's return value, so we ignore it */
				/*lint -save -e534 */
				xint64_t_to_XI64(&(recordInfoArray[i].position_by_packet), &packetNumber);
				/*lint +e534 */
				status = MetaAssignValueByPacket(
										pContextDesc->contextHandle,
										varHandle,
										recordInfoArray[i].data_length,
										recordInfoArray[i].pData,
										packetNumber,
										storePolicy);

				if (status == META_SUCCESS)
				{
					META_PRINT_DEBUG_4(
						"Store value for con=0x%lx offline session %u var %s and pkt %s",
						contextHandle,
						pContextDesc->offlineHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
				else
				{
					META_PRINT_ERROR_3(
						"MetaAssignValueByPacket has failed for con=0x%lx var %s pkt %s",
						contextHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
			}
			else
			{
				META_PRINT_ERROR_2(
					"MetaDefineVariable has failed for con=0x%lx var %s",
					contextHandle,
					recordInfoArray[i].index_name);
			}
		}
	}

	if (bIsMemoryAllocated == XTRUE)
	{
		for (i=0U; i<pContextDesc->maxRecordInfoArrayLen; ++i)
		{
			tmpStatus = META_MEM_FREE(contextHandle, (void**)&(recordInfoArray[i].pData));

			if ( (tmpStatus != META_SUCCESS) && (status == META_SUCCESS) )
			{
				status = tmpStatus;
				META_PRINT_ERROR_1(
					"META_MEM_FREE Failed, returned value was: %d",
					tmpStatus);
			}
		}
	}

	return (status);
}


/*===========================================================================*/
META_STATUS MetaPdlProjWrapUp(META_CONTEXT		contextHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlProjWrapUp");

	META_STATUS								status;
	META_STATUS								tmpStatus;
	SYSTEM_STATUS							sysStatus;
	META_PDL_PROJ_DESC					   *pContextDesc;
	META_PACKET_NUM							packetNumber;
	uint8_t									recordInfoArrayLength;
	MSM_REC_CA_OFFLINE_RECORD_INFO		    recordInfoArray[4];
	uint8_t									indexNameArr[4][MSM_INDEXER_MAX_NAME_SIZE+1];
	META_VARIABLE							varHandle;
	META_STORE_POLICY						storePolicy;
	unsigned int							i;
	unsigned int							j;
	XBOOL									bIsMemoryAllocated;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	bIsMemoryAllocated = XFALSE;

	status = getContextDescByHandle(contextHandle,
									&pContextDesc);

	if(status == META_SUCCESS)
	{
		recordInfoArrayLength = (uint8_t)pContextDesc->maxRecordInfoArrayLen;
		if (recordInfoArrayLength > 4U)
		{
			META_PRINT_ERROR_1(
				"MetaPdlWrapUp: arrayLen %d > 4",
				recordInfoArrayLength);
				status = META_FAILURE;
		}
	}

	if(status == META_SUCCESS)
	{
		/* the variable recordInfoArrayLength was initialized */
		/*lint -save -e644 */
		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
			/*lint +e644 */
		{
			recordInfoArray[i].data_length	= AllocationSize;
			memset(indexNameArr[i],
					'\0',
					(size_t)MSM_INDEXER_MAX_NAME_SIZE+1U);
			recordInfoArray[i].index_name	= indexNameArr[i];

			/*AllocationSize is bigger (or equal) to maxDataLength, using AllocationSize to avoid fragmentation */
			status = META_MEM_ALLOC(
						AllocationSize,
						contextHandle,
						(void**)&(recordInfoArray[i].pData));

			if(status != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
				"MetaPdlProjStoreInitialData: arrayLen %d > 4",
				recordInfoArrayLength);
				for (j=0U; j<i; ++j)
				{
					META_MEM_FREE(contextHandle, (void**)&(recordInfoArray[j].pData)); /*lint !e534 We ignore of the value of META_MEM_FREE because the status already indicated that we failed */
				}
			}
		}
	}

	/* Call to get data from CA kernel */
	if(status == META_SUCCESS)
	{
		bIsMemoryAllocated = XTRUE;

		sysStatus = MSM_REC_CA_OFFLINE_WrapUp(
						pContextDesc->offlineHandle,
						&recordInfoArrayLength,
						(MSM_REC_CA_OFFLINE_RECORD_INFO*)recordInfoArray);

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			status = META_FAILURE;
			META_PRINT_ERROR_2(
					"MSM_REC_CA_OFFLINE_WrapUp has failed for"
					" con=0x%lx and session %d",
					contextHandle,
					pContextDesc->offlineHandle);
		}
	}

	if(status == META_SUCCESS)
	{
		for (i=0U; (i<recordInfoArrayLength) && (status == META_SUCCESS); ++i)
		{
			/* the variable recordInfoArray was initialized */
			/*lint -save -e644 */

			status = MetaDefineVariable(
						pContextDesc->contextHandle,
				(META_NAME_LENGTH)strlen((const char *)(recordInfoArray[i].index_name)),
						(const char *)(recordInfoArray[i].index_name),
						META_NULL_HANDLE,
						&varHandle);
			/*lint +e644 */

			if(status == META_SUCCESS)
			{
				storePolicy = META_STORE_POLICY_DEFAULT;

				xint64_t_to_XI64(&(recordInfoArray[i].position_by_packet), &packetNumber);/*lint !e534 We don't need the function's return value, so we ignore it */
				status = MetaAssignValueByPacket(
										pContextDesc->contextHandle,
										varHandle,
										recordInfoArray[i].data_length,
										recordInfoArray[i].pData,
										packetNumber,
										storePolicy);

				if (status == META_SUCCESS)
				{
					META_PRINT_DEBUG_4(
						"Store value for con=0x%lx offline session %u var %s and pkt %s",
						contextHandle,
						pContextDesc->offlineHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
				else
				{
					META_PRINT_ERROR_3(
						"MetaAssignValueByPacket has failed for con=0x%lx var %s pkt %s",
						contextHandle,
						recordInfoArray[i].index_name,
						MetaUtlXi64ToHex(packetNumber, hex64Buffer));
				}
			}
			else
			{
				META_PRINT_ERROR_2(
					"MetaDefineVariable has failed for con=0x%lx var %s",
					contextHandle,
					recordInfoArray[i].index_name);
			}
		} /* for */
	}

	if (bIsMemoryAllocated == XTRUE)
	{
		for (i=0U; i<pContextDesc->maxRecordInfoArrayLen; ++i)
		{
			tmpStatus = META_MEM_FREE(contextHandle, (void**)&(recordInfoArray[i].pData));

			if ( (tmpStatus != META_SUCCESS) && (status == META_SUCCESS) )
			{
				status = tmpStatus;
				META_PRINT_ERROR_1(
					"META_MEM_FREE Failed, returned value was: %d",
					tmpStatus);
			}
		}
	}

	return (status);
}


/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
/**   @brief Initialize a new PDL project descriptor with the given MDI context
  *
  *   @param[in] contextHandle a handle identifying the PDL context
  *   @param[in] MCMHandle MCM handle for the PDL context
  *
  *   @param[out] ppPdlProjDescIndex allocated PDL project descriptor
  *
  *	  @return META_SUCCESS If this request was successfully processed
  *	  @return META_FAIL_INTERNAL If this request failed due to
  *           an identical PDL project session that was already opened OR due to
  *			  lack of available PDL project desctiptors
  *	  @pre a MDI context was opened for this PDL project session
  */
/*---------------------------------------------------------------------------*/
static META_STATUS initPdlProjDesc(META_CONTEXT				contextHandle,
								   MCM_MEDIACONN_HANDLE	    MCMHandle,
								   META_PDL_PROJ_DESC	  **ppPdlProjDescIndex)
{
	META_DEBUG_DEFINE_FUNC("initPdlProjDesc");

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
			  && ((uint32_t)i < (*PMaxContexts)); i++)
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

			META_PRINT_FATAL_1(
						  "initPdlProjDesc(con=0x%lx): trying to allocate "
						  " PDL descriptor for given context which is already"
						  " attached to different PDL project session",
						  contextHandle);
		}
	} /* end of for loop */

	/* if found a free descriptor for the new MDI context */
	if(   (status == META_SUCCESS)
	   && (foundDescForMdiCon == XTRUE)
	  )
	{
		/* the variable freeMdiConDescIndex was initialized */
		/*lint -save -e644 */
		metaPdlProjDescs[freeMdiConDescIndex].contextHandle = contextHandle;
		/*lint +e644 */
		metaPdlProjDescs[freeMdiConDescIndex].MCMHandle		= MCMHandle;
		metaPdlProjDescs[freeMdiConDescIndex].offlineHandle	=
									MSM_REC_CA_OFFLINE_ILLEGAL_SESSION_HANDLE;

		*ppPdlProjDescIndex = &(metaPdlProjDescs[freeMdiConDescIndex]);
	}
	else /* !foundDescForMdiCon */
	{
		status = META_FAIL_INTERNAL;

		META_PRINT_FATAL_1(
					  "initPdlProjDesc(con=0x%lx): no available "
					  "PDL project descriptor to allocate",
					  contextHandle);
	}

	return (status);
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
static META_STATUS getEncodingType (const PMT_PARSED_PMT *parsedPmt,
									META_PDL_ENC_TYPE *encType)
{
	META_DEBUG_DEFINE_FUNC("getEncodingType");

	META_STATUS			status = META_SUCCESS;
	int					i = 0;
	META_PDL_ENC_TYPE	lastAVType = META_PDL_ENC_TYPE_UNDEF;
    XBOOL				foundVideoStream = XFALSE;


	/* Requirement: if there's a video encoding type sent it. if not, send the audio one. */
	if (parsedPmt->ComponentCount <= 0)
	{
		META_PRINT_ERROR_1(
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

				case STREAM_TYPE_ISO_IEC_11172_AUDIO:
				case STREAM_TYPE_ISO_IEC_13818_3_AUDIO:
				case STREAM_TYPE_ISO_IEC_13818_7_AUDIO_WITH_ADTS_TRANSPORT_SYNTAX:
					lastAVType = META_PDL_ENC_TYPE_AUDIO;
					break;

				default:
					META_PRINT_ERROR_1(
								"MetaPdlPmtGetEncodingType: Stream type %d not supported",
								parsedPmt->components[i].streamType);
					break;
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
	META_DEBUG_DEFINE_FUNC("storeEncodingType");

	META_STATUS					  status;
	META_ENCODING_STREAM_TYPE	  eType;

	status = META_SUCCESS;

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
		case META_PDL_ENC_TYPE_AUDIO:
			eType = META_ENCODING_STREAM_AUDIO;
			break;
		default:
			status = META_FAILURE;
			META_PRINT_ERROR_2(
						  "storeEncodingType(con=0x%lx, "
						  "encoding type=%d): Invalid encoding type",
						  contextHandle,
						  type);
			break;
	}

	/* if the encoding type conversion succeeded, store it */
	if(status == META_SUCCESS)
	{
		/* the variable eType was initialized */
		/*lint -save -e644 */
		status = MetaSrvStoreVideoEncodingType(contextHandle,
											   eType);
		/*lint +e644 */
	}

	return (status);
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
	META_DEBUG_DEFINE_FUNC("convertPdlPolValToScramblingType");

	META_STATUS      status;

	status = META_SUCCESS;

	switch(pdlPolVal)
	{
		case META_PDL_POL_VAL_CLEAR:
		*pScramblingType = (XUCHAR)SCRAMBLING_NONE;
			break;

		case META_PDL_POL_VAL_ODD:
		*pScramblingType = (XUCHAR)SCRAMBLING_ODD;
			break;

		case META_PDL_POL_VAL_EVEN:
		*pScramblingType = (XUCHAR)SCRAMBLING_EVEN;
			break;

		default:
			status = META_FAILURE;

			META_PRINT_ERROR_1(
						  "Error in convertPdlPolValToScramblingType(polarity "
						  "type=%d): Invalid polarity type",
						  pdlPolVal);
			break;
	}

	return (status);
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
static META_STATUS getContextDescByHandle(META_CONTEXT			contextHandle,
										  META_PDL_PROJ_DESC   **ppContextDesc)
{
	META_DEBUG_DEFINE_FUNC("getContextDescByHandle");

	META_STATUS    status;
	XBOOL		   foundMatchingDesc;
	int			   i;

	status = META_SUCCESS;
	foundMatchingDesc = XFALSE;

	/* search for the PDL descriptor matching the given MDI context */
	for(i = 0;   ((uint32_t)i < (*PMaxContexts))
		      && (foundMatchingDesc == XFALSE); i++)
	{
		/* if the PDL descriptor was found */
		if(metaPdlProjDescs[i].contextHandle == contextHandle)
		{
			foundMatchingDesc = XTRUE;
			*ppContextDesc = &metaPdlProjDescs[i];
		}
	}

	/* the given MDI context was not found */
	if(foundMatchingDesc == XFALSE)
	{
		status = META_FAIL_INVALID_CONTEXT;

		META_PRINT_ERROR_1(
					  "getContextDescByHandle(con=0x%lx): "
					  "can't locate PDL project descriptor for given MDI context",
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
