/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  VMEngine											  *
*  Task/Module Name    :  Native part of HD Module						  	  *
*  File Name		   :  natHD.c											  *
*  Author			   :  Dipankar D										  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal HD settings 					  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.1  $$Author:   sujaln  $$Date:   Jun 21 2007 08:45:04  $ *
*																			  *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_HDSUPPORT

/* System common headers */
#include "device.h"
/* XTV includes */
#include "xtv1_037.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apidld.h"
#include "apigui.h"
#include "appmgr.h"
#include "apicontext.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#endif

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "hidef.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"
#include "nathd.h"
#include "applog.h"

static USHORT
    CreatePrefferedVideoMode(_in_ NatEnv *env, _in_ jobjectArray jPrefResolution, _out_ VIDEO_MODE **video_mode)
	{
        jsize   total_pref_res_len     = 0     ;
		USHORT	 idx					= 0 	;
		USHORT	 incr					= 0 	;

        JNI_VIDEO_MODE_EXT_REF jni_video_mode =   NULLVAL;

		if((env != NULL) && (jPrefResolution != 0))
		{
            total_pref_res_len  = NAT_GET_ARRAY_LEN(env, jPrefResolution);
			*video_mode 		= (VIDEO_MODE *)APIMalloc(total_pref_res_len * sizeof(VIDEO_MODE));
		}

    	if (*video_mode != NULL)
		{
			for(idx = 0 ; idx<total_pref_res_len ; idx++)
			{
                jni_video_mode = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jPrefResolution, idx));
                if((jni_video_mode != NULLVAL) && (NAT_GET_INT(env, jni_video_mode, isPreferred)))
				{
                    (*video_mode + incr)->resolution        = NAT_GET_INT(env, jni_video_mode, resolution);
                    (*video_mode + incr++)->refresh_rate    = NAT_GET_INT(env, jni_video_mode, refreshRate);
				}
			}
		}

        /* incr is the actual number of prefered resolution set by application */
        return incr;
    }

static STATUS
    SerialiseVideoMode(_in_ NatEnv *env, _in_ const VIDEO_MODE * videomode, _in_ jobject jvideo_mode)
    {
        STATUS                status         = ERROR;
        JNI_VIDEO_MODE_EXT_REF jVideo_Mode = NULLVAL;

        jVideo_Mode = (JNI_VIDEO_MODE_EXT_REF) NAT_GET_OBJREF(env, jvideo_mode);
        if ((videomode != NULL) && (jVideo_Mode != NULLVAL))
        {
            /*jVideo_Mode->resolution  = (jint)videomode->resolution;
            jVideo_Mode->refreshRate = (jint)videomode->refresh_rate;*/

            NAT_SET_INT(env, jVideo_Mode, resolution, (jint)videomode->resolution);
            NAT_SET_INT(env, jVideo_Mode, refreshRate, (jint)videomode->refresh_rate);

            status = OK;
        }

		return status ;
	}


static STATUS
    SerialiseVideoMode_ext(_in_ NatEnv *env, _in_ jobjectArray jArrDefaultResolution, _in_ const VIDEO_MODE_EXT * video_mode_ext, _in_ USHORT length)
    {
		STATUS	status						= ERROR ;
		USHORT	idx						= 0 	;
        JNI_VIDEO_MODE_EXT_REF jvideo_mode_ext = NULLVAL;
        jobject def_res_array_element = 0;

        if(jArrDefaultResolution != 0)
        {
            status = OK;
			for(idx = 0; idx<length; idx++)
            {
                def_res_array_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jArrDefaultResolution, idx);
                if(def_res_array_element != 0)
                {
                    jvideo_mode_ext = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, def_res_array_element);
                    if ((video_mode_ext + idx) != NULL && (jvideo_mode_ext != NULLVAL))
                    {
                        NAT_SET_INT(env, jvideo_mode_ext, resolution, (jint)((video_mode_ext + idx)->video_mode.resolution));
                        NAT_SET_INT(env, jvideo_mode_ext, refreshRate,  (jint)((video_mode_ext + idx)->video_mode.refresh_rate));
                        NAT_SET_INT(env, jvideo_mode_ext, isOptimal, (jint)((video_mode_ext + idx)->optimal_mode));
                    }
                    else
                    {
                        status = ERROR;
                        break;
                    }
                }
            }
        }

		return status;
	}

static STATUS
    SerialisePortDiagnostics(_in_ NatEnv* env, _in_ AV_PORT_DIAGS *port_diag, _in_ jobject jHdDiag)
    {
        STATUS                status            = ERROR ;
        JNI_PORT_DIAGNOSTICS_REF jPortDiagnostics  = NULLVAL;
        TV_ASPECT_RATIOS api_aspect_ratio = TV_4_3;

        jPortDiagnostics = (JNI_PORT_DIAGNOSTICS_REF) NAT_GET_OBJREF(env, jHdDiag);
      	if ((port_diag!= NULL) && (jPortDiagnostics != NULLVAL))
        {
            /*CQ684768-Before update to EPG convert AR value ot TV AR value*/
            ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio (port_diag->port.dvi_hdmi.video_aspect_ratio,
                                                            &api_aspect_ratio);
            /*jPortDiagnostics->jConnStatus
                = (jint)port_diag->port.dvi_hdmi.connection_status;
            jPortDiagnostics->jhdcp_enabled
                = (jint)port_diag->port.dvi_hdmi.hdcp_enabled;
            jPortDiagnostics->jhdcp_sink
                = (jint)port_diag->port.dvi_hdmi.sink_status;
            jPortDiagnostics->jvideo_hor_lines
                = (jint)port_diag->port.dvi_hdmi.video_horizontal_lines;
            jPortDiagnostics->jvideo_ver_lines
                = (jint)port_diag->port.dvi_hdmi.video_vertical_lines;
            jPortDiagnostics->jvideo_scan_rate
                = (jint)port_diag->port.dvi_hdmi.video_scan_rate;
            jPortDiagnostics->jaspect_ratio
                = (jint)api_aspect_ratio;
            jPortDiagnostics->jvideo_progressive
                = (jint)port_diag->port.dvi_hdmi.video_progressive;*/

            NAT_SET_INT(env, jPortDiagnostics, connectionStatus, (jint)port_diag->port.dvi_hdmi.connection_status);
            NAT_SET_INT(env, jPortDiagnostics, hdcpEnabled, (jint)port_diag->port.dvi_hdmi.hdcp_enabled);
            NAT_SET_INT(env, jPortDiagnostics, hdcpSinkStatus, (jint)port_diag->port.dvi_hdmi.sink_status);
            NAT_SET_INT(env, jPortDiagnostics, videoHorzLines, (jint)port_diag->port.dvi_hdmi.video_horizontal_lines);
            NAT_SET_INT(env, jPortDiagnostics, videoVertLines, (jint)port_diag->port.dvi_hdmi.video_vertical_lines);
            NAT_SET_INT(env, jPortDiagnostics, scanRate, (jint)port_diag->port.dvi_hdmi.video_scan_rate);
            NAT_SET_INT(env, jPortDiagnostics, aspectRatio, (jint)api_aspect_ratio);
            NAT_SET_INT(env, jPortDiagnostics, isProgressive, (jint)port_diag->port.dvi_hdmi.video_progressive);
            status = OK;
        }

		return status;
	}

NATEXPORT jint NATCALL NATHD_natSetActiveResolution(NatEnv* env, jclass thisClass, jbyte jPort, jint jResolution , jint jRefresh_rate)
	{
		STATUS		status		=	ERROR;
		VIDEO_MODE	video_mode	=	{0};

		video_mode.refresh_rate = jRefresh_rate;
		video_mode.resolution	= jResolution;

		status = ENGAPIHIDEFSetActiveResolution(jPort, &video_mode);

		return (status == OK) ? JNI_OK : JNI_ERROR;
	}

NATEXPORT jint NATCALL NATHD_natGetActiveResolution(NatEnv* env, jclass thisClass, jbyte jPort , jobject jvideo_mode)
	{
		STATUS		status		= ERROR ;
		VIDEO_MODE	videomode	= {0}	;

		status = ENGAPIHIDEFGetActiveResolution((UBYTE)jPort, &videomode);
		if(status == OK)
		{
			status = SerialiseVideoMode(env, &videomode, jvideo_mode);
		}

		return (status == OK) ? JNI_OK : JNI_ERROR;
	}

NATEXPORT jint NATCALL NATHD_natGetHDPortList(NatEnv* env, jclass thisClass)
	{
		STATUS	status		=	ERROR;
		USHORT	port_list	=	0;

		status = ENGAPIHIDEFGetHDPortList(&port_list);

		return port_list;
	}

NATEXPORT jint NATCALL NATHD_natSetPreferredResolution(NatEnv* env, jclass thisClass, _in_ jbyte jPort, _in_ jobjectArray jPrefResolution)
	{
		jint		 jRet			= JNI_ERROR ;
		STATUS		 status 		= ERROR 	;
		USHORT		 len			= 0 		;
		VIDEO_MODE	 *video_mode	= 0		;

		len = CreatePrefferedVideoMode(env, jPrefResolution, &video_mode);

		status = ENGAPIHIDEFSetPreferredResolution((UBYTE)jPort, video_mode, len);
		if(status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATHD_natSetEnable(NatEnv* env, jclass thisClass, jbyte port, jboolean jEnable)
	{
		STATUS status = ERROR;

		status = ENGAPIHIDEFSetEnable(port, (BOOLEAN)jEnable);

		return (status == OK) ? JNI_OK : JNI_ERROR;
	}

NATEXPORT jint NATCALL NATHD_natIsDeviceConnected(NatEnv* env, jclass thisClass, jbyte jHDPort)
	{
		jint	jRet		= JNI_FALSE;
		BOOLEAN connected	= FALSE;

		ENGAPIHIDEFIsDeviceConnected((UBYTE)jHDPort, &connected);
		jRet = connected ? JNI_TRUE : JNI_FALSE;

		return jRet;
	}

NATEXPORT jint NATCALL NATHD_natGetSupportedResolutions(NatEnv* env, jclass thisClass, jbyte jPort, jobjectArray jArrDefaultResolution, jint jLength)
    {
        jint                jRet                = JNI_ERROR;
        /*jobject             *jVideoModeExt      = 0     ;*/
		STATUS				status				= ERROR ;
		USHORT				length				= 0 	;
		VIDEO_MODE_EXT		*video_mode_ext 	= NULL	;

		length = (USHORT)jLength;
        if( length > 0)
		{
			video_mode_ext = (VIDEO_MODE_EXT *)APIMalloc(length * sizeof(VIDEO_MODE_EXT));
			status = ENGAPIHIDEFGetSupportedResolution((UBYTE)jPort, video_mode_ext);
		}

		if(status == OK)
		{
			status = SerialiseVideoMode_ext(env, jArrDefaultResolution, video_mode_ext, length);
			jRet = JNI_OK;
		}
		else if(status == ERROR)
		{
			jRet = (jint)HD_EDID_BLOCK_ERROR;
		}

		if(video_mode_ext != NULL)
		{
			APIFree(video_mode_ext);
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATHD_natGetNumSupportedVideoMode(NatEnv* env, jclass thisClass, jbyte jPort)
	{
		jint	jRet		= JNI_ERROR ;
		STATUS	status		= ERROR 	;
		USHORT	size		= 0 		;

		status = ENGAPIHIDEFGetNumAVPortVideoModes((AV_OUTPUT_PORT) jPort, &size);

		if(status == OK)
		{
			jRet = size;
		}
		else if(status == ERROR)
		{
			jRet = (jint)HD_EDID_BLOCK_ERROR;
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATHD_natGetCopyProtectionStatus(NatEnv* env, jclass thisClass, jbyte jPort)
	{
		jint	jRet		= JNI_ERROR ;
		STATUS	status		= ERROR 	;
		UBYTE	cp_status	= 0 		;

		status = ENGAPIHIDEFGetCopyProtectionStatus((UBYTE)jPort, &cp_status);
		if(status == OK)
		{
			jRet = cp_status;
		}


		return jRet;
	}

NATEXPORT jint NATCALL NATHD_natGetHDPortDiagnostics(NatEnv* env, jclass thisClass, jbyte jPort, jobject jHdDiag)
	{
		STATUS			status			=	ERROR;
		AV_PORT_DIAGS	port_diag		=	{0};

		status = ENGAPIHIDEFGetPortDiagnostics((UBYTE)jPort, &port_diag);
		if(status == OK)
		{
			status = SerialisePortDiagnostics(env, &port_diag, jHdDiag);
		}

		return (status == OK) ? JNI_OK : JNI_ERROR;
	}

NATEXPORT jint NATCALL NATHD_natSetTransientAspectRatioDisplayFormat(NatEnv* env, jclass thisClass, jbyte jPort, jint jaspectRatio,jint jDisplayFormat)
{
    STATUS  status      = ERROR;
    jint    retValue    = JNI_ERROR;

    status = ENGAPIHIDEFSetTransientAspectRatioDisplayFormat((UBYTE)jaspectRatio,(UBYTE)jDisplayFormat);
    if (OK == status)
    {
        retValue = JNI_OK;
    }
    return retValue;
}

NATEXPORT jint NATCALL NATHD_natGetTransientDisplayFormat(NatEnv* env, jclass thisClass, jbyte jPort)
{
    jint            retValue                    = JNI_ERROR;
    STATUS          status                      = ERROR;
    UBYTE    transient_display_format    = 0;

    status = ENGAPIHIDEFGetTransientDisplayFormat(&transient_display_format);
    if (OK == status)
    {
        retValue = (jint)transient_display_format;
    }
    return retValue;
}

NATEXPORT jbyteArray NATCALL NATHD_natGetEDID(NatEnv* env, jclass thisClass, jbyte jPort)
{
    jbyteArray  jedidInfo = 0;

/* This check is added since not all projects have enabled SafeC Library.
   Project who needs EDID info via HDPort.getEDID() needs to enable SafeC library */
#ifdef SAFEC_LIB_SUPPORT
    UBYTE       edid_buffer[MAX_EDID_SIZE_IN_BYTES] = {0};
    USHORT      edid_length = MAX_EDID_SIZE_IN_BYTES;
    UBYTE       *edid_ptr = NULL;

    if (OK == ENGAPIHIDEFGetAVPortEDID((AV_OUTPUT_PORT) jPort,
                    edid_buffer, &edid_length))
    {
        jedidInfo = NAT_ALLOCATE_BYTEARRAY(env, edid_length);
        if (0 != jedidInfo)
        {
            edid_ptr = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jedidInfo);
            memcpy_s(edid_ptr, edid_length, edid_buffer, edid_length);
        }
    }
#endif /* SAFEC_LIB_SUPPORT */
    return jedidInfo;
}
#endif /* FEATURE_HDSUPPORT */

