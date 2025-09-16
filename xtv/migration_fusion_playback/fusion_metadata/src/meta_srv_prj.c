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
#define FILE_NAME			"meta_srv_prj.c $"
#endif

#include <string.h>      /* for string manipulation functions
						    and NULL definition */
#include "msm_services.h"

#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_utl.h"
#include "meta_srv_prj.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_SRV_PRJ_FILE_ID, "META_SRV_PRJ");

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _META_PROJ_CONTROL_DATA
{
	META_SESSION				  sessionHandle;
	MSM_SERVICES_SESSION_HANDLE   msmServSessionHandle;
	META_FN_CONTROL_FUNC_NOTIFY	  fnProjControlNotify;

} META_PROJ_CONTROL_DATA;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define META_SRV_PRJ_MAX_BUFFER_LENGTH           256U

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	META_PROJ_CONTROL_DATA		projControlData;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< local (static) functions prototypes >>>>>>>>>>>>>>>>>>*/

static void		fnProjControlFunctionNotify(
					MSM_SERVICES_SESSION_HANDLE		msmServSessionHandle,
					SYSTEM_STATUS					sysStatus,
					MSM_SERVICES_REQUEST_TYPE		msmServRequestType,
					uint32_t						dataLength,
					void						   *pData,
					uint32_t						additionalDataLength,
					uint8_t						   *pAdditionalData,
					MSM_SERVICES_USER_COOKIE		cookie);

static META_STATUS	convertServicesStatusToMetaStatus(SYSTEM_STATUS	sysStatus);

static META_STATUS serializeRequestParams(void* pRequestParams, XUCHAR* pSerializedRequestParams, uint32_t *pBuffLength);

static META_STATUS deSerializeControldata(void* pData, META_XECM_DATA* pXecmData);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< MDI Logic interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
META_STATUS	MetaSrvProjInit(void)
{
	projControlData.sessionHandle		 = META_SESSION_INVALID;
	projControlData.msmServSessionHandle = MSM_SERVICES_ILLEGAL_SESSION_HANDLE;
	projControlData.fnProjControlNotify  = NULL;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS	MetaSrvProjOpenSession(META_SESSION	sessionHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvProjOpenSession");

	META_STATUS		metaStatus;
	SYSTEM_STATUS	sysStatus;

	META_PRINT_DEBUG_1(
				 "MetaSrvProjOpenSession sessionHandle=%lu)",
				 sessionHandle);

	sysStatus = MSM_SERVICES_OpenSession(&(projControlData.msmServSessionHandle));

	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		projControlData.sessionHandle = sessionHandle;
	}

	metaStatus = convertServicesStatusToMetaStatus(sysStatus);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	MetaSrvProjCloseSession(META_SESSION	sessionHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvProjCloseSession");

	META_STATUS		metaStatus;
	SYSTEM_STATUS	sysStatus;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_1(
				 "MetaSrvProjCloseSession sessionHandle=%lu)",
				 sessionHandle);

	if (projControlData.sessionHandle != sessionHandle)
	{
		META_PRINT_ERROR_1(
					 "MetaSrvProjCloseSession invalid session handle %lu",
					 sessionHandle);
		metaStatus = META_FAIL_INVALID_SESSION;
	}

	if (metaStatus == META_SUCCESS)
	{
		sysStatus = MSM_SERVICES_CloseSession(projControlData.msmServSessionHandle);

		/* invalidating the descriptor anyway */
		projControlData.sessionHandle		 = META_SESSION_INVALID;
		projControlData.msmServSessionHandle = MSM_SERVICES_ILLEGAL_SESSION_HANDLE;

		metaStatus = convertServicesStatusToMetaStatus(sysStatus);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	MetaSrvProjRegControlFuncNotify(
					META_SESSION						sessionHandle,
					META_FN_CONTROL_FUNC_NOTIFY	        fnControlFunctionNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvProjRegControlFuncNotify");

	META_STATUS		metaStatus;
	SYSTEM_STATUS	sysStatus;

	META_PRINT_DEBUG_1(
				 "MetaSrvProjRegControlFuncNotify sessionHandle=%lu)",
				 sessionHandle);

    metaStatus = META_SUCCESS;

	if (projControlData.sessionHandle != sessionHandle)
	{
		META_PRINT_ERROR_1(
					 "MetaSrvProjRegControlFuncNotify invalid session handle %lu",
					 sessionHandle);
		metaStatus = META_FAIL_INVALID_SESSION;
	}

	if (metaStatus == META_SUCCESS)
	{
		sysStatus = MSM_SERVICES_RegControlFunctionListener(
							projControlData.msmServSessionHandle,
							fnProjControlFunctionNotify,
							0U); /* no need for cookie */

		if (SYSTEM_STATUS_IS_OK(sysStatus))
		{
			projControlData.fnProjControlNotify = fnControlFunctionNotify;
		}

		metaStatus = convertServicesStatusToMetaStatus(sysStatus);
	}

	return (metaStatus);
}



/*===========================================================================*/
META_STATUS MetaSrvProjControlFunc(
							META_SESSION		sessionHandle,
							META_REQUEST_TYPE	requestType,
							XULONG				requestParamsLength,
							void				*pRequestParams,
							XULONG				additionalDescriptorsLen,
							XUCHAR				*pAdditionalDescriptors)
{
	META_DEBUG_DEFINE_FUNC("MetaSrvProjControlFunc");

	META_STATUS					metaStatus;
	SYSTEM_STATUS				sysStatus;
	MSM_SERVICES_REQUEST_TYPE	msmServRequestType;
	XUCHAR						aSerializedRequestParams[META_SRV_PRJ_MAX_BUFFER_LENGTH];

	META_PRINT_DEBUG_1(
				 "MetaSrvProjControlFunc sessionHandle=%lu)",
				 sessionHandle);

	msmServRequestType = MSM_SERVICES_REQUEST_TYPE_UNDEF;
	metaStatus = META_SUCCESS;

	if (projControlData.sessionHandle != sessionHandle)
	{
		META_PRINT_ERROR_1(
					 "MetaSrvProjControlFunc invalid session handle %lu",
					 sessionHandle);
		metaStatus = META_FAIL_INVALID_SESSION;
	}

	if (metaStatus == META_SUCCESS)
	{
		if (projControlData.fnProjControlNotify == NULL)
		{
			META_PRINT_ERROR_1(
				"fnProjControlFunctionNotify: No notification function"
				" registered for session handle %lu!",
				projControlData.sessionHandle);

			metaStatus = META_FAIL_NO_CALLBACK_REG;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		switch(requestType)
		{
		case META_REQ_CONVERT_CP:
			msmServRequestType = MSM_SERVICES_REQUEST_TYPE_CA_PACKET;
			break;
		default:
			META_PRINT_ERROR_1(
					     "MetaSrvProjControlFunc invalid request type %u",
					     requestType);
			metaStatus = META_FAIL_INVALID_PARAM;
			break;
		}
	}

	/*serialize pRequestParams in order to send correctlly*/
	if (META_SUCCESS == metaStatus)
	{
		metaStatus = serializeRequestParams(pRequestParams, (XUCHAR*)aSerializedRequestParams, (uint32_t*)&requestParamsLength); /*lint !e644 the variable aSerializedRequestParams not need to be initialized*/

		if (requestParamsLength > META_SRV_PRJ_MAX_BUFFER_LENGTH)
		{
			META_PRINT_ERROR_3(
					"requestParamsLength > META_SRV_PRJ_MAX_BUFFER_LENGTH [%lu>%d], "
					"the serilisation of pRequestParams was failed [sessionHandle=%lu]",
					requestParamsLength,
					META_SRV_PRJ_MAX_BUFFER_LENGTH,
					sessionHandle);

			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/* the variable msmServRequestType was initialized */
		/*lint -save -e644 */
		sysStatus = MSM_SERVICES_ControlFunction(
							projControlData.msmServSessionHandle,
							msmServRequestType,
							requestParamsLength,
							(void*)aSerializedRequestParams,
							additionalDescriptorsLen,
							pAdditionalDescriptors);
		/*lint +e644 */

		metaStatus = convertServicesStatusToMetaStatus(sysStatus);
	}

	return (metaStatus);
}


/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
/**   @brief Notifies that processing of the request is completed {ASYNC}

	  @param[in] msmServSessionHandle A handle to the session.
	  @param[in] status The status of the request
      @param[in] msmServRequestType The request type
      @param[in] dataLength The length of pData
	  @param[in] pData Proprietary data according to the system
				{SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
      @param[in] additionalDataLength The length pAdditional_data
	  @param[in] pAdditionalData {SIZEPARAM(additionalDataLength) SIZECONST(UNDEFINED)}
	  @param[in] cookie The cookie sent with the call to
				 #MSM_SERVICES_RegisterAssignmentListener

      @sa #MSM_SERVICES_RegControlFunctionListener
 */
/*---------------------------------------------------------------------------*/
static void fnProjControlFunctionNotify(
					MSM_SERVICES_SESSION_HANDLE		msmServSessionHandle,
					SYSTEM_STATUS					sysStatus,
					MSM_SERVICES_REQUEST_TYPE		msmServRequestType,
					uint32_t						dataLength,
					void						   *pData,
					uint32_t						additionalDataLength,
					uint8_t						   *pAdditionalData,
					MSM_SERVICES_USER_COOKIE		cookie)
{
	META_DEBUG_DEFINE_FUNC("fnProjControlFunctionNotify");

	META_STATUS				metaStatus;
	META_REQUEST_TYPE		requestType;
	META_XECM_DATA			xecmData;

	META_PRINT_DEBUG_1(
		          "fnProjControlFunctionNotify  msmServSessionHandle=%u",
		          msmServSessionHandle);

	metaStatus = META_SUCCESS;

	if (projControlData.msmServSessionHandle != msmServSessionHandle)
	{
		META_PRINT_ERROR_1(
			"fnProjControlFunctionNotify invalid services session handle %u",
			msmServSessionHandle);
		metaStatus = META_FAIL_INVALID_SESSION;
	}

	if (metaStatus == META_SUCCESS)
	{
		switch(msmServRequestType)
		{
		case MSM_SERVICES_REQUEST_TYPE_CA_PACKET:
			requestType = META_REQ_CONVERTED_CP;
			break;
		default:
			META_PRINT_ERROR_1(
				"fnProjControlFunctionNotify invalid msm serives request type %u",
				msmServRequestType);
			metaStatus = META_FAIL_INVALID_PARAM;
			break;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((projControlData.fnProjControlNotify == NULL))
		{
			META_PRINT_ERROR_1(
				"fnProjControlFunctionNotify: No notification function"
				" registered for session handle %lu!",
				projControlData.sessionHandle);

			metaStatus = META_FAIL_NO_CALLBACK_REG;
		}
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = deSerializeControldata(pData, &xecmData);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = convertServicesStatusToMetaStatus(sysStatus);

		/* the variable requestType was initialized */
		/*lint -save -e645 -e644 */
		(*(projControlData.fnProjControlNotify)) (projControlData.sessionHandle,
												  metaStatus,
												  0U, /* real cookie passed by meta_srv */
												  requestType,
												  sizeof(xecmData),
												  (void*)&xecmData,
												  additionalDataLength,
												  pAdditionalData);
		/*lint +e645 +e644 */
	}
}

/*---------------------------------------------------------------------------*/
/**   @brief covert SYSTEM_STATUS to META_STATUS
  *   @param[in] sysStatus system status
  *	  @return  the converted status
  */
/*---------------------------------------------------------------------------*/
static META_STATUS	convertServicesStatusToMetaStatus(SYSTEM_STATUS	sysStatus)
{
	META_DEBUG_DEFINE_FUNC("convertServicesStatusToMetaStatus");

	META_STATUS		metaStatus;

	switch(sysStatus)
	{
		case MSM_SERVICES_STATUS_OK:
			metaStatus = META_SUCCESS;
			break;
		case MSM_SERVICES_STATUS_IN_PROGRESS:
			metaStatus = META_IN_PROGRESS;
			break;
		case MSM_SERVICES_STATUS_CA_PKT_PROCESSED:
			metaStatus = META_CP_CONVERTED;
			break;
		case MSM_SERVICES_STATUS_ERROR:
			metaStatus = META_FAILURE;
			break;
		case MSM_SERVICES_STATUS_INVALID_SESSION_HANDLE:
			metaStatus = META_FAILURE; /* It is internal error for meta_srv_prj.c */
			break;
		case MSM_SERVICES_STATUS_NO_CALLBACK_REG:
			metaStatus = META_FAILURE; /* It is internal error for meta_srv_prj.c */
			break;
		case MSM_SERVICES_STATUS_CA_PACKET_NOT_FOUND:
			metaStatus = META_FAIL_CP_NOT_FOUND;
			break;
		case MSM_SERVICES_STATUS_INVALID_PARAM:
			metaStatus = META_FAIL_INVALID_PARAM;
			break;
		case MSM_SERVICES_STATUS_NOT_ENOUGH_SPACE:
			metaStatus = META_FAIL_NOT_ENOUGH_SPACE;
			break;
		case MSM_SERVICES_STATUS_UNRECOG_REQ_TYPE:
			metaStatus = META_FAIL_UNRECOG_REQ_TYPE;
			break;
		case MSM_SERVICES_STATUS_PROCESSING_UNAVAIL:
			metaStatus = META_FAIL_CONVERT_UNAVAIL;
			break;
		case MSM_SERVICES_STATUS_BAD_CA_PACKET:
			metaStatus = META_FAIL_BAD_CP;
			break;
		case MSM_SERVICES_STATUS_CA_PACKET_UNCHANGED:
			metaStatus = META_FAIL_CP_UNCHANGED;
			break;
		case MSM_SERVICES_STATUS_INVALID_INPUT_FORMAT:
			metaStatus = META_FAIL_INVALID_INPUT_FORMAT;
			break;
		default:
			metaStatus = META_FAILURE;
			META_PRINT_ERROR_1(
					"convertServicesStatusToMetaStatus system status not found"
					" sysStatus=0x%x",
					sysStatus);
			break;
	}

	META_PRINT_DEBUG_2(
		         "system status = 0x%x, meta status = %s",
				 sysStatus,
				 MetaUtlStatusToString(metaStatus));

	return (metaStatus);
}

/*---------------------------------------------------------------------------*/
/**   @brief serializing the pRequestParams data in order to solve
*		little/big endian problems and pointers
*   @param[in] pRequestParams the requested params
*   @param[out] pSerializedRequestParams the data serialized
*
*   @return  #META_SUCCESS or other status if error occured
*/
/*---------------------------------------------------------------------------*/
static META_STATUS serializeRequestParams(void* pRequestParams, XUCHAR* pSerializedRequestParams, uint32_t *pBuffLength)
{
	META_DEBUG_DEFINE_FUNC("serializeRequestParams");

	META_STATUS		metaStatus;
	uint32_t		positionInMsg;
	META_XECM_DATA	*pXecmData;



	metaStatus = META_SUCCESS;
	positionInMsg = 0U;
	pXecmData = (META_XECM_DATA*)pRequestParams;

	/************************************************************************
		the data structure serialized:
			-4Bytes - requestId,
			-2Bytes - ecmPid,
			-1Byte - ecmPolarity
			-4Bytes - controlPacketLength
			-controlPacketLength Bytes - ControlPacket
			-4Bytes - tagLength
			-8Bytes - tag
			-4Bytes - indexInfoLength
			-8Byte - infoLength
	*************************************************************************/

	metaStatus = MetaUtlIntToMsb(&pXecmData->requestId,
								&pSerializedRequestParams[positionInMsg],
								sizeof(pXecmData->requestId));

	positionInMsg += sizeof(pXecmData->requestId);

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlIntToMsb(&pXecmData->ecmPid,
								&pSerializedRequestParams[positionInMsg],
								sizeof(pXecmData->ecmPid));

		positionInMsg += sizeof(pXecmData->ecmPid);
	}

	pSerializedRequestParams[positionInMsg] = pXecmData->ecmPolarity;

	positionInMsg++;

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlIntToMsb(&pXecmData->controlPacketLength,
			&pSerializedRequestParams[positionInMsg],
			sizeof(pXecmData->controlPacketLength));

		positionInMsg += sizeof(pXecmData->controlPacketLength);
	}

	if (META_SUCCESS == metaStatus)
	{
		memcpy(&pSerializedRequestParams[positionInMsg],
				pXecmData->pControlPacket,
				pXecmData->controlPacketLength);

		positionInMsg += pXecmData->controlPacketLength;
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlIntToMsb(&pXecmData->tagLength,
			&pSerializedRequestParams[positionInMsg],
			sizeof(pXecmData->tagLength));

		positionInMsg += sizeof(pXecmData->tagLength);
	}

	if (META_SUCCESS == metaStatus)
	{
		memcpy(&pSerializedRequestParams[positionInMsg],
				pXecmData->tag,
				pXecmData->tagLength);

		positionInMsg += pXecmData->tagLength;
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlIntToMsb(&pXecmData->indexInfoLength,
			&pSerializedRequestParams[positionInMsg],
			sizeof(pXecmData->indexInfoLength));

		positionInMsg += sizeof(pXecmData->indexInfoLength);
	}

	if (META_SUCCESS == metaStatus)
	{
		memcpy(&pSerializedRequestParams[positionInMsg],
				pXecmData->indexInfo,
				pXecmData->indexInfoLength);

		positionInMsg += pXecmData->indexInfoLength;
	}

	*pBuffLength = positionInMsg;

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_1(
						"serialization failed metaStatus=%u",
						metaStatus);
	}

	return(metaStatus);
}

/*---------------------------------------------------------------------------*/
/**   @brief de-serializing the data recieved
*   @param[in] pData the data to be de-serialized
*   @param[out] pXecmData
*
*   @return  #META_SUCCESS or other status if error occured
*/
/*---------------------------------------------------------------------------*/

static META_STATUS deSerializeControldata(void* pData, META_XECM_DATA* pXecmData)
{
	META_DEBUG_DEFINE_FUNC("deSerializeControldata");

	META_STATUS		metaStatus;
	uint32_t		positionInMsg;
	XUCHAR			*pBuffData;



	metaStatus = META_SUCCESS;
	positionInMsg = 0U;
	pBuffData = (XUCHAR*)pData;

	/************************************************************************
	the data structure serialized:
	-4Bytes - requestId,
	-2Bytes - ecmPid,
	-1Byte - ecmPolarity
	-4Bytes - controlPacketLength
	-controlPacketLength Bytes - ControlPacket
	-4Bytes - tagLength
	-8Bytes - tag
	-4Bytes - indexInfoLength
	-8Byte - infoLength
	************************************************************************/
	metaStatus = MetaUtlMsbToInt(&pBuffData[positionInMsg],
								sizeof(pXecmData->requestId),
								&(pXecmData->requestId),
								sizeof(pXecmData->requestId) );

	positionInMsg += sizeof(pXecmData->requestId);

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlMsbToInt(&pBuffData[positionInMsg],
									sizeof(pXecmData->ecmPid),
									&(pXecmData->ecmPid),
									sizeof(pXecmData->ecmPid));

		positionInMsg += sizeof(pXecmData->ecmPid);
	}

	pXecmData->ecmPolarity = pBuffData[positionInMsg++];

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlMsbToInt(&pBuffData[positionInMsg],
									sizeof(pXecmData->controlPacketLength),
									&(pXecmData->controlPacketLength),
									sizeof(pXecmData->controlPacketLength));

		positionInMsg += sizeof(pXecmData->controlPacketLength);
	}

	if (META_SUCCESS == metaStatus)
	{
		/*we don't need to reallocate memory to the control packet since it
			was allocated by the IPC and we are running on same task synchronously
			so just set the pointer to point to the right place*/
		pXecmData->pControlPacket = &(pBuffData[positionInMsg]);

		positionInMsg += pXecmData->controlPacketLength;
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlMsbToInt(&pBuffData[positionInMsg],
									sizeof(pXecmData->tagLength),
									&pXecmData->tagLength,
									sizeof(pXecmData->tagLength));

		positionInMsg += sizeof(pXecmData->tagLength);
	}

	if (META_SUCCESS == metaStatus)
	{
		memcpy(pXecmData->tag,
				&pBuffData[positionInMsg],
				pXecmData->tagLength);

		positionInMsg += pXecmData->tagLength;
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlMsbToInt(&pBuffData[positionInMsg],
										sizeof(pXecmData->indexInfoLength),
										&pXecmData->indexInfoLength,
										sizeof(pXecmData->indexInfoLength));

		positionInMsg += sizeof(pXecmData->indexInfoLength);
	}

	if (META_SUCCESS == metaStatus)
	{
		memcpy(pXecmData->indexInfo,
				&pBuffData[positionInMsg],
				pXecmData->indexInfoLength);

		positionInMsg += pXecmData->indexInfoLength;
	}


	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_1(
			"deSerializeControldata failed metaStatus=%u",
			metaStatus);
	}

	return(metaStatus);


}


