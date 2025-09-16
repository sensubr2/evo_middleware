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
#define FILE_NAME			"$Workfile: meta_srv_prj.c $"
static const char *helloString		= FILE_NAME;
#endif

#include <string.h>      /* for string manipulation functions 
						    and NULL definition */
#include "ndstypes.h"
#include "ca_meta.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_srv_prj.h"
#include "meta_utl.h"
#include "meta_var.h"
#include "meta_ver.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _SRV_PROJ_SESSION_DESC
{
	META_FN_CONTROL_FUNC_NOTIFY	fnProjControlNotify;
	META_SESSION				sessionHandle;
} SRV_PROJ_SESSION_DESC;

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
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

static	SRV_PROJ_SESSION_DESC		SessionDesc[META_MAX_PDL_CONTEXTS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< local (static) functions prototypes >>>>>>>>>>>>>>>>>>*/

static META_STATUS	convertCaRetCodeToMetaStatus(int	requestStatus);

static META_STATUS getContextBySession(META_SESSION sessionHandle, SRV_PROJ_SESSION_DESC **ppSessionDesc);

static void	convertXecmStructToCaRequestParams (META_XECM_DATA	      *pXecmData,
											    CAMETA_REQUEST_PARAMS *pCaRequestParams);

static void	convertCaRequestParamsToXecmStruct (CAMETA_REQUEST_PARAMS *pCaRequestParams,
												META_XECM_DATA	      *pXecmData);

static void		fnProjControlFunctionNotify(
							META_SESSION			sessionHandle,
							NDS_ULONG				requestType,
							XULONG					requestParamsLen,
							void				   *pRequestParams,
							XULONG					additionalDescriptorsLen,
							XUCHAR				   *pAdditionalDescriptors);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< MDI Logic interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
META_STATUS	MetaSrvProjInit(void)
{
	int i;
		
	META_PRINT_1 (moduleDebug, "%s", helloString);

	/*initialize session descriptors*/
	for (i = 0; i < META_MAX_PDL_CONTEXTS; i++)
	{
		SessionDesc[i].sessionHandle		= META_SESSION_INVALID;
		SessionDesc[i].fnProjControlNotify	= NULL;
	}
	
	return (META_SUCCESS);
}

/*===========================================================================*/
META_STATUS	MetaSrvProjOpenSession(META_SESSION	sessionHandle)
{
	META_STATUS			metaStatus;
	int					i;
	int					indexAllocated;

	metaStatus 		= META_FAIL_NO_AVAIL_CONTEXT;
	indexAllocated 	= -1;

	for (i = 0; 
		 (i < META_MAX_PDL_CONTEXTS)
		 && (indexAllocated == -1);
		 i++)
	{
		if (SessionDesc[i].sessionHandle == META_SESSION_INVALID)
		{
			SessionDesc[i].sessionHandle = sessionHandle;
			indexAllocated = i;
			metaStatus = MetaVerifierOpenConversionSession(sessionHandle);
		}
	}

	if (metaStatus != META_SUCCESS)
	{
		if (indexAllocated != -1)
		{
			SessionDesc[indexAllocated].sessionHandle = META_SESSION_INVALID;
		}
		META_PRINT_3 (META_MESSAGE_ERROR, 
					  "MetaSrvProjOpenSession sessionHandle=%lu returned status %s [%d]",
					  sessionHandle,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);
	}
	else
	{
		META_PRINT_1 (moduleDebug, 
					  "MetaSrvProjOpenSession sessionHandle=%lu)",
					  sessionHandle);
	}
	
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	MetaSrvProjCloseSession(META_SESSION	sessionHandle)
{
	META_STATUS					metaStatus;
	SRV_PROJ_SESSION_DESC		*pSessionDesc;

	metaStatus = getContextBySession(sessionHandle, &pSessionDesc);

	if (metaStatus == META_SUCCESS)
	{
		pSessionDesc->sessionHandle 		= META_SESSION_INVALID;
		pSessionDesc->fnProjControlNotify 	= NULL;

		metaStatus = MetaVerifierCloseConversionSession(sessionHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_1 (moduleDebug, 
					  "MetaSrvProjCloseSession sessionHandle=%lu)",
					  sessionHandle);
	}
	else
	{
		META_PRINT_3 (META_MESSAGE_ERROR, 
					  "MetaSrvProjOpenSession sessionHandle=%lu returned status %s [%d]",
					  sessionHandle,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);		
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	MetaSrvProjRegControlFuncNotify(
					META_SESSION						sessionHandle,
					META_FN_CONTROL_FUNC_NOTIFY	        fnControlFunctionNotify)
{
	META_STATUS						metaStatus;
	SRV_PROJ_SESSION_DESC			*pSessionDesc;

	META_PRINT_1 (moduleDebug, 
				  "MetaSrvProjRegControlFuncNotify sessionHandle=%lu)",
				  sessionHandle);

	pSessionDesc = NULL;

	metaStatus = getContextBySession(sessionHandle, &pSessionDesc);

	if (metaStatus == META_SUCCESS)
	{
		pSessionDesc->fnProjControlNotify = fnControlFunctionNotify;

		metaStatus = MetaVerifierRegConversionDoneNotify(
									sessionHandle,
									fnProjControlFunctionNotify);
	}

	if (metaStatus != META_SUCCESS)
	{
		if (pSessionDesc != NULL)
		{
			pSessionDesc->fnProjControlNotify = NULL;	
		}
		
		META_PRINT_3 (META_MESSAGE_ERROR, 
			"MetaSrvProjOpenSession sessionHandle=%lu returned status %s [%d]",
			sessionHandle,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}

	return (metaStatus);
}



/*===========================================================================*/
META_STATUS MetaSrvProjControlFunc(
							META_SESSION		sessionHandle,
							META_REQUEST_TYPE	requestType,
							XULONG				requestParamsLength,
							void			   *pRequestParams,
							XULONG				additionalDescriptorsLen,
							XUCHAR			   *pAdditionalDescriptors)
{
	META_STATUS				metaStatus;
	NDS_ULONG				caStatus;
	CAMETA_REQUEST_PARAMS   caMetaRequestParams;
	XULONG					convParamsLength;
	SRV_PROJ_SESSION_DESC	*pSessionDesc;
	
	META_PRINT_1 (moduleDebug, 
				  "MetaSrvProjControlFunc sessionHandle=%lu)",
				  sessionHandle);

	metaStatus = META_SUCCESS;

	if (requestType != META_REQ_CONVERT_CP)
	{
		META_PRINT_2(
					META_MESSAGE_ERROR,
					"MetaSrvProjControlFunc (session handle=%u): "
					"invalid requestType %lu",
					sessionHandle,
					requestType);	
		metaStatus = META_FAIL_UNRECOG_REQ_TYPE;
	}

	if (metaStatus == META_SUCCESS)
	{
		if (requestParamsLength > 0)
		{
			convertXecmStructToCaRequestParams ((META_XECM_DATA*) pRequestParams,
											     &caMetaRequestParams);
			metaStatus = getContextBySession(sessionHandle, &pSessionDesc);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_3 (META_MESSAGE_ERROR, 
					"MetaSrvProjOpenSession sessionHandle=%lu returned status %s [%d]",
					sessionHandle,
					MetaUtlStatusToString(metaStatus),
					metaStatus);
			}
		}
		else
		{
	       metaStatus = META_FAIL_INVALID_PARAM;
		}
	}

	if (   (metaStatus == META_SUCCESS)
		&& (pSessionDesc->fnProjControlNotify == NULL))
	{
		META_PRINT_1(
			META_MESSAGE_FATAL, 
			"MetaSrvProjControlFunc: No notification function" 
			" registered for session handle %lu!",
			sessionHandle);
		metaStatus = META_FAIL_NO_CALLBACK_REG;
	}
	
	if (metaStatus == META_SUCCESS)
	{
		requestType = METACA_CONVERT_CP;
		convParamsLength = sizeof(caMetaRequestParams);
			                
		caStatus = MetaVerifierExtControlFunction(
										sessionHandle,
										requestType,
										convParamsLength, 
										&caMetaRequestParams,
										additionalDescriptorsLen,
										pAdditionalDescriptors);
		metaStatus = convertCaRetCodeToMetaStatus(caStatus);
	}

	return (metaStatus);
}


/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
/**   @brief covert CAMETA_RetCode to META_STATUS
  *   @param[in] requestStatus CA status
  *	  @return  the converted status
  */
/*---------------------------------------------------------------------------*/
static META_STATUS	convertCaRetCodeToMetaStatus(int	requestStatus)
{
	META_STATUS						metaStatus;

	switch(requestStatus)
	{
		case CAMETA_OK:
			metaStatus = META_SUCCESS;
			break;
		case CAMETA_IN_PROGRESS:
			metaStatus = META_IN_PROGRESS;
			break;
		case CAMETA_INVALID_PARAM:
			metaStatus = META_FAIL_INVALID_PARAM;
			break;
		case CAMETA_NOT_ENOUGH_SPACE:
			metaStatus = META_FAIL_NOT_ENOUGH_SPACE;
			break;
		case CAMETA_PACKET_NOT_FOUND: 
			metaStatus = META_FAIL_CP_NOT_FOUND;
			break;
		case CAMETA_UNRECOG_REQ_TYPE:
			metaStatus = META_FAIL_UNRECOG_REQ_TYPE;
			break;
		case CAMETA_CP_CONVERTED:
			metaStatus = META_CP_CONVERTED;
			break;
		case CAMETA_CP_UNCHANGED:
			metaStatus = META_FAIL_CP_UNCHANGED;
			break;
		case CAMETA_CONVERT_UNAVAIL:
			metaStatus = META_FAIL_CONVERT_UNAVAIL;
			break;
		case CAMETA_BAD_PACKET:
			metaStatus = META_FAIL_BAD_CP;
			break;	
		case CAMETA_RECM_NOT_FOUND:
			metaStatus = META_FAIL_INVALID_INPUT_FORMAT;
			break;
		default:
				metaStatus = META_FAILURE;
				META_PRINT_1(
					META_MESSAGE_FATAL, 
					"convertCaRetCodeToMetaStatus ca Return status not found, "
					"requestStatus=%i",
					requestStatus);
			break;			
	}

	return (metaStatus);
}

/*---------------------------------------------------------------------------*/
/**   @brief retrieve pointer to context descriptor
  *
  *   @param[in]  sessionHandle
  *   @param[out] ppSessionDesc the context pointer
  *   @return META_SUCCESS if OK otherwise META_FAIL_INVALID_CONTEXT
  */
/*---------------------------------------------------------------------------*/
static META_STATUS getContextBySession(META_SESSION sessionHandle, SRV_PROJ_SESSION_DESC **ppSessionDesc)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;
	int							i;

	metaStatus = META_FAIL_INVALID_CONTEXT;

	for (i = 0; 
		 (i < META_MAX_PDL_CONTEXTS)
		 && (metaStatus == META_FAIL_INVALID_CONTEXT);
		 i++)
	{
		if (SessionDesc[i].sessionHandle == sessionHandle)
		{
			metaStatus = META_SUCCESS;
			*ppSessionDesc = &SessionDesc[i];
		}
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3 (META_MESSAGE_ERROR, 
			"MetaSrvProjOpenSession sessionHandle=%lu returned status %s [%d]",
			sessionHandle,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}

	return(metaStatus);
}


/*---------------------------------------------------------------------------*/
/**   @brief Convert META_XECM_DATA to CAMETA_REQUEST_PARAMS
  *   @param[in]  pXecmData XECM data in META_XECM_DATA format
  *   @param[out] pCaRequestParams Same data in CAMETA_REQUEST_PARAMS format
  */
/*---------------------------------------------------------------------------*/
static void	convertXecmStructToCaRequestParams (META_XECM_DATA	      *pXecmData,
											    CAMETA_REQUEST_PARAMS *pCaRequestParams)
{

    pCaRequestParams->request_id = (NDS_ULONG) pXecmData->requestId;
    pCaRequestParams->ecm_pid = (NDS_USHORT) pXecmData->ecmPid;
    pCaRequestParams->ecm_polarity = (NDS_BYTE) pXecmData->ecmPolarity;
    pCaRequestParams->control_packet_length = pXecmData->controlPacketLength;
	pCaRequestParams->control_packet = pXecmData->pControlPacket;
    pCaRequestParams->tag_length = pXecmData->tagLength;
	pCaRequestParams->tag = pXecmData->tag;
    pCaRequestParams->index_info_length = pXecmData->indexInfoLength;
	pCaRequestParams->index_info = pXecmData->indexInfo;
	pCaRequestParams->request_status = CAMETA_OK;
}


/*---------------------------------------------------------------------------*/
/**   @brief Convert CAMETA_REQUEST_PARAMS to META_XECM_DATA 
  *   @param[in] pCaRequestParams Data in CAMETA_REQUEST_PARAMS format
  *   @param[out]  pXecmData Same data in META_XECM_DATA format
  */
/*---------------------------------------------------------------------------*/
static void convertCaRequestParamsToXecmStruct (CAMETA_REQUEST_PARAMS *pCaRequestParams,
				   							           META_XECM_DATA	     *pXecmData)
{
    pXecmData->requestId = (XULONG) pCaRequestParams->request_id; 
    pXecmData->ecmPid= (XUSHORT) pCaRequestParams->ecm_pid;
    pXecmData->ecmPolarity = (META_SRV_POL) pCaRequestParams->ecm_polarity;
    pXecmData->controlPacketLength = pCaRequestParams->control_packet_length;
    pXecmData->pControlPacket = pCaRequestParams->control_packet;
	pXecmData->tagLength = pCaRequestParams->tag_length;
	memcpy(pXecmData->tag, pCaRequestParams->tag, pCaRequestParams->tag_length);
	pXecmData->indexInfoLength = pCaRequestParams->index_info_length;
	memcpy(pXecmData->indexInfo, pCaRequestParams->index_info, pCaRequestParams->index_info_length);
}

/*---------------------------------------------------------------------------*/
/**   @brief notification function for processing of the request is completed
  *   @param[in] sessionHandle 	sessionHandle a handle identifying the session
  *   @param[in] status The status of the request
  *   @param[in] requestType The request type
  *   @param[in] requestParamsLen The length of pRequestParams
  *   @param[in] pRequestParams The request parameters
  *   @param[in] additionalDescriptorsLen The length of pAdditionalDescriptors
  *   @param[in] pAdditionalDescriptors Additional data
  */
/*---------------------------------------------------------------------------*/
static void fnProjControlFunctionNotify(
								META_SESSION            sessionHandle,	
								NDS_ULONG				requestType,  
								XULONG					requestParamsLen,
								void				   *pRequestParams,
								XULONG					additionalDescriptorsLen,
								XUCHAR			       *pAdditionalDescriptors)
{
	META_STATUS						metaStatus;
	META_STATUS                     convertedStatus;
	META_XECM_DATA					xecmData;
	CAMETA_REQUEST_PARAMS*			requestParams;
	XULONG							requestParamsLenNotify;
	SRV_PROJ_SESSION_DESC			*pSessionDesc;

	META_PRINT_1 (moduleDebug,
		          "fnProjControlFunctionNotify  sessionHandle=%lu",
		          sessionHandle);

	/* UNUSED_ARGUMENT macro bellow is intended to silence the compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(requestType);

	metaStatus = META_SUCCESS;
	requestParams = (CAMETA_REQUEST_PARAMS *) pRequestParams;
	if ((requestParamsLen > 0) && (requestParams != NULL))
	{
		convertCaRequestParamsToXecmStruct (requestParams, &xecmData);
		
		metaStatus = getContextBySession(sessionHandle, &pSessionDesc);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_3 (META_MESSAGE_ERROR, 
				"MetaSrvProjOpenSession sessionHandle=%lu returned status %s [%d]",
				sessionHandle,
				MetaUtlStatusToString(metaStatus),
				metaStatus);
		}
	}
	else
	{
		META_PRINT_2(
			META_MESSAGE_FATAL, 
			"fnProjControlFunctionNotify: requestParamsLen is %d for"
			" session handle %u!",
			requestParamsLen, 
			sessionHandle);
        metaStatus = META_FAIL_INVALID_PARAM;
	}	

	if (metaStatus == META_SUCCESS)
	{
		if (pSessionDesc->fnProjControlNotify == NULL)
		{
			META_PRINT_1(
				META_MESSAGE_FATAL, 
				"fnProjControlFunctionNotify: No notification function" 
				" registered for session handle %u!",
				sessionHandle);
			metaStatus = META_FAIL_NO_CALLBACK_REG;
		}
	}
	
	if (metaStatus == META_SUCCESS) 
	{
		convertedStatus = convertCaRetCodeToMetaStatus(requestParams->request_status);
		requestParamsLenNotify = sizeof(xecmData);

		(*(pSessionDesc->fnProjControlNotify)) (sessionHandle,
												convertedStatus,
												0, /* real cookie passed by meta_srv */
												META_REQ_CONVERTED_CP, /* converting request type here */
												requestParamsLenNotify,
												&xecmData,
												additionalDescriptorsLen,
												pAdditionalDescriptors);
	}

}
