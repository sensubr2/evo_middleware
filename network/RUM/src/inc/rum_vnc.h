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
*  File Name           		: rum_protocol.h
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Calls to support calls to underlying protocol. (VNC for now)
*
*
******************************************************************************/
#ifndef _INC_VNC_RUM_
#define _INC_VNC_RUM_

#include "rum_common.h"
#include "vnc_if.h"
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#include "upnp_mgr.h"
#endif

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define MAX_IPV6_ADDRESS_STRING_LENGTH (48)
#define MAX_INTERFACE_STRING_LENGTH (16)
#define PREFERRED_INTERFACE_NAME "wlan0"
#endif

typedef struct RUM_VNCClientSession_Tag
{
	uint16_t nb_session;
	VNC_IF_SessionID vncSession[RUM_MAX_ALLOWED_CLIENTS];
}RUM_VNCClientSession;

/******************************************************************************
 *  Function Name : RUM_VNCRegisterProtocolCallbacks
 *****************************************************************************/
 /*!
 *  \brief        : register callbacks for key action/ frame buff etc
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCRegisterProtocolCallbacks(void);


/******************************************************************************
 *  Function Name : RUM_VNCInitProtocolParameters
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCInitProtocolParameters read from cfg file and init port number , frame buf size
 *			  pixel format, authentication (currently all FB parameters are 0 since we dont expose FB)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCInitProtocolParameters(void);




/******************************************************************************
 *  Function Name : RUM_VNCHandleStart
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCHandleStart - starts the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCHandleStart(void);


/******************************************************************************
 *  Function Name : RUM_HandleVNCStop
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCHandleStop - stops the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCHandleStop(void);


/******************************************************************************
 *  Function Name : RUM_VNCSendFrameBufferUpdate
 *****************************************************************************/
 /*!
 *  \brief        : RUM_Protocol_SendFrameBufferUpdate - informs that FB update can be sent out on network
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCSendFrameBufferUpdate(void * event_payload, uint32_t payload_size);

/******************************************************************************
 *  Function Name : RUM_VNCGetScreenInfo
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCGetScreenInfo - gets graphics screen details from graphics layer.
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCGetScreenInfo(VNC_IF_ScreenInfo *scr_info);

/******************************************************************************
 *  Function Name : RUM_VNCUpdateFrameBufferParam
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCUpdateFrameBufferParam - informs that FB param has changed Qeury and send to VNC
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCUpdateFrameBufferParam(void);
/******************************************************************************
 *  Function Name : RUM_VNCUpdateDirtyRect
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCUpdateDirtyRect - updates dirty rectangles
 *			 Map whatever structure is given by graphics to whatever is expected by VNC and then send. 		
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCUpdateDirtyRect(void * event_payload, uint32_t payload_size);

/******************************************************************************
 *  Function Name : RUM_VNCTermProtocol
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCTermProtocol - terminates VNC.
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCTermProtocol(void);

/******************************************************************************
 *	Function Name : RUM_VNCSendBellMessage
 *****************************************************************************/
 /*!
 *	\brief		  : RUM_VNCSendBellMessage ,
 *				   
 *	\param[in]	  : void
 *
 *	\return 	  : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCSendBellMessage(VNC_IF_SessionID *rumVNCClientSessionID);

/******************************************************************************
 *	Function Name : RUM_VNC_SendServerCutMsg
 *****************************************************************************/
 /*!
 *	\brief		  : RUM_VNC_SendServerCutMsg 
 *				   
 *	\param[in]	  : void
 *
 *	\return 	  : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNC_SendServerCutMsg(char * rumVNCServerCutMsg);

/******************************************************************************
 *	Function Name : RUM_VNCGetSessionInfo
 *****************************************************************************/
 /*!
 *	\brief		  : RUM_VNCGetSessionInfo , gets session status of clients. No usecase for this yet,
 *				   
 *	\param[in]	  : void
 *
 *	\return 	  : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCGetSessionInfo(void);


#endif

