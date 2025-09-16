/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"PdlConversion.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "CUnit.h"
#include "Automated.h"

#include "ndstypes.h"
#include "ca_meta.h"
#include "raspldi.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "metaCunit_testQueue.h"
#include "metaCunit_recordings.h"
#include "metaCunit_playbacks.h"
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "meta_srv.h"


#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

static void conversionCB  (
					META_SESSION			sessionHandle,
					META_STATUS				status,
					META_USER_COOKIE		cookie,
					META_REQUEST_TYPE		requestType,
					XULONG					requestParamsLen,
					void				   *pRequestParams,
					XULONG					additionalDescriptorsLen,
					XUCHAR				   *pAdditionalDescriptors);

static META_SESSION		sessionHandle1;
static META_SESSION		sessionHandle2;


static META_USER_COOKIE	cookie1;
static META_USER_COOKIE	cookie2;

static int cbCount = 0;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

int PdlConversion(void)
{
	META_STATUS				metaStatus;
	int						temp;
	unsigned int			numOftestsFailed;
	META_XECM_DATA			xecm;
	char					controlPacket;
    char					tag[META_TAG_MAX];
	char					indexInfo[META_INDEX_INFO_MAX];
	CAMETA_REQUEST_PARAMS	reqParams;

	numOftestsFailed = CU_get_number_of_tests_failed();
	if(numOftestsFailed != 0)
	{
		CU_FAIL("PdlConversion - previous test has failed, aborting cunit!");
		metaStatus = META_FAILURE;
	}
	else
	{
		metaStatus = MetaSrvOpenSession(&sessionHandle1);
		metaStatus = MetaSrvOpenSession(&sessionHandle2);

		if (metaStatus == META_SUCCESS)
		{
			cookie1 = 1;
			metaStatus = MetaSrvRegControlFunctionNotify(sessionHandle1,
														 conversionCB,
														 cookie1);
			cookie2 = 2;
			metaStatus = MetaSrvRegControlFunctionNotify(sessionHandle2,
														 conversionCB,
														 cookie2);
		}

		if (metaStatus == META_SUCCESS)
		{
			controlPacket = '3';
			memset(tag, 0, META_TAG_MAX);
			memset(indexInfo, 0, META_INDEX_INFO_MAX);
			xecm.requestId = 1;
			xecm.ecmPid = 1;
			xecm.ecmPolarity = 1;
			xecm.controlPacketLength = 1;
			xecm.pControlPacket = &controlPacket;
			xecm.tagLength = META_TAG_MAX;
			memcpy(xecm.tag, tag, META_TAG_MAX);
			xecm.indexInfoLength = META_INDEX_INFO_MAX;
			memcpy(xecm.indexInfo, indexInfo, META_INDEX_INFO_MAX);
			
			metaStatus = MetaSrvControlFunction(sessionHandle1,
												META_REQ_CONVERT_CP,
												sizeof(xecm), /* size doesn't matter as long it is > 0 */
												&xecm,
												0, /* additionalDescriptorsLen */
												NULL); /* pAdditionalDescriptors */
			
			metaStatus = MetaSrvControlFunction(sessionHandle2,
												META_REQ_CONVERT_CP,
												sizeof(xecm), /* size doesn't matter as long it is > 0 */
												&xecm,
												0, /* additionalDescriptorsLen */
												NULL); /* pAdditionalDescriptors */
		}

		if (metaStatus == META_SUCCESS)
		{
			controlPacket = '3';
			memset(tag, 0, META_TAG_MAX);
			memset(indexInfo, 0, META_INDEX_INFO_MAX);
			reqParams.request_id = 1;
			reqParams.ecm_pid = 1;
			reqParams.ecm_polarity = 1;
			reqParams.control_packet_length = 1;
			reqParams.control_packet = &controlPacket;
			reqParams.tag_length = META_TAG_MAX;
			reqParams.tag = tag;
			reqParams.index_info_length = META_INDEX_INFO_MAX;
			reqParams.index_info = indexInfo;
			reqParams.request_status = CAMETA_OK;
			
			metaStatus = CAMETA_ExtendedControlFunction(sessionHandle1,
												CAMETA_RET_CONVERTED_CP,
												&reqParams,
												sizeof(reqParams),
												NULL, /* additional_desc */
												0); /* additional_desc_length */
			
			metaStatus = CAMETA_ExtendedControlFunction(sessionHandle2,
												CAMETA_RET_CONVERTED_CP,
												&reqParams,
												sizeof(reqParams),
												0, /* additional_desc */
												NULL); /* additional_desc_length */
		}

		if (metaStatus == META_SUCCESS)
		{
			while (cbCount < 2)
			{
				NDS_OS_Time_Delay(NDS_OS_Time_Tick_Per_Sec());
			}
			metaStatus = MetaSrvCloseSession(sessionHandle1);
			metaStatus = MetaSrvCloseSession(sessionHandle2);
		}
	}	
	
	if (metaStatus == META_SUCCESS)
	{
		return(1);
	}
	else
	{
		return(0);
	}
}

static void conversionCB  (
					META_SESSION			sessionHandle,
					META_STATUS				status,
					META_USER_COOKIE		cookie,
					META_REQUEST_TYPE		requestType,
					XULONG					requestParamsLen,
					void				   *pRequestParams,
					XULONG					additionalDescriptorsLen,
					XUCHAR				   *pAdditionalDescriptors)
{
	cbCount++;

	if ((sessionHandle == sessionHandle1) && (cookie == cookie1))
	{		
		META_PRINT_2(moduleDebug,
					 "conversionCB stub session1 %lu cookie1 %lu", sessionHandle, cookie);
	}
	else if ((sessionHandle == sessionHandle2) && (cookie == cookie2))
	{		
		META_PRINT_2(moduleDebug,
					 "conversionCB stub session2 %lu cookie2 %lu", sessionHandle, cookie);
	}
	else
	{
		META_PRINT_2(META_MESSAGE_ERROR,
					 "conversionCB stub session %lu cookie %lu", sessionHandle, cookie);
	}
}

