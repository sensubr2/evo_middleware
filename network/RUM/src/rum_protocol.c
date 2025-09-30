/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_protocol.c
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Calls to support calls to underlying protocol. (VNC for now)
*
*
******************************************************************************/
#include "rum_protocol.h"
#include "rum_fifo.h"
#include "rum_config.h"


static RUM_Protocol_functions protocol_functions;


/******************************************************************************
 *  Function Name : RUM_InitProtocol
 *****************************************************************************/
 /*!
 *  \brief        : Called from RUM_Init to intialize the protcol, set callbacks etc. It will first invoke
 *			  RUM_SetProtocolFunctions to get the functions to be called for each action like start/stop..
 *			 
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_InitProtocol(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_InitProtocol"));
	ret_status = RUM_SetProtocolFunctions(&protocol_functions);
	if (ret_status != RUM_PROTOCOL_STATUS_OK)
	{
		RUM_DIAG_LOG_ERROR(("RUM_SetProtocolFunctions fails"));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
	else if (RUM_PROTOCOL_STATUS_OK != (ret_status = RUM_InitProtocolParameters()))
	{
		RUM_DIAG_LOG_ERROR(("RUM_InitProtocolParameters fails"));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;		
	}	
	else if (RUM_PROTOCOL_STATUS_OK != (ret_status = RUM_RegisterProtocolCallbacks()))
	{
		RUM_DIAG_LOG_ERROR(("RUM_RegisterProtocolCallbacks fails"));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;		
	}
	else
	{
		RUM_DIAG_LOG_INFO(("RUM Protocol init successful"));
		ret_status = RUM_PROTOCOL_STATUS_OK;		
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_TermProtocol
 *****************************************************************************/
 /*!
 *  \brief        : Called from RUM_Init to terminate the protocol
 *			 
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_TermProtocol(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_TermProtocol"));
	
	ret_status = protocol_functions.termProtocol();
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}


/******************************************************************************
 *  Function Name : RUM_RegisterProtocolCallbacks
 *****************************************************************************/
 /*!
 *  \brief        : register callbacks for key action/ frame buff etc
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_RegisterProtocolCallbacks(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_RegisterProtocolCallbacks"));
	
	ret_status = protocol_functions.regProtocolCallback();
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}


/******************************************************************************
 *  Function Name : RUM_InitProtocolParameters
 *****************************************************************************/
 /*!
 *  \brief        : RUM_InitProtocolParameters 
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_InitProtocolParameters(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_InitProtocolParameters"));
	ret_status = protocol_functions.initProtocolFn();
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;

}

/******************************************************************************
 *  Function Name : RUM_HandleStartProtocol
 *****************************************************************************/
 /*!
 *  \brief        : RUM_HandleStartProtocol - starts the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_HandleStartProtocol(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_HandleStartProtocol"));
	ret_status = protocol_functions.startProtocol();
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;

}

/******************************************************************************
 *  Function Name : RUM_HandleStopProtocol
 *****************************************************************************/
 /*!
 *  \brief        : RUM_HandleStartProtocol - stops the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_HandleStopProtocol(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_HandleStopProtocol"));
	ret_status = protocol_functions.stopProtocol();
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;


}

/******************************************************************************
 *  Function Name : RUM_Protocol_SendFrameBufferUpdate
 *****************************************************************************/
 /*!
 *  \brief        : RUM_Protocol_SendFrameBufferUpdate - informs that FB update can be sent out on network
 *  \param[in]    : event_payload
 *  \param[in]    : payload_size
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_Protocol_SendFrameBufferUpdate(void * event_payload, uint32_t payload_size)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_Protocol_SendFrameBufferUpdate"));
	ret_status = protocol_functions.sendFBUpdate(event_payload,payload_size);
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_Protocol_UpdateFrameBufferParam
 *****************************************************************************/
 /*!
 *  \brief        : RUM_Protocol_UpdateFrameBufferParam - informs that FB param have changed, 
 *			 so query for new data and update to client
 *  \param[in]    : 
 *  \param[in]    : 
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_Protocol_UpdateFrameBufferParam(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_Protocol_SendFrameBufferUpdate"));
	ret_status = protocol_functions.updateFBParam();
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_Protocol_UpdateDirtyRect
 *****************************************************************************/
 /*!
 *  \brief        : RUM_Protocol_UpdateDirtyRect - informs of dirty rectangle, so VNc can update itself.
 *  \param[in]    : event_payload recangle details which will be interpreted in protocol specific file
 *  \param[in]    : payload_size
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_Protocol_UpdateDirtyRect(void * event_payload, uint32_t payload_size)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_Protocol_UpdateDirtyRect"));
	ret_status = protocol_functions.updateDirtyRect(event_payload,payload_size);
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}


RUM_STATUS RUM_GetScreenInfo(void * gData)
{
	RUM_DIAG_LOG_FN_ENTRY("RUM_GetScreenInfo");

	/*FUTURE :: CALL GRAPHICS API TO GET SCREEN INFO DETAILS LIKE PIXEL TYPE/ FORMAT ETC.
	CURRETNLY WE DO NOT KNOW THE FORMAT IN WHICH GRAPHICS DATA WILL BE AVAIALBLE.
	THIS WILL BE A DIRECT CALL.
	*/
	gData = gData; /*To keep PCLint happy!!*/
	RUM_DIAG_LOG_FN_EXIT((RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED));
	return RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED;
}

/******************************************************************************
 *  Function Name : RUM_FrameBufferUpdateRequest
 *****************************************************************************/
 /*!
 *  \brief        : RUM_Protocol_SendFrameBufferUpdate - informs that FB update can be sent out on network
 *  \param[in]    : request_id
 *  \param[in]    : payload (To be maped to data as expected by graphics if required , by rum_vnc.
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_FrameBufferUpdateRequest(uint32_t request_id, void *payload)
{

	RUM_DIAG_LOG_FN_ENTRY(("RUM_FrameBufferUpdateRequest"));
	RUM_DIAG_LOG_INFO(("FUTURE::TODO POST EVENT TO GRAPHICS REQUESTING IT TO DO A FB UPDATE"));
	RUM_DIAG_LOG_INFO(("FUTURE::TODO GRAPHICS to SEND BACK DETAILS ALONG WITH REQUEST ID"));
	request_id = request_id;/*To keep PCLint happy!!*/
	payload = payload;/*To keep PCLint happy!!*/
	RUM_DIAG_LOG_FN_EXIT((RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED));
	return RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED;
}
