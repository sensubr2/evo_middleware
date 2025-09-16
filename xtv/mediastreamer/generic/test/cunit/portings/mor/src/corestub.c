
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdidrive.h"
#include "hdidemux.h"
#include "hdifront.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "ucos.h"
#include "xhdebug.h"
#include "hdievent.h"
#include "ms_test.h"

#include <stdio.h> /* printf() */
#include <stdarg.h> /* vprintf() */
#include <assert.h>

HDI_STATUS COREVideoFrameTick (void);
HDI_STATUS CORESetPlaySpeedLimitsXt (LONG minspeed, LONG maxspeed,
				     ULONG step_granularity);
HDI_STATUS CORESetAVDecodersXt (DEVICE_NO av_decoders);
HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no, DECODER_CAPABILITY *capabilities);
HDI_STATUS CORESetIEC958AudioDelayLimits(USHORT max_delay);
HDI_STATUS COREFreeSectionBuffer(TAG section);
HDI_STATUS COREGetSectionBuffer(USHORT section_size, UBYTE **section_data, TAG *section);
HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData);
HDI_STATUS CORESetNumNvramBytes ( USHORT num_nvram_bytes);
HDI_STATUS CORESetOSDCapability (BOOLEAN OSD_625_line, COLOUR_DEPTH supported_colours);
void XTV_Harm_trace(const char *format,...);
void HDSurface_attach(void);
HDI_STATUS CORESetSupportedIRUnits (UBYTE num_supported_ir);
void XMW_Printf (_in_ XUCHAR*	string);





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

HDI_STATUS CORESetIEC958AudioDelayLimits(USHORT max_delay)
{
	return OK;
}
HDI_STATUS COREFreeSectionBuffer(TAG section)
{
	return OK;
}

OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
	HDI_PL_FILE_ERROR_XT *eof_pld;


	switch (event)
	{
	case HDI_EV_FILE_ERROR_XT:

		eof_pld = payload;

		if (eof_pld->error == FILE_EOF)
		{
		    MS_TEST_NotifyEOF((MS_TEST_SESSION)eof_pld->xconnection, XTRUE);
		}
		else if (eof_pld->error == FILE_START_OF_FILE)
		{
		    MS_TEST_NotifyEOF((MS_TEST_SESSION)eof_pld->xconnection, XFALSE);
		}
	}
    return OK;
}

HDI_STATUS CORESetDemuxesXt (DEVICE_NO demuxes)
{
    return OK;
}

HDI_STATUS CORESetDemuxCapabilitiesXt(DEVICE_NO device_no, DEMUX_CAPABILITY *pcap)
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

HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
    return OK;
}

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
    va_list args;
    
    va_start(args, format);

    printf("LABRAT_HARM: ");
    vprintf(format, args);

    va_end(args);
    
    return;
}

void HDSurface_attach(void)
{
    return;
}

HDI_STATUS COREModemRxDataTransferred (USHORT num_bytes_transferred)
{
    return OK;
}

HDI_STATUS CORERequestModemRxDataBuffer (
    UBYTE length,
    PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    return OK;
}

HDI_STATUS CORESetSupportedIRUnits (UBYTE num_supported_ir)
{
    return OK;
}

HDI_STATUS CORESetDriverInfo (const USHORT num_args, const UBYTE *version_str, ...)
{
	return OK;
}

HDI_STATUS CORESetIEC958AudioDelayLimit(USHORT max_delay)
{
	return OK;
}


/* XT-T048 Stubs */
void XMW_Printf (_in_ XUCHAR*	string)
{
#ifndef USE_XDEBUG_LOG
    XHARMDBG(("%s",string));    
#else
    XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"%s",string); 
#endif
	/* OBT 23/5/05 - This line cause EXCEPTION in TMM*/
/*    XH_Print(NOLOG, DBG_MOD_FS_MDI, DBG_NORM, string);*/
}


#ifdef CDI_ISSUE_10_SUPPORT
HDI_STATUS CORESetDigitalAudioDelayLimit(DIGITAL_AUDIO_OUTPUT output,
		USHORT max_delay )
{
    return OK;
}
#endif
