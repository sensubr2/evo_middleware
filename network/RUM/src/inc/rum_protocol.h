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
#ifndef _INC_PROTOCOL_RUM_
#define _INC_PROTOCOL_RUM_

#include "rum_common.h"

/*! \brief TO keep track of protocol being used. Currently
		VNC only...however giving option to expand in future*/
typedef enum RUM_Protocol_Tag
{
	RUM_PROTOCOL_UNDEF,  
  	RUM_PROTOCOL_VNC
} RUM_Protocol;

typedef enum RUM_Key_Type_Tag
{
	RUM_KEY_TYPE_UNDEF,  
  	RUM_KEY_TYPE_RAW,
  	RUM_KEY_TYPE_CDI_COOKED
} RUM_Key_Type;

typedef struct RUM_KeyEvents_t
{
	bool     isKeydown;  /* true (1) if key is pressed  */
	uint32_t key_value;  /* Key event received over VNC */ 
	RUM_Key_Type key_type;
}RUM_KeyEvents;

typedef RUM_STATUS (*RUMInitProtocol)(void);
typedef RUM_STATUS (*RUMRegisterProtocolCallbacks)(void);
typedef RUM_STATUS (*RUMStartProtocol)(void);
typedef RUM_STATUS (*RUMStopProtocol)(void);
typedef RUM_STATUS (*RUMSendFrameBufferUpdates)(void *payload, uint32_t size);
typedef RUM_STATUS (*RUMUpdateFrameBufferParam)(void);
typedef RUM_STATUS (*RUMUpdateDirtyRectangle)(void *payload, uint32_t size);
typedef RUM_STATUS (*RUMTermProtocol)(void);



typedef struct RUM_Protocol_functions_tag {
	RUMInitProtocol initProtocolFn;
	RUMRegisterProtocolCallbacks regProtocolCallback;
	RUMStartProtocol startProtocol;
	RUMStopProtocol  stopProtocol;
	RUMSendFrameBufferUpdates sendFBUpdate;
	RUMUpdateFrameBufferParam updateFBParam;
	RUMUpdateDirtyRectangle updateDirtyRect;
	RUMTermProtocol	termProtocol;
}RUM_Protocol_functions;
	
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
RUM_STATUS RUM_InitProtocol(void);
/******************************************************************************
 *  Function Name : RUM_SetProtocolFunctions
 *****************************************************************************/
 /*!
 *  \brief        : This function has to be implemented by the file pertaining to the
 *			 protocol being used. For ex: the callbacks to be registered
 *			for VNC may differ from XRT. So rum_vnc will have implementation of function to register necessary 
 *			callbacks and will have the callback implementation as well. Rum_protocol only knows that for each protocol 
 *			we need to call an init/ register callbacks/ start/ stop an does not bother about actual underlying protocol.
 *			So in this way, in case we change from VNC to say XRT we only need to change from rum_vnc to rum_xrt
 *			and have an implementation of this function in rum_xrt
 *
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_SetProtocolFunctions(RUM_Protocol_functions *pFunc);



/******************************************************************************
 *  Function Name : RUM_RegisterProtocolCallbacks
 *****************************************************************************/
 /*!
 *  \brief        : register callbacks for key action/ frame buff etc
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_RegisterProtocolCallbacks(void);

/******************************************************************************
 *  Function Name : RUM_InitProtocolParameters
 *****************************************************************************/
 /*!
 *  \brief        : RUM_InitProtocolParameters read from cfg file and init port number , frame buf size
 *			  pixel format, authentication (currently all FB parameters are 0 since we dont expose FB)
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_InitProtocolParameters(void);

/******************************************************************************
 *  Function Name : RUM_HandleStartProtocol
 *****************************************************************************/
 /*!
 *  \brief        : RUM_HandleStartProtocol - starts the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_HandleStartProtocol(void);

/******************************************************************************
 *  Function Name : RUM_HandleStopsProtocol
 *****************************************************************************/
 /*!
 *  \brief        : RUM_HandleStartProtocol - stops the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_HandleStopProtocol(void);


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

RUM_STATUS RUM_Protocol_SendFrameBufferUpdate(void * event_payload, uint32_t payload_size);

/******************************************************************************
 *  Function Name : RUM_GetScreenInfo
 *****************************************************************************/
 /*!
 *  \brief        : RUM_PROTOCOL_GetScreenInfo - 
 *			  get screen info from graphics by calling graphics API.
 * 			  FOR FUTURE USE ONLY
 *  \param[in]    : void *
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_GetScreenInfo(void * gData);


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

RUM_STATUS RUM_FrameBufferUpdateRequest(uint32_t request_id, void *payload);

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
RUM_STATUS RUM_Protocol_UpdateFrameBufferParam(void);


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

RUM_STATUS RUM_Protocol_UpdateDirtyRect(void * event_payload, uint32_t payload_size);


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
RUM_STATUS RUM_TermProtocol(void);


#endif 

