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
/* Set_Audio Mixer (for spinto) */
int CDL_Set_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
    int  cdiDeviceID;
    AudioMixerAttachment audioMixerAttach;
	
    /* get Audio mixer Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,0,&cdiDeviceHandle);

     /* get Audio Decoder Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceID);
    
	audioMixerAttach.audioDecoderId = cdiDeviceID;
    audioMixerAttach.portIndex = 0; /* for now we only attach one output to a mixer so we always use 0 */

	if (ioctl (cdiDeviceHandle, AUDIO_MIXER_ATTACH_AUDIO_DECODER, &audioMixerAttach))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_MIXER_ATTACH_AUDIO_DECODER, %d) failed!!!", cdiDeviceHandle, cdiDeviceID);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_MIXER_ATTACH_AUDIO_DECODER, %d) ", cdiDeviceHandle, cdiDeviceID);
	return 0;
}

/* onfigure CDL_DEVICE_TYPE_HDDAC */
int CDL_Set_HDDAC(int mediaConnection)
{
    int cdiDeviceHandle;
	int VideoCoding = 0;
	HDDACConfigurationEx hddacCfg;
    
	/* get HDDAC Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDDAC,0,&cdiDeviceHandle);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);


	switch (VideoCoding)
	{
		case XL_VIDEO_ENCODING_SD:
			hddacCfg.standard = HD_STANDARD_NONE;
			return 0; /* do not config HDDAC for SD connections */
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			hddacCfg.standard        = HD_STANDARD_1280x720_P_5994;
			hddacCfg.outputFormat    = HDDAC_OUTPUT_FORMAT_YCbCr;
		    hddacCfg.colourSpace     = HDDAC_COLOUR_SPACE_ITU_709;
		    hddacCfg.embeddedSynchro = 0;
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			hddacCfg.standard        = HD_STANDARD_1280x720_P_60;
			hddacCfg.outputFormat    = HDDAC_OUTPUT_FORMAT_YCbCr;
		    hddacCfg.colourSpace     = HDDAC_COLOUR_SPACE_ITU_709;
		    hddacCfg.embeddedSynchro = 0;
			break;

		case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			hddacCfg.standard        = HD_STANDARD_1280x720_P_50;
			hddacCfg.outputFormat    = HDDAC_OUTPUT_FORMAT_YCbCr;
		    hddacCfg.colourSpace     = HDDAC_COLOUR_SPACE_ITU_709;
		    hddacCfg.embeddedSynchro = 0;
			break;		
					
		default :
			return 1;
			break;
	}

	if (ioctl (cdiDeviceHandle, HDDAC_CONFIGURE_EX, &hddacCfg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, HDDAC_CONFIGURE_EX, hddacCfg) failed!!!", cdiDeviceHandle);
		return 1;
	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, HDDAC_CONFIGURE_EX, hddacCfg) ", cdiDeviceHandle);	    
	return 0;
}

/* configure AUDIO OUTPUT Speakers - only on SpinTo*/
int CDL_Set_AudioOutput_Speakers(int mediaConnection)
{
    int  cdiDeviceHandle;
	AudioSpeakerConfiguration spkr;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_OUTPUT,0,&cdiDeviceHandle);
	
	memset(&spkr, 0x00, sizeof(AudioSpeakerConfiguration));
    spkr.frontLeft  = AUDIO_OUTPUT_SPEAKER_TYPE_LARGE;
    spkr.frontRight = AUDIO_OUTPUT_SPEAKER_TYPE_LARGE;
    
	if( ioctl(cdiDeviceHandle, AUDIO_OUTPUT_SPEAKERS_CONFIGURE, &spkr ) < 0 ) 
	{
       	CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_OUTPUT_SPEAKERS_CONFIGURE,) ", cdiDeviceHandle);
		return 1;
   	}

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_OUTPUT_SPEAKERS_CONFIGURE,) ", cdiDeviceHandle);	    
	return 0;
}


/* Attach AUDIO OUTPUT to audio mixer*/
int CDL_Attach_AudioOutput_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];	
	
	DeviceName sourceDeviceName;
	
    /* get Audio output Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_OUTPUT,0,&cdiDeviceHandle);

    /* get Audio Mixer entry */
	CDL_GetDevice_string(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,cdiDeviceEntry);
	 
	sourceDeviceName.name   = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) ", cdiDeviceHandle, sourceDeviceName.name);
	if (ioctl (cdiDeviceHandle, AUDIO_OUTPUT_ATTACH_SOURCE, &sourceDeviceName))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) failed!!!", cdiDeviceHandle, sourceDeviceName.name);
		return 1;
	}
	return 0;
}

	
/* configure SPDIF (dont know why this is always configured) */
int CDL_Attach_SPDIF_AudioDecoder(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;	
	
	SPDIFAttachments spdifAttachments;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SPDIF,0,&cdiDeviceHandle);

    /* get Audio Decoder Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceID);

	spdifAttachments.audioDecoderId = cdiDeviceID;
	spdifAttachments.audioMixerId = 0;

	/*configure SPDIF */
	if (ioctl(cdiDeviceHandle, SPDIF_FORMATTER_ATTACH, &spdifAttachments))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	} 

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) ", cdiDeviceHandle);	    
	return 0;
}


/* configure SPDIF (dont know why this is always configured) */
int CDL_Attach_SPDIF_AudioDecoder_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;	
	
	SPDIFAttachments spdifAttachments;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SPDIF,0,&cdiDeviceHandle);

    /* get Audio Decoder Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,&cdiDeviceID);
	spdifAttachments.audioDecoderId = cdiDeviceID;

	 /* get Audio Mixer Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,&cdiDeviceID);
	spdifAttachments.audioMixerId   = cdiDeviceID;

	/*configure SPDIF */
	if (ioctl(cdiDeviceHandle, SPDIF_FORMATTER_ATTACH, &spdifAttachments))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	} 
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SPDIF_FORMATTER_ATTACH, spdifAttachments) ", cdiDeviceHandle);
	return 0;
}

/* configure SPDIF (dont know why this is always configured) */
int CDL_Set_SPDIF(int mediaConnection)
{
    int  cdiDeviceHandle;
	
	SPDIFAudioConfiguration spidfAudioCfg;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_SPDIF,0,&cdiDeviceHandle);

   	spidfAudioCfg.audioMode = DIGITAL_AUDIO_MODE_IEC60958;
	spidfAudioCfg.sourceDevice = 0; /*decoder */

	/*configure SPDIF */
	if (ioctl (cdiDeviceHandle, SPDIF_FORMATTER_SET_AUDIO_MODE, &spidfAudioCfg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, SPDIF_FORMATTER_SET_AUDIO_MODE, spidfAudioCfg) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, SPDIF_FORMATTER_SET_AUDIO_MODE, spidfAudioCfg) ", cdiDeviceHandle);
	return 0;
}



/* Attach HDMI AudioMixer */
int CDL_Attach_HDMI_AudioMixer(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;	
	DVIHDMIAttachments hdmiAttachments;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,0,&cdiDeviceHandle);

	/* get Audio Decoder Device Handle */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_AUDIO_MIXER,&cdiDeviceID);

	hdmiAttachments.audioMixerId   = cdiDeviceID;
	
	
   	if (ioctl (cdiDeviceHandle, DVIHDMI_ATTACH_SOURCE, &hdmiAttachments))
	{
		CDL_TRACE(CDL_ERR, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	}
	  
	CDL_TRACE(CDL_NORM, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) ", cdiDeviceHandle);
	return 0;
}

/* Attach HDMI  */
int CDL_Attach_HDMI_none(int mediaConnection)
{
    int  cdiDeviceHandle;
	DVIHDMIAttachments hdmiAttachments;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,0,&cdiDeviceHandle);

	hdmiAttachments.audioMixerId   = DVIHDMI_CONNECTION_NONE;

   	if (ioctl (cdiDeviceHandle, DVIHDMI_ATTACH_SOURCE, &hdmiAttachments))
	{
		CDL_TRACE(CDL_ERR, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) failed!!!", cdiDeviceHandle);
		return 1;
	}
	 
	CDL_TRACE(CDL_NORM, " ioctl(0x%x, DVIHDMI_ATTACH_SOURCE, hdmiAttachments) ", cdiDeviceHandle);
	return 0;
}


/* Config HDMI  */
int CDL_Set_HDMI_Resolution(int mediaConnection)
{
    int cdiDeviceHandle;
	int VideoCoding = 0;
	uint32_t dviHdmiResolution;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,0,&cdiDeviceHandle);

	/* Get operation parameters */
	CDL_GetParam(mediaConnection,CDL_PARAM_VIDEO_CODING,(void*)&VideoCoding);


	switch (VideoCoding)
	{	case XL_VIDEO_ENCODING_SD:
			dviHdmiResolution = HD_STANDARD_NONE;
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_5994:
			dviHdmiResolution = HD_STANDARD_1280x720_P_5994;
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_60:
			dviHdmiResolution = HD_STANDARD_1280x720_P_60;
			break;
		case XL_VIDEO_ENCODING_HD_1280x720_P_50:
			dviHdmiResolution = HD_STANDARD_1280x720_P_50;
			break;		
					
		default :
			CDL_TRACE(CDL_ERR, "%d unknown video encoded format !!!", VideoCoding);
			return 1;
			break;
	} /* switch */

    if (ioctl (cdiDeviceHandle, DVIHDMI_CONFIGURE, &dviHdmiResolution))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DVIHDMI_CONFIGURE, HD_STANDARD_NONE) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DVIHDMI_CONFIGURE, HD_STANDARD_NONE) ", cdiDeviceHandle);
	return 0;
}


/* Config HDMI  */
int CDL_Set_HDMI_AudioMode(int mediaConnection)
{
    int  cdiDeviceHandle;
	DVIHDMIAudioConfiguration dviHdmiAudioCfg;
	
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,0,&cdiDeviceHandle);

	dviHdmiAudioCfg.audioMode = DIGITAL_AUDIO_MODE_IEC60958;
	dviHdmiAudioCfg.sourceDevice = 0; /*decoder */

    if (ioctl (cdiDeviceHandle, DVIHDMI_SET_AUDIO_MODE, &dviHdmiAudioCfg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DVIHDMI_SET_AUDIO_MODE, dviHdmiAudioCfg) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DVIHDMI_SET_AUDIO_MODE, dviHdmiAudioCfg) ", cdiDeviceHandle);
	return 0;
}


/* Config HDMI  */
int CDL_Set_HDMI_StartAV(int mediaConnection)
{
    int  cdiDeviceHandle;
//	int  VideoCoding = 0;
		
		
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_HDMI,0,&cdiDeviceHandle);


    if (ioctl (cdiDeviceHandle, DVIHDMI_START_AV))
	{
		CDL_TRACE(CDL_ERR, " ioctl(0x%x, DVIHDMI_START_AV) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, " ioctl(0x%x, DVIHDMI_START_AV) ", cdiDeviceHandle);
	return 0;
}


/* Attach AUDIO OUTPUT to decoder*/
int CDL_Attach_AudioOutput_AudioDecoder(int mediaConnection)
{
    int  cdiDeviceHandle;
	char cdiDeviceEntry[CDL_MAX_DEVICE_ENTRY];	
	
	DeviceName sourceDeviceName;
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_AUDIO_OUTPUT,0,&cdiDeviceHandle);

    /* get Video Decoder Device Handle */
	CDL_GetDevice_string(mediaConnection,CDL_DEVICE_TYPE_AUDIO_DECODER,cdiDeviceEntry);
	 
	sourceDeviceName.name   = cdiDeviceEntry;
	sourceDeviceName.length = strlen(sourceDeviceName.name) + 1;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) ", cdiDeviceHandle, sourceDeviceName.name);
	if (ioctl (cdiDeviceHandle, AUDIO_OUTPUT_ATTACH_SOURCE, &sourceDeviceName))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, AUDIO_OUTPUT_ATTACH_SOURCE, %s) failed!!!", cdiDeviceHandle, sourceDeviceName.name);
		return 1;
	}
	    
	return 0;
}

/* configure CDL_DEVICE_TYPE_DENC */
int CDL_Set_DencArgs(int mediaConnection)
{
    int  cdiDeviceHandle;
	DencStandardParams dencArg;

	/* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DENC,0,&cdiDeviceHandle);
        
	/* dencArg.standard      = DENC_STANDARD_PAL_N; */
	dencArg.standard = DENC_STANDARD_NTSC_M;
	/* dencArg.interlaced    = 1;*/ 
	dencArg.squarePixel   = 0;
	dencArg.interlaced    = 0;
	dencArg.fieldRate60Hz = 0;

	if (ioctl (cdiDeviceHandle, DENC_SET_STANDARD, &dencArg))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DENC_SET_STANDARD, dencArg) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DENC_SET_STANDARD, dencArg) ", cdiDeviceHandle);
	return 0;
}


/* Attach Denc to */
int CDL_Attach_Denc_blender(int mediaConnection)
{
    int  cdiDeviceHandle;
	int  cdiDeviceID;
    
	DencAttachment dencAttach;   
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DENC,0,&cdiDeviceHandle);

	 /* get Blender Device ID */
	CDL_GetDeviceID(mediaConnection,CDL_DEVICE_TYPE_BLENDER,&cdiDeviceID);

    dencAttach.inputIndex = 0; /* always only using one channel */
	dencAttach.blenderId = cdiDeviceID;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DENC_ATTACH_BLENDER, dencAttach) ", cdiDeviceHandle);
	if (ioctl (cdiDeviceHandle, DENC_ATTACH_BLENDER, &dencAttach))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DENC_ATTACH_BLENDER, dencAttach) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	return 0;
}


/* Attach Denc to */
int CDL_Set_Denc_index(int mediaConnection)
{
    int  cdiDeviceHandle;
    
	uint8_t dencConfigIdx;
   
	
    /* get Blender Device Handle */
	CDL_GetDeviceHandle(mediaConnection,CDL_DEVICE_TYPE_DENC,0,&cdiDeviceHandle);

	
    dencConfigIdx = 0;

	CDL_TRACE(CDL_NORM, "ioctl(0x%x, DENC_SET_DACS_CONFIGURATION, dencConfigIdx) ", cdiDeviceHandle);
	if (ioctl (cdiDeviceHandle, DENC_SET_DACS_CONFIGURATION, &dencConfigIdx))
	{
		CDL_TRACE(CDL_ERR, "ioctl(0x%x, DENC_SET_DACS_CONFIGURATION, dencConfigIdx) failed!!!", cdiDeviceHandle);
		return 1;
	}
	    
	return 0;
}
