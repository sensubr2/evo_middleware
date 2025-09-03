/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/

/* Standard */
#include <stdio.h>
#include <string.h>

/* CDL */
#include "CDL_Debug.h"
#include "CDL_DeviceManager.h"
#include "CDL_ParameterBag.h"
#include "CDL_BasicServices.h"
//#include "CDL_stubs.h"

/* CDI */
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <poll.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/select.h>
#include <poll.h>
#include <errno.h>
#include <common.h>
#include <lnb.h>
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
	#include <dsstuner.h>
	#include <dssdemuxcommon.h>
	#include <dssdemuxcontrol.h>
	#include <dssdemuxtschannel.h>
	#include <dssdemuxelementaryfilter.h>
	#include <dssdecoderstreamformat.h>
#else
	#include <tuner.h>
	#include <demuxcommon.h>
	#include <demuxcontrol.h>
	#include <demuxtschannel.h>
	#include <demuxelementaryfilter.h>
#endif
#include <demuxtpidfilter.h>
#include <demuxclockfilter.h>
#include <demuxremux.h>
#include <clocksync.h>
#include <decoderstreamformat.h>
#include <videodecoder.h>
#include <audiodecoder.h>
#include <surface.h>
#include <blender.h>
#include <denc.h>
#include <audiooutput.h>
#include <scart.h>
#include <spdifformatter.h>
#include <digitaloutput.h>
#include <audiomixer.h>
#include <dvihdmi.h>
#include <hddac.h>
#include <viewport.h>


#ifdef _COMP_ST5100
#include <stropts.h>
//	extern int ioctl( int file, int command, ...  );
#endif
#ifdef _COMP_STBS
#include <stropts.h>
//	extern int ioctl( int file, int command, ...  );
#endif



/*===========================================================================*/



int CDL_Set_VideoDecoder_SpeedNormal(int mediaConnection)
{
	int      cdiDeviceHandle;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);

	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_SET_DISPLAY_SPEED,1000))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_SET_DISPLAY_SPEED, 1000)");

	return 0;
}



int CDL_Set_VideoDecoder_Speed(int mediaConnection)
{
	int    cdiDeviceHandle;
	int    speed = 0;

	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);


	/* add pid to remux pid list */
	CDL_GetParam(mediaConnection,CDL_PARAM_SPEED,(void*)&speed);

	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_SET_DISPLAY_SPEED,speed))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_SET_DISPLAY_SPEED, %d)",speed);

	return 0;
}


/* Stop the Video decoder */
int CDL_Stop_VideoDecoder(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIDEO_DECODER,0,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_STOP))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_STOP)");

	return 0;
}

/* Stop the Video decoder */
int CDL_Stop_AudioDecoder(int mediaConnection)
{
	int    cdiDeviceHandle;
	
	/* Get device handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,0,&cdiDeviceHandle);


	if (ioctl (cdiDeviceHandle, AUDIO_DECODER_STOP))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(AUDIO_DECODER, AUDIO_DECODER_STOP)");

	return 0;
}

/* Attach viewport - Set Alpha */
int CDL_Set_Viewport_Alpha(int mediaConnection)
{
	int  cdiDeviceHandle;
	uint8_t globalAlpha;
    
    /* get ViewPort Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,0,&cdiDeviceHandle);

    /* set alpha (not sure why but saw in CDI) */
	globalAlpha = 255;
	if (ioctl (cdiDeviceHandle, VIEWPORT_SET_GLOBAL_ALPHA, &globalAlpha))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIEWPORT_SET_GLOBAL_ALPHA, %d) failed!!!", cdiDeviceHandle, globalAlpha);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIEWPORT_SET_GLOBAL_ALPHA, %d) ", cdiDeviceHandle, globalAlpha);

	return 0;

}



/* set Blender Z-List */
int CDL_Set_Blender_Zlist(int mediaConnection)
{
    int    cdiDeviceHandle;
    int    cdiDeviceID;
    uint8_t zlist[100];
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_BLENDER,0,&cdiDeviceHandle);
															
     /* get Surface Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_SURFACE,&cdiDeviceID);
    
    /* set zlist of blender to surface */
	memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
	zlist[0] = (uint8_t)cdiDeviceID;

	if (ioctl (cdiDeviceHandle, BLENDER_SET_ZLIST, zlist))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) failed!!!", cdiDeviceHandle, zlist[0]);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) ", cdiDeviceHandle, zlist[0]);
	return 0;
}



/*******************************************************************************************************/
int CDL_Set_VideoDecoder(int mediaConnection, int cdiDeviceHandle)
{
	int    StreamFormat = 0;
	int    ElementryCoding = 0;
	uint32_t                    decoderCapsExVersion;
	VideoDecoderCapsEx          videoCapsEx;
	VideoDecoderCaps            videoCaps;
	VideoDecoderCapsV1          videoCapsV1;
	VideoDecoderConfigurationEx videoConfigure;



	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_STREAM_FORMAT,(void*)&StreamFormat);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_ELEMENTRY_CODING,(void*)&ElementryCoding);

	/*videoConfigure.encodedFormat = ElementryCoding;
	 setup proper elementry stream configurations */
    switch (ElementryCoding)
	{
        case XL_ELEMENTRY_MPEG1:
            videoConfigure.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
            CDL_TRACE(CDL_NORM, "elemntry stream type = XL_ELEMENTRY_MPEG1");
            break;

        case XL_ELEMENTRY_MPEG2:
            videoConfigure.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
            CDL_TRACE(CDL_NORM, "elemntry stream type = XL_ELEMENTRY_MPEG2");
            break;

        case XL_ELEMENTRY_MPEG4_AVC:
            videoConfigure.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
            CDL_TRACE(CDL_NORM, "elemntry stream type = XL_ELEMENTRY_MPEG4_AVC");

			break;
		default :
            CDL_TRACE(CDL_ERR, "elemntry stream type %d not suported !!!", ElementryCoding);
			return 1;
            break;
	} /* switch */


	/* get cap version */
	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_GET_CAPS_EX_VERSIONS, &decoderCapsExVersion))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_GET_CAPS_EX_VERSIONS) failed!!!", cdiDeviceHandle);
		return 1;
	}
	/* Print Video Decoder Caps */
	CDL_TRACE(CDL_NORM,"---------      Video Decoder caps    ---------");
	switch (decoderCapsExVersion)
	{
        case VIDEO_DECODER_CAP_V0:
            CDL_TRACE(CDL_NORM, "VIDEO_DECODER_CAP_V0");
			/* get capabilities so we know what type of stream to send from the demux */
			videoCapsEx.version = VIDEO_DECODER_CAP_V0;
			videoCapsEx.capability = &videoCaps;
			videoCapsEx.capabilitySize = sizeof(videoCaps);
			if (ioctl (cdiDeviceHandle, VIDEO_DECODER_GET_CAPS_EX, &videoCapsEx))
			{
				CDL_TRACE(CDL_ERR, " ioctl(0x%x, VIDEO_DECODER_GET_CAPS_EX) failed!!!", cdiDeviceHandle);
				return 1;
			}
			
			CDL_TRACE(CDL_NORM,"stream PES.....[%d]",videoCaps.streamFormats & STREAM_FORMAT_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_ES.[%d]",videoCaps.streamFormats & STREAM_FORMAT_MPEG_ES);
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_PES.[%d]",videoCaps.streamFormats & STREAM_FORMAT_DSS_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_ES.[%d]",videoCaps.streamFormats & STREAM_FORMAT_DSS_MPEG_ES);
#endif
			CDL_TRACE(CDL_NORM,"stream MPEG1...[%d]",videoCaps.streamFormats & STREAM_FORMAT_MPEG1_PACKET);
			CDL_TRACE(CDL_NORM,"encoding MPEG1.[%d]",videoCaps.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG1);
			CDL_TRACE(CDL_NORM,"encoding MPEG2.[%d]",videoCaps.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG2);
			CDL_TRACE(CDL_NORM,"encoding MPEG4.[%d]",videoCaps.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC);
            break;

		case VIDEO_DECODER_CAP_V1:
            CDL_TRACE(CDL_NORM, "configureVideoDecoder: VIDEO_DECODER_CAP_V1");
            videoCapsEx.version = VIDEO_DECODER_CAP_V1;
			videoCapsEx.capability = &videoCapsV1;
			videoCapsEx.capabilitySize = sizeof(videoCapsV1);
			if (ioctl (cdiDeviceHandle, VIDEO_DECODER_GET_CAPS_EX, &videoCapsEx))
			{
				CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_GET_CAPS_EX) failed!!!", cdiDeviceHandle);
				return 1;
			}
			CDL_TRACE(CDL_NORM,"stream PES.....[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_ES.[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_MPEG_ES);
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_PES.[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_DSS_MPEG_PES);
			CDL_TRACE(CDL_NORM,"stream MPEG_DSS_ES.[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_DSS_MPEG_ES);
#endif
			CDL_TRACE(CDL_NORM,"stream MPEG1...[%d]",videoCapsV1.streamFormats & STREAM_FORMAT_MPEG1_PACKET);
			CDL_TRACE(CDL_NORM,"encoding MPEG1.[%d]",videoCapsV1.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG1);
			CDL_TRACE(CDL_NORM,"encoding MPEG2.[%d]",videoCapsV1.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG2);
			CDL_TRACE(CDL_NORM,"encoding MPEG4.[%d]",videoCapsV1.encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC);
            break;
		default:
			CDL_TRACE(CDL_ERR, "configureVideoDecoder: unknown CAPS_EX_VERSIONS %d!!!", decoderCapsExVersion);
			break;
	}
	CDL_TRACE(CDL_NORM,"----------------------------------------------");

	/* setup proper transport stream configurations */
	/*switch (Transport)
	{
        case XL_TRANSPORT_SAT_DVB_S:
			videoConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, " stream format = STREAM_FORMAT_MPEG1_PACKET");
            break;

        case XL_TRANSPORT_SAT_DVB_S2:
			videoConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG1_PACKET");
            break;

		case XL_TRANSPORT_SAT_AMC:
        case XL_TRANSPORT_TER_ATSC:
            videoConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case XL_TRANSPORT_SAT_DSS:
            videoConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_ES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_ES");
            break;
#endif

		default :
			CDL_TRACE(CDL_ERR, "transport stream type %d not suported !!!", Transport);
			return 1;
            break;
	} *//* switch */

		/* setup proper transport stream configurations */
	switch (StreamFormat)
	{
        case CDL_STREAM_FORMAT_MPEG1_PACKET:
			videoConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, " stream format = STREAM_FORMAT_MPEG1_PACKET");
            break;

		case CDL_STREAM_FORMAT_MPEG_PES:
            videoConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case CDL_STREAM_FORMAT_DSS_MPEG_ES:
            videoConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_ES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_ES");
            break;
#endif

		default :
			CDL_TRACE(CDL_ERR, "Stream Format type %d not suported !!!", StreamFormat);
			return 1;
            break;
	} /* switch */
	
	/* configure DEVICE_VIDEO_DECODER */
	videoConfigure.source = VIDEO_DECODER_INPUT_DEMUX;
	videoConfigure.streamId = VIDEO_DECODER_IGNORE_ID;
	
	/* configure DEVICE_VIDEO_DECODER proper format*/
	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_CONFIGURE_EX, &videoConfigure))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_CONFIGURE_EX) failed!!!", cdiDeviceHandle);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIDEO_DECODER_CONFIGURE_EX) ", cdiDeviceHandle);	
	return 0;
}

int CDL_Set_AudioDecoder(int mediaConnection, int cdiDeviceHandle)
{
	int Transport = 0;
	int StreamFormat = 0;
	int AudioCoding = 0;
	AudioDecoderConfigurationEx audioConfigure;

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_TRANSPORT,(void*)&Transport);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_STREAM_FORMAT,(void*)&StreamFormat);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_AUDIO_CODING,(void*)&AudioCoding);

	
	audioConfigure.source		 = AUDIO_DECODER_INPUT_DEMUX;
	audioConfigure.streamId		 = AUDIO_DECODER_IGNORE_ID;
	audioConfigure.pcmFlags		 = 0;
	audioConfigure.pcmSampleRate = 0;
	audioConfigure.pcmSampleSize = 0;

    /*switch (Transport)
	{
        case XL_TRANSPORT_SAT_DVB_S:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, "stream format STREAM_FORMAT_MPEG1_PACKET");
            break;

        case XL_TRANSPORT_SAT_DVB_S2:
			* need to set proper settings *
            CDL_TRACE(CDL_NORM, "stream type (XL_TRANSPORT_SAT_DVB_S2) = dont know what to set");
	        return 1;
            break;

#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
		case XL_TRANSPORT_SAT_AMC:
        case XL_TRANSPORT_TER_ATSC:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;

        case XL_TRANSPORT_SAT_DSS:
			audioConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_PES");
            break;
#endif
		default :
			CDL_TRACE(CDL_ERR, "transport stream type %d not suported !!!", Transport);
			return 1;
            break;
	}*/ /* switch */


	switch (StreamFormat)
	{
        case CDL_STREAM_FORMAT_MPEG1_PACKET:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG1_PACKET;
            CDL_TRACE(CDL_NORM, "stream format STREAM_FORMAT_MPEG1_PACKET");
            break;

        case CDL_STREAM_FORMAT_MPEG_PES:
            audioConfigure.streamFormat = STREAM_FORMAT_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_MPEG_PES");
            break;
#ifdef XTVLITE_CONFIG_SUPPORT_DSS_SYSTEM
        case CDL_STREAM_FORMAT_DSS_MPEG_ES:
			audioConfigure.streamFormat = STREAM_FORMAT_DSS_MPEG_PES;
            CDL_TRACE(CDL_NORM, "stream format = STREAM_FORMAT_DSS_MPEG_PES");
            break;
#endif
		default :
			CDL_TRACE(CDL_ERR, "transport stream type %d not suported !!!", Transport);
			return 1;
            break;
	} /* switch */
	
	switch (AudioCoding)
	{
		case XL_AUDIO_ENCODING_MPEG:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;
			CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_MPEG");
			break;

		case XL_AUDIO_ENCODING_MPEG_LAYER3:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_LAYER3;
            CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_MPEG_LAYER3");
			break;

		case XL_AUDIO_ENCODING_PCM:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_PCM;
            CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_PCM");
			break;

		case XL_AUDIO_ENCODING_AC3:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_AC3;
            CDL_TRACE(CDL_NORM, "audio format AUDIO_DECODER_ENCODED_AC3");
			break;
		case XL_AUDIO_ENCODING_DTS:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_DTS;
            CDL_TRACE(CDL_NORM, " audio format AUDIO_DECODER_ENCODED_DTS");
			break;

		case XL_AUDIO_ENCODING_MPEG2_AAC:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG2_AAC;
            CDL_TRACE(CDL_NORM, " audio format AUDIO_DECODER_ENCODED_MPEG2_AAC");
			break;

		case XL_AUDIO_ENCODING_MPEG4_AAC:
			audioConfigure.encodedFormat = AUDIO_DECODER_ENCODED_MPEG4_AAC;
            CDL_TRACE(CDL_NORM, " audio format AUDIO_DECODER_ENCODED_MPEG4_AAC");
			break;

		default :
			CDL_TRACE(CDL_ERR, " %d unknown audio encoded format !!!", AudioCoding);
			return 1;
			break;
	} /*switch */
	//audioConfigure.encodedFormat = AudioCoding;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_DECODER_CONFIGURE_EX) ", cdiDeviceHandle);
	if (ioctl(cdiDeviceHandle, AUDIO_DECODER_CONFIGURE_EX, &audioConfigure))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_DECODER_CONFIGURE_EX) failed!!!", cdiDeviceHandle);
		return 1;
	}

	
	return 0;
}

/* connect Video Decoder to Clock Sync*/
int CDL_Attach_VideoDecoder_ClockSync(int mediaConnection, int cdiDeviceHandle, int  cdiDeviceID)
{
   CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIDEO_DECODER_ATTACH_CLOCK_SYNC, %d)", cdiDeviceHandle, cdiDeviceID);
	if ((ioctl (cdiDeviceHandle, VIDEO_DECODER_ATTACH_CLOCK_SYNC, cdiDeviceID)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIDEO_DECODER_ATTACH_CLOCK_SYNC, %d) failed !!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}	
	return 0;
}

/* connect Audio Decoder to Clock Sync*/
int CDL_Attach_AudioDecoder_ClockSync(int mediaConnection, int cdiDeviceHandle, int  cdiDeviceID)
{
   
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_DECODER_ATTACH_CLOCK_SYNC, %d)", cdiDeviceHandle, cdiDeviceID);
	if ((ioctl (cdiDeviceHandle, AUDIO_DECODER_ATTACH_CLOCK_SYNC, cdiDeviceID)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_DECODER_ATTACH_CLOCK_SYNC, %d) failed !!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}	
	return 0;
}

/* connect CLOCK_SYNC to video decoder */
int CDL_Attach_ClockSync_VideoDecoder(int mediaConnection, int cdiDeviceHandle, char* cdiDeviceEntry)
{
    DeviceName sourceDeviceName;
	  
    sourceDeviceName.name = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;
   
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, CLOCK_SYNC_SET_SOURCE, %s)", cdiDeviceHandle,sourceDeviceName.name);
	if ((ioctl (cdiDeviceHandle, CLOCK_SYNC_SET_SOURCE, &sourceDeviceName)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, CLOCK_SYNC_SET_SOURCE, %d) failed !!!", cdiDeviceHandle);
		return 1;
	}

	return 0;

}

/* connect DEVICE_SURFACE to video decoder */
int CDL_Attach_Surface_VideoDecoder(int mediaConnection, int cdiDeviceHandle,char* cdiDeviceEntry)
{
    DeviceName sourceDeviceName;
	  
    sourceDeviceName.name = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;
   
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SURFACE_ATTACH_DECODER, %d)", cdiDeviceHandle);
	if ((ioctl (cdiDeviceHandle, SURFACE_ATTACH_DECODER, &sourceDeviceName)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SURFACE_ATTACH_DECODER, %d) failed !!!", cdiDeviceHandle);
		return 1;
	}
	return 0;

}

/* configure surface */
int CDL_Set_Surface(int mediaConnection,int cdiDeviceHandle)
{
    SurfaceConfiguration surfaceConfigure;
    int VideoCoding = 0;

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);
  
	
	surfaceConfigure.pixelFormat = PIXEL_FORMAT_ARGB32_PACKED;
	/*surfaceConfigure.clutFormat = 0;*/
	surfaceConfigure.clutFormat = 0xFF;

    switch (VideoCoding)
	{
		case XL_VIDEO_ENCODING_SD:
			surfaceConfigure.dimension.width = 720;
			surfaceConfigure.dimension.height = 480;
			CDL_TRACE(CDL_NORM, "configure SD video 720x480");
			break;

		case XL_VIDEO_ENCODING_SD_720x576:
			surfaceConfigure.dimension.width = 720;
			surfaceConfigure.dimension.height = 576;
			CDL_TRACE(CDL_NORM, "configure SD video 720x576");
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			surfaceConfigure.dimension.width = 1280;
			surfaceConfigure.dimension.height = 720;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_5994");
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			surfaceConfigure.dimension.width = 720;
			surfaceConfigure.dimension.height = 480;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_60");
			break;

        case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			surfaceConfigure.dimension.width = 1280;
			surfaceConfigure.dimension.height = 720;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_50");
			break;		
					
		default :
			CDL_TRACE(CDL_ERR, "%d unknown video encoded format !!!", VideoCoding);
			return 1;
			break;
	} /* switch */


	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SURFACE_CONFIGURE, surfaceConfigure)", cdiDeviceHandle);
	if ((ioctl (cdiDeviceHandle, SURFACE_CONFIGURE, &surfaceConfigure)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SURFACE_CONFIGURE, surfaceConfigure) failed!!!", cdiDeviceHandle);
		return 1;
	}	
	return 0;

}

/* Start the Video decoder */
int CDL_Start_VideoDecoder(int mediaConnection,int cdiDeviceHandle)
{
	if (ioctl (cdiDeviceHandle, VIDEO_DECODER_START))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(VIDEO_DECODER, VIDEO_DECODER_START)");

	return 0;
}

/* Start the Video decoder */
int CDL_Start_AudioDecoder(int mediaConnection,int cdiDeviceHandle)
{
	if (ioctl (cdiDeviceHandle, AUDIO_DECODER_START))
	{
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(AUDIO_DECODER, AUDIO_DECODER_START)");

	return 0;
}

/* Attach viewport */
int CDL_Attach_Viewport_Surface(int mediaConnection)
{
	int  cdiDeviceHandle;
    int  cdiDeviceID;

    ViewportAttach viewportAttach;
	
    /* get Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,0,&cdiDeviceHandle);

    /* get Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_SURFACE,&cdiDeviceID);

    viewportAttach.surfaceId = cdiDeviceID;
	viewportAttach.flipFlag = VIEWPORT_FLIP_NONE;

	if ((ioctl (cdiDeviceHandle, VIEWPORT_ATTACH_SURFACE, &viewportAttach)))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIEWPORT_ATTACH_SURFACE, surface %d) failed!!!", cdiDeviceHandle, viewportAttach.surfaceId);
		return 1;
	}
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIEWPORT_ATTACH_SURFACE, surface %d)", cdiDeviceHandle, viewportAttach.surfaceId);

	return 0;

}

/* configure viewport */
int CDL_Set_Viewport_Coding(int mediaConnection)
{
	int  cdiDeviceHandle;
	ViewportWindows viewportWindows;
    int VideoCoding = 0;

    /* get Clock Sync Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,0,&cdiDeviceHandle);

    /* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);

    switch (VideoCoding)
	{
		case XL_VIDEO_ENCODING_SD:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.output.dimension.width = 720;
            viewportWindows.output.dimension.height = 480;
			CDL_TRACE(CDL_NORM, "Viewport configure SD video 720x480");
		case XL_VIDEO_ENCODING_SD_720x576:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = VIEWPORT_WINDOW_COORDINATE_TYPE_PIXEL;
			viewportWindows.output.dimension.width = 720;
            viewportWindows.output.dimension.height = 576;
			CDL_TRACE(CDL_NORM, "Viewport configure SD video 720x576");
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_5994");
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_60");
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			viewportWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			viewportWindows.input.position.x = 0;
			viewportWindows.input.position.y = 0;
			viewportWindows.input.dimension.width = 32767;
			viewportWindows.input.dimension.height = 32767;
			viewportWindows.output.position.x = 0;
			viewportWindows.output.position.y = 0;
			viewportWindows.output.dimension.width = 32767;
			viewportWindows.output.dimension.height = 32767;
			viewportWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
			CDL_TRACE(CDL_NORM, "configure HD video 1280x720_P_50");
			break;		
					
		default :
			CDL_TRACE(CDL_ERR, "%d unknown video encoded format !!!", VideoCoding);
			return 1;
			break;
	} /* switch */


    /* set windows */
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, VIEWPORT_SET_WINDOWS, viewportWindows)", cdiDeviceHandle);
	if (ioctl (cdiDeviceHandle, VIEWPORT_SET_WINDOWS, &viewportWindows))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, VIEWPORT_SET_WINDOWS, viewportWindows) failed!!!", cdiDeviceHandle);
		return 1;
	}

	return 0;

}

/* configure blender */
int CDL_Set_Blender(int mediaConnection)
{
    int     cdiDeviceHandle;
    Dimension displayDimension;
	
    /* get ViewPort Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_BLENDER,0,&cdiDeviceHandle);
    
    displayDimension.width = 720;
    displayDimension.height = 480;
	
    if (ioctl (cdiDeviceHandle, BLENDER_SET_CANVAS_DIMENSIONS, &displayDimension))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, BLENDER_SET_CANVAS_DIMENSIONS, displayDimension) failed!!!", cdiDeviceHandle);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, BLENDER_SET_CANVAS_DIMENSIONS, displayDimension {720x480}) ", cdiDeviceHandle);
	return 0;
}

/* set Blender Z-List */
int CDL_Set_Blender_Zlist_EX(int mediaConnection)
{
    int    cdiDeviceHandle;
    int    cdiDeviceID;
    uint8_t zlist[100];
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_BLENDER,0,&cdiDeviceHandle);

     /* get Viewport Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_VIEWPORT,&cdiDeviceID);
    
    /* set zlist of blender to surface */
	memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
	/*zlist[0] = (uint8_t)cdiDeviceID;*/
	zlist[1] = (uint8_t)cdiDeviceID;

	if (ioctl (cdiDeviceHandle, BLENDER_SET_ZLIST_EX, zlist))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) failed!!!", cdiDeviceHandle, zlist[0]);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, BLENDER_SET_ZLIST, %d) ", cdiDeviceHandle, zlist[0]);
	return 0;
}
