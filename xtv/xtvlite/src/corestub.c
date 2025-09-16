#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdidrive.h"
#include "hdidemux.h"
#include "hdifront.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "ucos.h"
//#include  "nwapi.h"
#include "ms.h"
#include "ndstypes.h"
#include "shimmessageparser.h"
#include "hdishim_demux.h"
#include "xporting.h"
#include "shim_ip.h"
#include <stdarg.h>
#include <stdio.h>

/************************************************************************************

 Added Stub functioanlity for CORESetDemuxGroupCapabilities 
 Added Stub functioanlity for CORESetRfFrontendCapabilities

*************************************************************************************/

#if defined MS_CUNIT_CLIENT
#include "ms_test.h"
#endif
#define VIDEO_DECODING_STATE_CHANGED    0x01
#define HDI_EV_OFFSET   		0x80000000UL
#define HDI_EV_FILE_ERROR_XT    (HDI_EV_OFFSET + 0x0024)
#define HDI_EV_VIDEO_STATUS_CHANGED_XT       (HDI_EV_OFFSET + 0x000B)

XDEBUG_DEFINE_FILE(__FILE__,LLT);

typedef struct
{
	XCONNECTION xconnection;
    VIDEO_STATUS video_state;
    USHORT       change_mask;
} HDI_PL_VIDEO_STATUS_CHANGED_XT;
static int PMT_called=0;
//extern NDS_ULONG   global_session_handle;
extern int got_ott_drm_pmt;
typedef enum nw_status{
    NWS_OK = 0x00,
    NWS_NOT_OK,
    NWS_PARAMETER_ERROR,
    NWS_OVERFLOW
}NW_STATUS;

#define NW_IFACE_NAMESIZE           (6) /* Maximum interface name size */
typedef char NW_IFACE_NAME[NW_IFACE_NAMESIZE];
typedef    unsigned int         NW_UINT32_T;    /*unsigned 32 bit integer */
typedef    unsigned char        NW_UINT8_T;     /*unsigned 8 bit integer */

typedef struct
{
    NW_UINT32_T addressType;
    union
    {
        NW_UINT8_T ethernet[6];
    } address;
} NW_HW_ADDR;

typedef enum
{
  OSW_OK=0,
  OSW_NOT_OK,
  OSW_PARAMETER_ERROR,
} OSW_STATUS;

typedef enum _wifi_event
{
  OSW_PNP_USB_WIFI_SCAN_COMPLETED = (0x00000001U), /*A scan for access points has completed*/
  OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED = (0x00000002U), /*A connection to an access point has been established*/
  OSW_PNP_USB_WIFI_CONNECTION_DROPPED = (0x00000004U), /*A connection to an access point has been dropped*/
  OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL = (0x00000010U), /*A WPS registration is successful*/
  OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED = (0x00000020U),/*A Push Button WPS registration failed because multiple Push Button sessions detected*/
  OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED = (0x00000040U),/*A WPS registration failed*/
  OSW_PNP_USB_WIFI_WPS_INVALID_PIN = (0x00000080U), /*A WPS registration failed because of invalid PIN*/

  OSW_PNP_USB_WIFI_AP_STA_ASSOCIATED = (0x00000100U), /* A managed STA has associated with the AP. */
  OSW_PNP_USB_WIFI_AP_STA_DISASSOCIATED = (0x00000200U), /* A managed STA has disassociated with the AP. */
} OSW_PNP_USB_WIFI_DEV_EVENT;

HDI_STATUS CORESetPlaySpeedLimitsXt (LONG minspeed, LONG maxspeed,
    ULONG step_granularity);
#ifndef XTVSER_FEATURE_XADS
HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData);
#endif
HDI_STATUS CORESetNumNvramBytes ( USHORT num_nvram_bytes);
HDI_STATUS CORESetOSDCapability (BOOLEAN OSD_625_line, COLOUR_DEPTH supported_colours);
void HDSurface_attach(void);
HDI_STATUS COREFreeSectionBuffer(TAG section);
HDI_STATUS CORESetSupportedIRUnits (UBYTE num_supported_ir);
HDI_STATUS CORERequestModemRxDataBuffer (UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p);
HDI_STATUS COREModemRxDataTransferred (USHORT num_bytes_transferred);
NW_STATUS NWGetPhysicalMediaStatus(const NW_IFACE_NAME iface_name,NW_UINT32_T * const carrier);
int get_PMT_called(void);
void set_PMT_called(int val);
HDI_STATUS CORESetAVDecodersXt (DEVICE_NO av_decoders);
HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no, DECODER_CAPABILITY *capabilities);
HDI_STATUS COREGetSectionBuffer(USHORT section_size, UBYTE **section_data, TAG *section);
OSW_STATUS CORENotifyWifiEvent(
                            OSW_PNP_USB_WIFI_DEV_EVENT wifi_event, 
                            UBYTE device_no);
/*
typedef struct _HDI_PL_FILE_ERROR_XT
{
	XCONNECTION xconnection;
    FILE_STATUS error;
}HDI_PL_FILE_ERROR_XT;
*/
// typedef enum 
// {
    // VIDEO_RUNNING  = 0,
    // VIDEO_STOPPED  = 1,
    // VIDEO_ERROR    = 2,
    // VIDEO_DESCRAMBLE_FAILED=3
// } VIDEO_STATE;

// typedef struct 
// {
    // VIDEO_STATE   state;
    // USHORT        horz_size;
    // USHORT        vert_size;
    // ASPECT_RATIOS pel_aspect_ratio;
    // FRAME_RATES   frame_rate;
    // BOOLEAN       line_std_allowed;
// } VIDEO_STATUS;


void XTV_Harm_trace(const char *format,...);

HDI_STATUS COREVideoFrameTick (void)
{
    return OK;
}

HDI_STATUS CORESetPlaySpeedLimitsXt (LONG minspeed, LONG maxspeed,
    ULONG step_granularity)
{
    return OK;
}

HDI_STATUS CORESetAVDecodersXt (DEVICE_NO av_decoders)
{
    return OK;
}

HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no, DECODER_CAPABILITY *capabilities)
{
    return OK;
}

HDI_STATUS CORESetDecoderOutputXt (DEVICE_NO decoder,
										  DECODER_OUTPUT_CAPABILITY *capability)
{
    return OK;
}

HDI_STATUS  CORERequestVideoUserDataTransferXt (DEVICE_NO               Decoder,
                                                VIDEO_USER_DATA         Data_Field,
                                                USHORT                  Extn_Len,
                                                USHORT                  User_len,
                                                VIDEO_USER_DATA_BUFFER* BufParmPtr)
{
   return  FEATURE_NOT_IMPLEMENTED;
}
HDI_STATUS  COREVideoUserDataTransferredXt (DEVICE_NO        Decoder,
                                            VIDEO_USER_DATA  Data_Field)
{
   return  FEATURE_NOT_IMPLEMENTED;
}

OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
	XDEBUG_DEFINE_FUNC(OSQPostToCore);
	EOF_BOF_MESSAGE aMessage;
	aMessage.fileStatus = 0;
	aMessage.xconnection = 0;

	//int iii = 0 ;

	switch (event)
	{
		case HDI_EV_FILE_ERROR_XT:
     
		aMessage.xconnection = ((HDI_PL_FILE_ERROR_XT*)payload)->xconnection;
  	    aMessage.fileStatus =( (LLT_FILE_STATUS)(((HDI_PL_FILE_ERROR_XT*)payload)->error));
		XDEBUG_MILESTONE_2(0u,"OSQPostToCore Got a new message from shim xconnection: %lu fileStatus: %d",aMessage.xconnection,aMessage.fileStatus);
	//	printf("Got a new message from shim: xconnection = %d , fileStatus = %d \n", aMessage.xconnection, aMessage.fileStatus);
	//	printf("aMessage.fileStatus = %d \n", aMessage.fileStatus);
	
	    #if defined MS_CUNIT_CLIENT
	    
		HDI_PL_FILE_ERROR_XT *eof_pld;
		eof_pld = payload;
	    
	    if (eof_pld->error == FILE_EOF)
	    {
		MS_TEST_NotifyEOF((MS_TEST_SESSION)eof_pld->xconnection, XTRUE);
	    }
	    else if (eof_pld->error == FILE_START_OF_FILE)
	    {
		MS_TEST_NotifyEOF((MS_TEST_SESSION)eof_pld->xconnection, XFALSE);
	    }
		
		#else
		X_NDS_OS_Send_MessageEx(ShimMessageParserHandle,(void *)&aMessage,sizeof( EOF_BOF_MESSAGE));
		
		#endif
		break;
		//gidon 
		case HDI_EV_VIDEO_STATUS_CHANGED_XT: // video started 
		
			if ((((HDI_PL_VIDEO_STATUS_CHANGED_XT*)payload)->video_state.state==VIDEO_RUNNING) &&(((HDI_PL_VIDEO_STATUS_CHANGED_XT*)payload)->change_mask==VIDEO_DECODING_STATE_CHANGED)) 
			{
			aMessage.xconnection = ((HDI_PL_VIDEO_STATUS_CHANGED_XT*)payload)->xconnection;
  	        aMessage.fileStatus = LLT_FIRST_FRAME;
			X_NDS_OS_Send_MessageEx(ShimMessageParserHandle,(void *)&aMessage,sizeof( EOF_BOF_MESSAGE));
			}
			break; //gidon
			
		
		default://HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT
			XDEBUG_HIGH_REPORT_1(0u,"OSQPostToCore default event=%lu -event ignored ",event);
			break; //gidon
   // #define HDI_EV_VIDEO_STATUS_CHANGED_XT              (HDI_EV_OFFSET + 0x000B)
// typedef struct
// {
	// XCONNECTION xconnection;
    // VIDEO_STATUS video_state;
    // USHORT       change_mask;
// } HDI_PL_VIDEO_STATUS_CHANGED_XT;
 
	}//switch (event)
    return OK;
}//OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size)

HDI_STATUS CORESetDemuxesXt (DEVICE_NO demuxes)
{
    return OK;
}

HDI_STATUS CORESetDemuxCapabilitiesXt(DEVICE_NO device_no, DEMUX_CAPABILITY *pcap)
{
#ifdef XTVSER_FEATURE_XADS 
    XDEBUG_DEFINE_FUNC(CORESetDemuxCapabilitiesXt);	
	extern unsigned int XADSDemux;
		if (device_no != 0 && (pcap->capability & DMC_HDPLAYBACK))
		{
			XDEBUG_MILESTONE_1(0u,"using demux %d for XADS", device_no);
			XADSDemux = device_no;
		}
#endif
    return OK;
}

HDI_STATUS CORESetDemuxGroupCapabilities(USHORT   num_demux_groups, DEMUX_GROUP_CAPABILITIES  *demux_group_caps)
{
   return OK;
}

HDI_STATUS COREGetSectionBuffer(USHORT section_size, UBYTE **section_data, TAG *section)
{
    return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORERequestPesTransferXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                    USHORT filter_qualifier, USHORT length,
                                    PACKET_TRANSFER_PARAMS *destination)
{
    return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS COREPesTransferredXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                USHORT filter_qualifier)
{
    return OK;
}

HDI_STATUS CORESetRfRangeXt (RF_FRONT_ENDS front_end, DEVICE_NO device_no,
                             ULONG min_frequency, ULONG max_frequency)
{
    return OK;
}

HDI_STATUS CORESetLnbSupportedModesXt (RF_FRONT_ENDS front_end,
                                       DEVICE_NO device_no, BOOLEAN voltage, BOOLEAN current, BOOLEAN pulse)
{
    return OK;
}

HDI_STATUS CORESetRfFrontEndsXt (DEVICE_NO satellite_front_end,
                                 DEVICE_NO cable_front_end, DEVICE_NO terrestrial_front_end,
                                 DEVICE_NO iptv_front_end, DEVICE_NO reserved_2)
{
    return OK;
}

HDI_STATUS CORESetRfFrontendCapabilities(DEVICE_NO dev_no,FRONTEND_CAPABILITIES *caps)
{
    return OK;
}
HDI_STATUS CORERequestEEDIDBufferXt (USHORT length, void **buffer)
{
    return  FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS COREReceivedEEDID (USHORT length, void *buffer)
{
    return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESetAudioLimits(BYTE min_level, BYTE max_level, BOOLEAN balance)
{
    return OK;
}
#ifndef XTVSER_FEATURE_XADS
HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
    return OK;
}
#endif
HDI_STATUS CORESetNumNvramBytes ( USHORT num_nvram_bytes)
{
    return OK;
}

HDI_STATUS CORESetOSDCapability (BOOLEAN OSD_625_line, COLOUR_DEPTH supported_colours)
{
    return OK;
}


/* extra stub for printing harmonizer traces */
void XTV_Harm_trace(const char *format,...)
{
    va_list arg;
    va_start(arg, format);
    vprintf(format, arg);
    va_end(arg);
    return;
}
void HDSurface_attach(void) {}

HDI_STATUS COREFreeSectionBuffer(TAG section)
{
	return OK;
}
HDI_STATUS CORESetDriverInfo (const USHORT num_args, const UBYTE *version_str, ...)
{
	return OK;
}
HDI_STATUS CORESetSupportedIRUnits (UBYTE num_supported_ir)
{
	return OK;
}
HDI_STATUS CORERequestModemRxDataBuffer (UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
	return OK;
}
HDI_STATUS COREModemRxDataTransferred (USHORT num_bytes_transferred)
{
	return OK;
}
HDI_STATUS CORESetIEC958AudioDelayLimit(USHORT max_delay)
{
	return OK;
}
HDI_STATUS CORESetDigitalAudioDelayLimit(DIGITAL_AUDIO_OUTPUT output, USHORT delay )
{
	return OK;
}

NW_STATUS NWGetPhysicalMediaStatus(const NW_IFACE_NAME iface_name,NW_UINT32_T * const carrier)
{
	return 	NWS_OK;

}

int get_PMT_called()
{
	return (PMT_called);
}
void set_PMT_called(int val)
{
	PMT_called=val;
}
#if (defined LLT_OTT ||defined LLT_NON_TS||defined LLT_DRM||defined LLT_DRM_OTT )

HDI_STATUS CORETransferPrivateData(XCONNECTION xconnection,SHIM_PRIVATE_DATA *p_private_data);
NDS_STATUS CallSetControlData(SHIM_PRIVATE_DATA *p_private_data);

// this function need to add for OTT project (get from SHIM, pass to MS after proccessing 
HDI_STATUS CORETransferPrivateData(XCONNECTION xconnection,SHIM_PRIVATE_DATA *p_private_data)
{	
#ifdef LLT_OTT  
    XDEBUG_DEFINE_FUNC(CORETransferPrivateData);	
	NDS_STATUS  stat;
	XDEBUG_MILESTONE_0(0u,"Got CORETransferPrivateData from Shim");
	if (p_private_data->data_type == MS_PRIVATE_DATA_TYPE_PMT)
	{
		if (get_PMT_called() == 0)
		{
		XDEBUG_MILESTONE_0(0u,"Got Pmt from Shim");
		PMT_called = 1;
		} 
	else 
		if (get_PMT_called() ==1)
		{
			XDEBUG_MILESTONE_0(0u,"Got PMT UPDATE from Shim");
			PMT_called = 2;
		}				
	}
	else 
	if (p_private_data->data_type == MS_PRIVATE_DATA_TYPE_ECM)
	{
		XDEBUG_MILESTONE_0(0u,"Got ECM from Shim");
		stat = CallSetControlData(p_private_data);
	}
#endif
#ifdef LLT_DRM_OTT  
    //ESDESC pids[12];
    XDEBUG_DEFINE_FUNC(CORETransferPrivateData);	
	NDS_STATUS  stat;
	XDEBUG_MILESTONE_0(0u,"Got CORETransferPrivateData from Shim");
	if (p_private_data->data_type == SHIM_PRIVATE_DATA_TYPE_PMT)
	{
		
		XDEBUG_MILESTONE_0(0u,"Got Pmt from Shim");
		got_ott_drm_pmt=1;
		//XDEBUG_MILESTONE_1(0u,"Pmt  received from Shim : %s",((p_private_data->payload).pmt_info).pmt);
		int i=0;
		for (i=0;i<((p_private_data->payload).pmt_info).actual_pmt_size;i++)
		{
		 printf("%d ",((p_private_data->payload).pmt_info).pmt[i]);
		}
		printf("\nended pmt\n");
		//ExractPidsFromPMT(((p_private_data->payload).pmt_info).pmt,188,pids,3);
	
	}
	
#endif
	
	return OK; 
}

#endif

OSW_STATUS CORENotifyWifiEvent(
                            OSW_PNP_USB_WIFI_DEV_EVENT wifi_event, 
                            UBYTE device_no)
{
   return OSW_OK;

}							


typedef enum
{
    OSW_RESULT_OK=0,			         /* All tries successful */
    OSW_WARN_RD_FAILED,  	/* Read failure at least once but successful at least once */
    OSW_WARN_WR_FAILED,	/* Write failure at least once but successful at least once */
    OSW_WARN_RDWR_FAILED,         /* Read and Write failure at least once */
    OSW_RD_FAILED,	                   /* Read failed on all attempts */
    OSW_WR_FAILED,	                    /* Write failed on all attempts */
    OSW_NO_DEVICE		                    /* When no device is available */
} OSW_PNP_MSD_RESULT_CODE;

typedef enum
{
  OSW_SEQ_RD_THROUGHPUT=0,
  OSW_SEQ_WR_THROUGHPUT,
  OSW_SEQ_RDWR_THROUGHPUT
} OSW_PNP_MSD_TEST_TYPE;

typedef struct 
{
   UBYTE             request_id;		    /* Unique request ID generated by core*/
   UBYTE             device_no;                      /* Unique device no. to identify the pnp device */
   OSW_PNP_MSD_TEST_TYPE    test_type;	     /* Type of test */
   OSW_PNP_MSD_RESULT_CODE  result_code;    /* Error involved during testing, if any */
   ULONG                    read_throughput;	 /* Read throughput in Kbps */
   ULONG                    write_throughput;	 /* Write throughput in Kbps */
} OSW_PNP_MSD_TEST_RESULT;
 OSW_STATUS CORENotifyMSDTestResultInfo(OSW_PNP_MSD_TEST_RESULT * test_result);
 OSW_STATUS CORENotifyMSDTestResultInfo(OSW_PNP_MSD_TEST_RESULT * test_result)
 {
 return OSW_OK;
 }

