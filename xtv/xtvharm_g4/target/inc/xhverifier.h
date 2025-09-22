/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	Simplified CaService Interface

	Created by Shlomi Rosenberg Jul 2003
  ===========================================================================
  VSS file:    $Workfile: xhverifier.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 3/24/05 11:39a $

\*****************************************************************************/
#include "n3t008.h"
//#include "cahdiver.h"
#include "ndstypes.h"
//#include "ofs.h"
#ifndef _XHVERIFIER_H_
#define _XHVERIFIER_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* definitions for verifier */

typedef  char                 OCHAR;
typedef  unsigned char        OUCHAR;
typedef  unsigned char        OBYTE;
typedef  unsigned char        OUBYTE;
typedef  short                OSHORT;
typedef  unsigned short       OUSHORT;
typedef  long                 OLONG;
typedef  unsigned long        OULONG;
typedef  short           	  STATUS;        
typedef  unsigned char        OBOOLEAN;       
typedef  float                OFLOAT;
//typedef  CHAR                *STRING;
//typedef  void                 *DATA;        /* Undefined memory          */


/* Stream operations */
#ifndef H_N3T008
typedef enum {
   OP_PLAY_LIVE,
   OP_RECORD,
   OP_PLAY_BACK,
   OP_PREPARE_PLAY_LIVE,
   OP_PREPARE_RECORD,
   OP_PREPARE_PLAY_BACK
} STREAM_OPERATION;
#endif	/* H_N3T008 */

/* Actions */
typedef enum {
	XH_ADD,
	XH_ENABLE,
	XH_UPDATE
} XH_ACTION;


/* Stream type definisions for when adding a service component to the verifier */
#define CHANNEL_CONTAINES_VIDEO	0x80000000	/* bit 31 set: there is video on the channel */
#define CHANNEL_CONTAINES_AUDIO	0x40000000  /* bit 30 set: there is audio on the channel */
#define CHANNEL_CONTAINES_DATA	0x20000000  /* bit 29 set: there is data on the channel */
#define CHANNEL_CONTAINES_AUX	0x10000000  /* bit 28 set: there is data on the channel */
#define THIS_ES_IS_VIDEO		0x00000080  /* bit 7 set: this es is video */
#define THIS_ES_IS_AUDIO		0x00000040  /* bit 6 set: this es is audio */
#define THIS_ES_IS_DATA			0x00000020  /* bit 5 set: this es is data */
#define THIS_ES_IS_AUX 			0x00000010  /* bit 4 set: this es is data */

#define XH_VIDEO_ES_TYPE 	    (CHANNEL_CONTAINES_VIDEO + CHANNEL_CONTAINES_AUDIO + THIS_ES_IS_VIDEO)
#define XH_AUDIO_ES_TYPE 	    (CHANNEL_CONTAINES_VIDEO + CHANNEL_CONTAINES_AUDIO + THIS_ES_IS_AUDIO)
#define XH_VIDEO_ONLY_ES_TYPE 	(CHANNEL_CONTAINES_VIDEO + THIS_ES_IS_VIDEO)
#define XH_AUDIO_ONLY_ES_TYPE 	(CHANNEL_CONTAINES_AUDIO + THIS_ES_IS_AUDIO)

/* Definitions for internal use. */
#define XH_VIDEO_CHANNEL        1
#define XH_AUDIO_CHANNEL        2

void XHVerifierPrintVer(void);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
XH_STATUS XH_CaServiceInit(void); /*!<
	\Description:
  		Initialize the CA services.

  	\Parameters:
		None.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
XH_STATUS XH_CaServiceStart(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
); /*!<
	\Description:
  		Starting a CA program session.

  	\Parameters:
		action	   			: CA action (see XH_ACTION).
		operation 			: Stream operation (see STREAM_OPERATION).
		xConnection 		: xConnection to assign the program to.
		xhProgramDescriptor	: Program data.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
XH_STATUS XH_CaServiceStop(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
); /*!<
	\Description:
  		Stoping a CA program session.

  	\Parameters:
		action	   			: CA action (see XH_ACTION).
		operation 			: Stream operation (see STREAM_OPERATION).
		xConnection 		: xConnection assigned to the program.
		xhProgramDescriptor	: Program data.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_EmmsStart(
		unsigned long			xConnection,
		XUSHORT                 emmPid
); /*!<
	\Description:
  		Start EMM reception on an xConnection.

  	\Parameters:
		xConnection     : xConnection to recieve on.
		emmPid          : EMM pid.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XH_STATUS XH_EmmsStop(
		unsigned long			xConnection
); /*!<
	\Description:
  		Stop EMM reception on an xConnection.

  	\Parameters:
		xConnection     : xConnection to recieve on.

	\Returns:
 		XL_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
/*stubs for verifier functions to pass the compilation */
/********************* verifier stubs ********************************************/
#define PSTN_MODEM_DIAL_STRING_MAXSIZE 20

typedef struct _ofs_client_sgw_property
{
    OBOOLEAN do_sgw_processing;
}OFS_CLIENT_SGW_PROPERTY;

typedef struct ext_pstn_if_cfg
{
  OUBYTE remote_dial_num[PSTN_MODEM_DIAL_STRING_MAXSIZE];/* dialing number for the remote modem */
  OUBYTE retries;                /* number of retries when modem fails to connect */
  OUBYTE retry_delay;            /* delay between redial attempts (secs) */
  OUBYTE inactivity_timeout;     /* modem link inactivity timeout (secs) */
  OUSHORT     baudrate;          /* baud rate used on the serial link */
  OUSHORT ppp;//PPP_IF_CFG ppp;
}EXT_PSTN_IF_CFG;

typedef void (*OFSFNCLBK)(OULONG event,
                          void *payload,
                          OUBYTE payload_size);

typedef OULONG  OBJ_TAG;
typedef OULONG  OFS_OBJ_PROPERTY;

typedef enum _ofs_obj_property_type
{
    OFS_HTTP_HEADER_ENTRY = 0,
    OFS_HTTP_HEADER_FULL,
    OFS_HTTP_RESPONSE_HEADER_REQUIRED,
    OFS_OBJECT_TIMEOUT,
    OFS_OBJECT_EXTRA_INFO
}OFS_OBJ_PROPERTY_TYPE;

//typedef OUSHORT OFS_CLIENT_PROPERTY_TYPE;
typedef enum __little__
{
    OFS_CLIENT_PROPERTY_TYPE_SGW = 0
}OFS_CLIENT_PROPERTY_TYPE;

typedef struct _ofs_client_property
{    
	OFS_CLIENT_PROPERTY_TYPE type;
    union
    {
		OFS_CLIENT_SGW_PROPERTY sgw;
    }property;
}OFS_CLIENT_PROPERTY;

//typedef OUSHORT IP_IF_TYPE;
typedef enum ip_if_type_enum
{
  IP_IF_RS232    = 0,         /* NB. Values give order of preference */
  IP_IF_CABLE    = 1,         /*     So (for example) we use CABLE   */
  IP_IF_EXT_PSTN = 2,         /*     in preference to PSTN modem     */
  IP_IF_INT_PSTN = 3,         /*     Supported range 0..31           */  
  IP_IF_ETHERNET = 4
    /* Caution!! - When adding new types, The ip_if_priority_map_table &    
    ip_priority_if_map_table in IpIfaceInit() needs to be updated accordingly. */
}IP_IF_TYPE;

typedef struct ip_netwk_iface_struct
{
  IP_IF_TYPE ifType;
  union
  {
    OUSHORT cable;//CABLE_IF_CFG cable;
    OUSHORT  x_pstn;//EXT_PSTN_IF_CFG  x_pstn;
    OUSHORT  i_pstn;//INT_PSTN_IF_CFG  i_pstn;
    OUSHORT rs232;//RS232_IF_CFG rs232;
  }un_cfg;
}IP_NETWK_IFACE;

//typedef OUSHORT PROXY_SERVER;
typedef struct
{
  OUBYTE server_domain[64];//PROXY_SERVER_DOMAIN_STRING_MAXSIZE];
  OUSHORT port;
  OUSHORT secure_port;
}PROXY_SERVER;

NDS_STATUS OFSWrite (OBJ_TAG object_tag, void *buffer, OULONG *size);
NDS_STATUS OFSConfigServer(PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEvent);
NDS_STATUS OFSConfigUserAgent(const OUBYTE *user_agent, OFSFNCLBK OFSSendClientEvent);
NDS_STATUS OFSSetConnectionType(IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent);
NDS_STATUS OFSMakeConnection(OFSFNCLBK OFSSendClientEvent);
NDS_STATUS OFSCloseConnection(OFSFNCLBK OFSSendClientEvent);
//#ifndef IOFS_NEW_INTERFACE  /* if verifier is not using new iOFS interface */
NDS_STATUS OFSSetSecurityMode(OUBYTE *security_blob);
//#else
//NDS_STATUS OFSSetSecurityMode(OUBYTE *security_blob, OFSFNCLBK OFSSendClientEvent);
//#endif  /* end of if iOFS not defined */
NDS_STATUS OFSPost(const OUBYTE *object_name, OULONG data_size, const OUBYTE *p_data,
    OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv);
NDS_STATUS OFSPostEx( const OUBYTE *object_name,
                 OULONG data_size,
                 const OUBYTE *p_data,
                 OBJ_TAG object_tag,
                 OFSFNCLBK SendClientEv);

NDS_STATUS OFSCreateObjectTag(OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv);
NDS_STATUS OFSSetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
NDS_STATUS OFSGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
NDS_STATUS OFSSetClientProperty(OFS_CLIENT_PROPERTY *client_property, OFSFNCLBK SendClientEv);
NDS_STATUS OFSConfigReturnPath(IP_NETWK_IFACE *if_config, OFSFNCLBK OFSSendClientEvent);
NDS_STATUS OFSClose (OBJ_TAG object_tag);

NDS_STATUS X_SendApplicationEvent(X_APP_ID application, NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload);

//NDS_STATUS X_GetSTBProperties(OUBYTE *p_data, OULONG data_size);

/*===========================================================================*/
NDS_STATUS DX_OpenCaSession (
	NDS_ULONG	*session_handle,
	NDS_UBYTE	*config_descriptors,
	NDS_ULONG	config_descriptors_length
);
/*!<
	\Description:
  		Opens OTT ca session.

  	\in Parameters:
		     config_descriptors,
		     config_descriptors_length
	\out Parameters:
		     session_handle
	\Returns:
 		STATUS_OK if ok, other if error
\*===========================================================================*/
/*===========================================================================*/
NDS_STATUS DX_CloseCaSession (
	NDS_ULONG 	session_handle,
	NDS_UBYTE 	*additional_desc,
	NDS_ULONG 	additional_desc_len
);
/*!<
	\Description:
  		Close OTT ca session.

  	\in Parameters:
		     additional_desc,  		// future use
		     additional_desc_len,		// future use
		     session_handle
	\Returns:
 		STATUS_OK if ok, other if error
\*===========================================================================*/
/*===========================================================================*/
NDS_STATUS DX_SetControlData (
	NDS_ULONG 	session_handle,
	NDS_UBYTE	*control_data_blob,
	NDS_ULONG 	control_data_blob_len,
	NDS_UBYTE 	*additional_desc,
	NDS_ULONG 	additional_desc_len
);

/*!<
	\Description:
  		pass data blob to verifier in order to create ECM, only 1 can be called a time, overrides the previous call

  	\in Parameters:
		session_handle – A handle of previously opened session.
		control_data_blob – Pointer to an array of control data blob. The data type and data format is specified via additional_desc field.
		control_data_blob_len – Length of control_data_blob array.
		additional_desc – Pointer to an array of descriptors.
		additional_desc_len – Additional descriptors array length.

	\Returns:
 		STATUS_OK if ok, other if error
\*===========================================================================*/
NDS_STATUS DX_SetServiceComponentStatus(NDS_BYTE *application_identifier,
                                        int application_identifier_length,
                                        NDS_BYTE *stream_identifier,
                                        int stream_identifier_length,
                                        NDS_BYTE *operation_identifier,
                                        int operation_identifier_length,
                                        NDS_BYTE *component_status,
                                        int component_status_length);
/*===========================================================================*/
XH_STATUS XH_CaServiceStart_OTT(
		XH_ACTION				action,
		STREAM_OPERATION		operation,
		unsigned long			xConnection,
		XH_PROGRAM_DESCRIPTOR*	xhProgramDescriptor
);
/*===========================================================================*/
NDS_STATUS CallOpenCaSession_OTT(NDS_ULONG    *session_handle, NDS_UBYTE xConnection);
/*===========================================================================*/
NDS_STATUS CallCloseCaSession_OTT(NDS_ULONG   session_handle);
/*===========================================================================*/
/*			from shim_ip.h                 */
typedef enum _SHIM_PRIVATE_DATA_TYPE 
{
    SHIM_PRIVATE_DATA_TYPE_INVALID      = 0x0,     
    SHIM_PRIVATE_DATA_TYPE_PMT          = 0x1, /*Data type to identify whether data is PMT*/
    SHIM_PRIVATE_DATA_TYPE_ECM          = 0x2, /*Data type to identify whether data is ECM*/ 
    SHIM_PRIVATE_DATA_TYPE_LAST         = 0x4  /*identify this is the last Private Data type*/ 
} SHIM_PRIVATE_DATA_TYPE;
/* data structure to hold PMT to be raise to the client */
typedef struct _SHIM_PMT_INFO
{
    XI64                  packet_number;/*Packet number of the pmt packet sent to CORE*/
    unsigned int          actual_pmt_size;/*size of the pmt data sent*/
    char                  pmt[188];/*pmt data sent to core*/

} SHIM_PMT_INFO;

/* data structure to hold block of ecms to be raise to the client */
typedef struct _SHIM_ECM_INFO
{
    XI64                  packet_number;/*Packet number of the ecm packet sent to CORE*/      
    int                   num_packets;/*number of the packets sent*/
    unsigned int          actual_ecm_size; /*actual size of the ecm block below */
    char                  ecm_block[188*10];/*ecm data sent to CORE*/

} SHIM_ECM_INFO;
typedef struct _SHIM_PRIVATE_DATA
{
    SHIM_PRIVATE_DATA_TYPE  data_type;/*type of private data from MS that is passed to CORE*/
    union
    {
        SHIM_ECM_INFO  ecm_info;/*ecm data sent to CORE as it is from MS*/
        SHIM_PMT_INFO  pmt_info;/*pcm data sent to CORE as it is from MS*/  
    }payload;
}SHIM_PRIVATE_DATA;

NDS_STATUS CallSetControlData(SHIM_PRIVATE_DATA *p_private_data);
/*===========================================================================*/
void PrintXHVerifierVer(void);
/*===========================================================================*/

NDS_STATUS X_ServiceComponentInfo_for_DX_functions (NDS_ULONG x_connection, 
													NDS_ULONG data_destination_handle,
												    X_APP_ID app, 
													X_SERVICE_REF service,
												    NDS_ULONG stream_number, 
													NDS_ULONG stream_type,
												    STREAM_OPERATION operation,
												    STREAM_ACTION action,
												    X_ES_DESCRIPTOR *es_description);
/*===========================================================================*/
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* XTV_LITEH_H */

