// #define	_GROUP_ID_      XDEBUG_G_HARM
// #define	_FILE_NAME_     "corestubs.c"
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include <stdio.h> 
#include <stdint.h>
#include "osw_iface.h"
#include "osw_ether.h"
#include "lowleveltests.h"
#include "devmgr.h" 
XDEBUG_DEFINE_FILE(__FILE__, LLT)
#ifdef XTVSER_FEATURE_XADS
/* all this is needed to catch demux capabilities*/
	#include "type.h"
	#include "hditype.h"
	#include "hdidemux.h"
#ifndef DSS_PLATFORM
#include "shim_dynamic.h"
#endif //! DSS_PLATFORM
#else // ! XTVSER_FEATURE_XADS
/* NDS Core arcitecture specific definisions */ 
typedef XULONG HDI_STATUS;
typedef XULONG DEVICE_NO;
typedef unsigned long  int  ULONG;
typedef unsigned char  UBYTE;
typedef unsigned short int  USHORT; 
 typedef enum mw_services_component_id
{
    MW_SERVICES_NONE = 0,
    MW_SERVICES_FLM,
    MW_SERVICES_NW_WRAPPER,
    MW_SERVICES_RTSP,
    MW_SERVICES_NAV,
    MW_SERVICES_PARAMBAG
}MW_SERVICES_COMPONENT_ID;

/* return status from diagnostic handler */
typedef enum
{
  NOT_HANDLED
}DIAG_HANDLER_STATUS;


/*! \brief   Types of diagnostic info that can be requested */
/* New enum values should be added at the end */
typedef enum
{
   DIAGNOSTC_NONE
   /* New enum values should be added here */
}DIAGNOSTIC_TYPE;

typedef union
{
 UBYTE               padding[64];  
}DIAGNOSTIC_PARAMETER;

typedef enum producer_dev_type
{
    PDT_UNSPECIFIED    = 0,
    PDT_SATFRONTEND    = 1,
    PDT_CABLEFRONTEND  = 2,
    PDT_DTTVFRONTEND   = 3,
    PDT_FILE           = 4,
    PDT_MEMORYFRONTEND = 5,
    PDT_IPFRONTEND     = 6
} PRODUCER_DEV_TYPE;

typedef enum {
               PRODUCER_DEV_SUB_TYPE_UNAVAILABLE = 0,
               PRODUCER_DEV_SUB_TYPE_TS = 1,                      /* TS sub type producer */
               PRODUCER_DEV_SUB_TYPE_NONTS = 2,               /* Non - TS sub type producer */
               PRODUCER_DEV_SUB_TYPE_ABR = 3,                     /* ABR sub type producer */
               PRODUCER_DEV_SUB_TYPE_IP_LIVE = 4,      /* IP_Streaming sub type producer */
               PRODUCER_DEV_SUB_TYPE_IPSTREAMING = 4,      /* IP_Streaming sub type producer */
               PRODUCER_DEV_SUB_TYPE_IP_VOD = 5,           /*  IP VOD sub type producer */
               PRODUCER_DEV_SUB_TYPE_IP_UDP_VOD = 5,              /*  IP VOD sub type producer */
	       PRODUCER_DEV_SUB_TYPE_MSS_VOD = 7                 /* MS Smooth Streaming sub type producer */	
} PRODUCER_DEV_SUB_TYPE;

typedef enum consumer_dev_type
{
	CDT_UNSPECIFIED = 0,
	CDT_DECODER,
	CDT_FILE
} CONSUMER_DEV_TYPE;

typedef struct packet_transfer_params
{
    UBYTE  *write_p;
    USHORT main_transfer_size;
    UBYTE  *buffer_start_p;
    USHORT additional_transfer_size;
} PACKET_TRANSFER_PARAMS;

// PRODUCER_DEV_TYPE tuner_live_record; 
// #if defined SAT_FRONTEND_SUPPORTED
// tuner_live_record=PDT_SATFRONTEND;
// #endif


#define OK     0
#define NOT_OK 1


/* prototype for diagnostic handler */
typedef DIAG_HANDLER_STATUS (*DIAG_HANDLER_FN)(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter);

/* Modules call this function to register a function to handle diagnostic requests. */
void SVM_RegisterDiagnosticHandler(DIAG_HANDLER_FN diag_handler_fn);

void CoreDebug(const char *msg_str, ...);
OSW_STATUS CORENotifyNetworkDeviceStatus(OSW_NETWORK_DEVICE_STATUS *oswStatus);
void CoreDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);
void MWServicesDebug(MW_SERVICES_COMPONENT_ID mw_local_comp_id, const char* file_name, long line, const char * fun_name, const char *msg, ...);
void SendRs232Info(UBYTE *debug_str);
HDI_STATUS CORERequestRS232RxDataBuffer (UBYTE length,PACKET_TRANSFER_PARAMS *buffer_params_p);
HDI_STATUS CORERS232RxDataTransferred (USHORT num_bytes_transferred);
HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
HDI_STATUS CORESetMemoryFrontEndsXt(UBYTE num_devices);
HDI_STATUS CORESetTimeCode(ULONG time_code);
HDI_STATUS CORESetNumNvramBytesXt(ULONG nvram_size);
/* CORE Types end ****************************/
#ifndef DSS_PLATFORM
/*===========================================================================*/
/* //gberkman
HDI_STATUS COREResolveXconnectionXt(XCONNECTION 		xCon,
									DEVICE_NO			*demux_dev,
									PRODUCER_DEV_TYPE	*prod_dev_type,
									DEVICE_NO			*prod_dev,
									CONSUMER_DEV_TYPE	*cons_dev_type,
									DEVICE_NO			*cons_dev )
{
#ifdef WIN32    
    DUMMY_USE(((void *)xCon,
               demux_dev,
               prod_dev_type,
               prod_dev,
               cons_dev_type,
               cons_dev)); 
#endif

    return 0;
}
*/ //gberkman
#endif
#endif //XTVSER_FEATURE_XADS

#ifdef DSS_PLATFORM
HDI_STATUS CORESetStillPlaneCapabilities(DEVICE_NO decoder,
										 void *still_format)
{
	/* Not implemented - for now only a stub to allow linking with drivers */
	return(X_OK);
}

HDI_STATUS CORESetDemuxCapabilitiesXt (DEVICE_NO device_no, DEMUX_CAPABILITY *capabilties)
{ 

#ifdef XTVSER_FEATURE_XADS 
    XDEBUG_DEFINE_FUNC(CORESetDemuxCapabilitiesXt)
	extern unsigned int XADSDemux;
 if (device_no != 0 && (capabilties->capability & DMC_HDPLAYBACK))
 {
  XDEBUG_MILESTONE_1(0u, "using demux %d for XADS",device_no);
  //XTV_Harm_trace("using demux %d for XADS\n", device_no);//gidon   llt xdebug  
#ifdef DSS_PLATFORM
  XADSDemux = device_no;
#else
  XADSDemux = PLAY_IN_LIVE_DEMUX;
#endif
 }
#endif
 return OK;
}
#endif //DSS_PLATFORM

#ifdef XTVSER_FEATURE_XADS
#ifndef DSS_PLATFORM
HDI_STATUS CORESetVideoCapabilitiesXt(DEVICE_NO device_no, VIDEO_CAPABILITY *pcap){return OK;}
HDI_STATUS CORESetAudioCapabilitiesXt(DEVICE_NO device_no, AUDIO_CAPABILITY *pcap){return OK;}
#endif //DSS_PLATFORM
#endif //XTVSER_FEATURE_XADS

void CoreDebug(const char *msg_str, ...)
 {
  XDEBUG_DEFINE_FUNC(CoreDebug)
  XDEBUG_MILESTONE_1(0u, "%s",msg_str);
  //printf(msg_str); gidon xdebug llt
 }

OSW_STATUS CORENotifyNetworkDeviceStatus(OSW_NETWORK_DEVICE_STATUS *oswStatus)
{   
    XDEBUG_DEFINE_FUNC(CORENotifyNetworkDeviceStatus)
	XDEBUG_MILESTONE_2(0u, "the interface  %s  status  is %d (0=detected 1=not detected)",(*oswStatus).interfaceName,(*oswStatus).carrierStatus);
    //printf("the interface  %s  status  is %d (0=detected 1=not detected)",(*oswStatus).interfaceName,(*oswStatus).carrierStatus);//gidon xdebug llt
	return OSW_OK;
}
void CoreDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{
  XDEBUG_DEFINE_FUNC(CoreDebugLog)
  XDEBUG_MILESTONE_5(0u, "core debug log : Severity %lu, File Name %s, Line %ld, Function %s, Message %s",severity,szFilename,nLine,fun_name,msg);
  //printf("core debug log : Severity %lu, File Name %s, Line %ld, Function %s, Message %s \n",severity,szFilename,nLine,fun_name,msg);//gidon xdebug llt
}
void MWServicesDebug(MW_SERVICES_COMPONENT_ID mw_local_comp_id, const char* file_name, long line, const char * fun_name, const char *msg, ...)
{
  XDEBUG_DEFINE_FUNC(MWServicesDebug)
  XDEBUG_MILESTONE_4(0u, "MWServicesDebug FLM : File Name %s, Line %ld, Function %s, Message %s",file_name,line,fun_name,msg);
 //printf("MWServicesDebug FLM : File Name %s, Line %ld, Function %s, Message %s \n",file_name,line,fun_name,msg);//gidon xdebug llt
}
void SendRs232Info(UBYTE *debug_str)
{
 XDEBUG_DEFINE_FUNC(SendRs232Info)
 XDEBUG_MILESTONE_1(0u, "SendRs232Info OFS : %s",debug_str);
 //printf("SendRs232Info OFS : %s",debug_str);
}
HDI_STATUS CORERequestRS232RxDataBuffer (UBYTE length,
                                                PACKET_TRANSFER_PARAMS *buffer_params_p)
{
return OK;
}			

HDI_STATUS CORERS232RxDataTransferred (USHORT num_bytes_transferred)
{
return OK;
} 

// #ifdef LLT_NON_TS

// #define SHIM_ISO_639_2B_LANG_SIZE (4)
// #define SHIM_MAX_USER_CONTENT_COMPONENTS_IN_FILE (20)

// /* define the MAX ECM and PMT size */
// #define SHIM_MAX_ECM_SIZE (188  * 10)
// #define SHIM_MAX_PMT_SIZE 1024




// typedef enum _SHIM_COMPONENT_TYPE
// {
    // SHIM_COMPONENT_TYPE_INVALID =	0, /*!< @brief invalid value (don't use it)*/
    
    // SHIM_COMPONENT_VIDEO, 	   /*!< @brief video component of stream */
    // SHIM_COMPONENT_AUDIO,		   /*!< @brief audio component of stream */
    // SHIM_COMPONENT_SUBTITLES,        /*!< @brief subtitles component of stream */

    // SHIM_COMPONENT_TYPE_LAST 	   /*!< @brief Last value (don't use it)*/
// } SHIM_COMPONENT_TYPE;

// typedef struct _SHIM_USER_CONTENT_COMPONENT_DESCRIPTION
// {
    // int                           				 stream_id;                               /* stream id */
    // SHIM_COMPONENT_TYPE             component_type;                    /* video, audio or subtitles */
    // int    								 encoding;                           /* encoding format */
    // char                                            language[SHIM_ISO_639_2B_LANG_SIZE];   /* language where applicable */
// } SHIM_USER_CONTENT_COMPONENT_DESCRIPTION;

// typedef struct _SHIM_USER_CONTENT_COMPONENTS
// {
    // int                                   num_components; /* number of components */
    // SHIM_USER_CONTENT_COMPONENT_DESCRIPTION components[SHIM_MAX_USER_CONTENT_COMPONENTS_IN_FILE];
// } SHIM_USER_CONTENT_COMPONENTS;

// /* used to describe the type of data in a MS_PRIVATE_DATA instance */
// typedef enum _SHIM_PRIVATE_DATA_TYPE 
// {
    // SHIM_PRIVATE_DATA_TYPE_INVALID      = 0x0,     
    // SHIM_PRIVATE_DATA_TYPE_PMT          = 0x1, /*Data type to identify whether data is PMT*/
    // SHIM_PRIVATE_DATA_TYPE_ECM          = 0x2, /*Data type to identify whether data is ECM*/
    // SHIM_PRIVATE_DATA_TYPE_USER_CONTENT   = 0x04, 
    // SHIM_PRIVATE_DATA_TYPE_LAST         = 0x8  /*identify this is the last Private Data type*/     
// } SHIM_PRIVATE_DATA_TYPE;

// /* data structure to hold PMT to be raise to the client */
// typedef struct _SHIM_PMT_INFO
// {
    // XI64                  packet_number;/*Packet number of the pmt packet sent to CORE*/
    // unsigned int          actual_pmt_size;/*size of the pmt data sent*/
    // char                  pmt[SHIM_MAX_PMT_SIZE];/*pmt data sent to core*/

// } SHIM_PMT_INFO;

// /* data structure to hold block of ecms to be raise to the client */
// typedef struct _SHIM_ECM_INFO
// {
    // XI64                  packet_number;/*Packet number of the ecm packet sent to CORE*/      
    // int                   num_packets;/*number of the packets sent*/
    // unsigned int          actual_ecm_size; /*actual size of the ecm block below */
    // char                  ecm_block[SHIM_MAX_ECM_SIZE];/*ecm data sent to CORE*/

// } SHIM_ECM_INFO;

// /* data structure to be used by the MSNFY_PrivateDataEx prototype */
// typedef struct _SHIM_PRIVATE_DATA
// {
    // SHIM_PRIVATE_DATA_TYPE  data_type;/*type of private data from MS that is passed to CORE*/
    // union
    // {
        // SHIM_ECM_INFO  ecm_info;/*ecm data sent to CORE as it is from MS*/
        // SHIM_PMT_INFO  pmt_info;/*pcm data sent to CORE as it is from MS*/  
	   // SHIM_USER_CONTENT_COMPONENTS comp_info;/*user component sent to CORE as send by MS*/	  
    // }payload;
// }SHIM_PRIVATE_DATA;



HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type)
{
     XDEBUG_DEFINE_FUNC(COREGetProducerDevInfo)
     
	 LLT_CONNECTION_TYPE xconn_type;

     if (DEVMGR_GetLLTConnectionType(xconn, &xconn_type)!=X_OK )
	 {
	    XDEBUG_MILESTONE_1(0u, "COREGetProducerDevInfo for xCon=%lu Failed!",xconn);
		//printf("COREGetProducerDevInfo for xCon=%lu Failed!\n",xconn);
		return (HDI_STATUS)X_ERROR;
	 }

     switch (xconn_type) 
	 {
       case LLT_CONNECTION_TYPE_STREAMING: /* Media Share */
           *prod_dev_type=PDT_MEMORYFRONTEND;
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_TS;
           break;
       case  LLT_CONNECTION_TYPE_PLAYBACK:
	   case  LLT_CONNECTION_TYPE_DTT_PLAYBACK:
           *prod_dev_type=PDT_FILE;
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
            break;
			   case  LLT_CONNECTION_TYPE_RECORD:
	           #if defined SAT_FRONTEND_SUPPORTED

           *prod_dev_type=PDT_SATFRONTEND;
		   #else
		   *prod_dev_type=PDT_CABLEFRONTEND;
		   #endif
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
               break;
			   
       case LLT_CONNECTION_TYPE_NON_TS:
           *prod_dev_type=PDT_MEMORYFRONTEND;
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_NONTS;
           break;
       case LLT_CONNECTION_TYPE_OTT:
           *prod_dev_type=PDT_MEMORYFRONTEND;
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_ABR;
           break;

           case LLT_CONNECTION_TYPE_UDP_MULTICAST_STREAMING:
       
           *prod_dev_type=PDT_MEMORYFRONTEND;
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_IP_LIVE;
           break;
		   
		case LLT_CONNECTION_TYPE_DTT:
		case LLT_CONNECTION_TYPE_DTT_RECORD:
			*prod_dev_type = PDT_DTTVFRONTEND;
			*prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
		 break;
		 
		 case LLT_CONNECTION_TYPE_LIVE:
                 case LLT_CONNECTION_TYPE_LIVE_USING_VG_SESSION:
           #if defined SAT_FRONTEND_SUPPORTED

           *prod_dev_type=PDT_SATFRONTEND;
		   #else
		   *prod_dev_type=PDT_CABLEFRONTEND;
		   #endif
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
           break;
           case LLT_CONNECTION_TYPE_OTT_DRM:
       
           *prod_dev_type=PDT_MEMORYFRONTEND;
           *prod_sub_type=PRODUCER_DEV_SUB_TYPE_ABR;
            break;

	   case LLT_CONNECTION_TYPE_SMOOTH_STREAMING_VOD:
		*prod_dev_type=PDT_MEMORYFRONTEND;
		*prod_sub_type=PRODUCER_DEV_SUB_TYPE_MSS_VOD;
		break;
		  default: 
			return (HDI_STATUS)X_ERROR;
		  
		    
     }
     return OK;

}
					
HDI_STATUS CORESetMemoryFrontEndsXt(UBYTE num_devices)
{
 return OK;
}
 /*HDI_STATUS CORETransferPrivateData(XCONNECTION xconnection, 
                                  SHIM_PRIVATE_DATA * p_private_data )
								  {
								  return OK;
								  }
*/								  

//#endif
HDI_STATUS CORESetTimeCode(ULONG time_code)
{
 return OK;
}
HDI_STATUS CORESetNumNvramBytesXt(ULONG nvram_size) 
{
 return OK;
}

void SVM_RegisterDiagnosticHandler(DIAG_HANDLER_FN diag_handler_fn)
{
 return;
}

