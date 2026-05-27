/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  High definition                                      *
*  File Name           :  hidef.c                                              *
*  Author              :  Aditya A                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with HD module         .          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   adityaa  $$Date:   Jun 14 2007 12:13:12        *
*                                                                             *
******************************************************************************/
#include "type.h"

#ifdef FEATURE_HDSUPPORT
/* System common headers */
#include "device.h"
/* XTV includes */
#include "xtv1_037.h"
#include "xtvtypes.h"

#include "hditype.h"
#include "hdivideo.h"

/* Middle-ware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apicagen.h"
#include "apidld.h"
#include "apicontext.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "hidef.h"
#ifdef FEATURE_HDMI_CEC_SUPPORT
#include "hdmicec.h"
#endif
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif
#include "clientdef.h"

/* For Logger */
#include "applog.h"


/* macro to generalize HIDEF Logger macro */
#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_HIDEF_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

static USHORT
    CreatePrefferedVideoMode(_out_ VIDEO_MODE video_modes[]);

#ifdef FEATURE_HDMI_ENABLER
    static STATUS IsHDMIEnabled(UBYTE port, BOOLEAN *is_enable_hdmi_service);
#endif /* FEATURE_HDMI_ENABLER */

static USHORT GetPortBitMaskFromAVOutputPort(AV_OUTPUT_PORT port);

STATUS ENGAPIHIDEFSetActiveResolution(_in_ UBYTE port, _in_ VIDEO_MODE *video_mode)
{
    STATUS      status               =   ERROR;
    VIDEO_MODE  video_mode_existing  =   {0};
    BOOLEAN     is_enable_hdmi_service  = TRUE;
    BOOLEAN     is_setup_done           = FALSE;
#ifdef FEATURE_AMS
    STATUS          ams_status          = ERROR;
    AMS_DATA_BUCKET data                = {{0}};
#endif

    EPGE_ENTRY_DBG((" ENGAPIHIDEFSetActiveResolution "));

    is_setup_done = ENGAPIStorageIsSetupDone();

#ifdef FEATURE_HDMI_ENABLER
    status = IsHDMIEnabled(port, &is_enable_hdmi_service);
#endif /* FEATURE_HDMI_ENABLER */

    if(TRUE == is_enable_hdmi_service || FALSE == is_setup_done)
    {
        status = APIGetAVPortResolution((AV_OUTPUT_PORT)port, &video_mode_existing);
        EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : APIGetAVPortResolution Status = %d ", status));
        EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : APIGetAVPortResolution Resolution = %d, refresh_rate = %d", video_mode_existing.resolution,video_mode_existing.refresh_rate));

        if(OK == status)
        {
#ifdef FEATURE_AMS
            data.data_set.setting_data_change.old_data.value = video_mode_existing.resolution;
#endif
            /* In Auto resolution mode, refresh rate should be also Auto. 
                   The resolution will be set using the EDID information in Core */
#ifdef FEATURE_AUTO_EDID_SUPPORT
            EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : video resolution = %d ", video_mode->resolution));
            if (video_mode->resolution == DR_AUTO)
            {
                EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : ENABLE Auto Video Mode"));
                status |= APISetCoreConfigParam(ENABLE_AUTO_VIDEO_MODE,(TAG)(BOOLEAN)TRUE);
            }
            else 
            {	
                /* If not in auto mode, set the requested video modes directly to core */
				EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : DISABLE Auto Video Mode"));
                status |= APISetCoreConfigParam(ENABLE_AUTO_VIDEO_MODE,(TAG)(BOOLEAN)FALSE);
            }
#endif

            video_mode_existing.resolution = video_mode->resolution;
            video_mode_existing.refresh_rate = video_mode->refresh_rate;
            status = APISetAVPortResolution((AV_OUTPUT_PORT)port, video_mode_existing);
#ifdef FEATURE_AMS
            if (status == OK)
            {
                data.ams_log_info.data_type = AMS_DATA_TYPE_HD_SETTING;
                data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
                data.data_set.setting_data_change.new_data.value = video_mode->resolution;
                if(data.data_set.setting_data_change.old_data.value !=
                    data.data_set.setting_data_change.new_data.value)
                {
                    ams_status = AMSDATA_MakePayloadAndLog(&data);
                }
                EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : AMSDATA_MakePayloadAndLog Status = %d",
                           ams_status));
            }
#endif
            EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : APISetAVPortResolution Status = %d ", status));
            EPGE_DBG(("ENGAPIHIDEFSetActiveResolution : APISetAVPortResolution Resolution = %d, refresh_rate = %d", video_mode_existing.resolution,video_mode_existing.refresh_rate));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIHIDEFSetActiveResolution : APIGetAVPortResolution Failed"));
        }
    }
    EPGE_EXIT_DBG((" ENGAPIHIDEFSetActiveResolution "));
    return status;
}

STATUS
    ENGAPIHIDEFGetActiveResolution(_in_ UBYTE port, _out_ VIDEO_MODE *videomode)
    {
        STATUS  status  = ERROR    ;

        EPGE_ENTRY_DBG((" ENGAPIHIDEFGetActiveResolution "));
        status = APIGetAVPortResolution((AV_OUTPUT_PORT)port, videomode);

        EPGE_DBG(("ENGAPIHIDEFGetActiveResolution : APIGetAVPortResolution Status = %d ", status));
        EPGE_DBG(("ENGAPIHIDEFGetActiveResolution : APIGetAVPortResolution Resolution  = %d ", videomode->resolution));
        EPGE_DBG(("ENGAPIHIDEFGetActiveResolution : APIGetAVPortResolution refresh_rate = %d ", videomode->refresh_rate));

        EPGE_EXIT_DBG((" ENGAPIHIDEFGetActiveResolution "));
        return status;
    }

STATUS
    ENGAPIHIDEFGetHDPortList(_out_ USHORT *port_list)
    {
        STATUS  status = ERROR;

        EPGE_ENTRY_DBG((" ENGAPIHIDEFGetHDPortList"));
        status = APIGetAVOutputPorts(port_list);
        EPGE_DBG(("ENGAPIHIDEFGetHDPortList : APIGetAVOutputPorts Status = %d ", status));
        EPGE_EXIT_DBG((" ENGAPIHIDEFGetHDPortList "));
        return status;
    }

STATUS
    ENGAPIHIDEFGetPortStatus(_in_ UBYTE active_port, _out_ BOOLEAN * enable)
    {
        STATUS  status = ERROR;
        EPGE_ENTRY_DBG((" ENGAPIHIDEFGetPortStatus "));
                status = APIGetAVOutputPortStatus(active_port, enable);
        EPGE_DBG(("ENGAPIHIDEFGetPortStatus : APIGetAVOutputPortStatus Port Status = %d \tStatus = %d ", * enable, status));
        EPGE_EXIT_DBG((" ENGAPIHIDEFGetPortStatus "));
        return status;
    }

STATUS ENGAPIHIDEFSetPreferredResolution(_in_ UBYTE port, _in_ VIDEO_MODE * pref_video_mode, _in_ USHORT num_video_modes)
{
    STATUS status  = ERROR;
    BOOLEAN is_enable_hdmi_service = TRUE;

    EPGE_ENTRY_DBG((" ENGAPIHIDEFSetPreferredResolution "));

    if(num_video_modes > 0 && pref_video_mode != NULL)
    {
    #ifdef FEATURE_HDMI_ENABLER
        status = IsHDMIEnabled(port, &is_enable_hdmi_service);
    #endif /* FEATURE_HDMI_ENABLER */
        if(TRUE == is_enable_hdmi_service)
        {
            status = APISetAVPortPrefVideoModes(port, num_video_modes, pref_video_mode);
            EPGE_DBG(("ENGAPIHIDEFSetPreferredResolution : APISetAVPortPrefVideoModes Status = %d ", status));
            EPGE_DBG(("ENGAPIHIDEFSetPreferredResolution : APISetAVPortPrefVideoModes port = %d, num_video_modes = %d", port,num_video_modes));
            EPGE_DBG(("ENGAPIHIDEFSetPreferredResolution : APISetAVPortPrefVideoModes Resolution = %d, refresh_rate = %d", pref_video_mode->resolution,pref_video_mode->refresh_rate));
            APIFree(pref_video_mode);
            EPGE_DBG(("APIFree Address= %u",pref_video_mode));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIHIDEFSetPreferredResolution: Wrong input param"));
    }
    EPGE_EXIT_DBG(("ENGAPIHIDEFSetPreferredResolution"));
    return status;
}

STATUS ENGAPIHIDEFSetEnable(_in_ UBYTE port, _in_ BOOLEAN enable)
{
    STATUS status =  ERROR;
    BOOLEAN  is_setup_done = FALSE;
    BOOLEAN  is_enable_hdmi_service = TRUE;
    BOOLEAN is_hdmi_hot_plug = TRUE;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT video_output_port = {0};
    USHORT port_mask = 0;

    EPGE_ENTRY_DBG((" ENGAPIHIDEFSetEnable "));

    is_setup_done = ENGAPIStorageIsSetupDone();
#ifdef FEATURE_HDMI_ENABLER
        if(port == HDMI_AV_PORT)
        {
            status = APIGetAVPortHotPlugStatus(port, &is_hdmi_hot_plug);
            if(status != OK)
            {
                is_hdmi_hot_plug = FALSE;
                EPGE_ERROR_DBG(("ENGAPIHIDEFSetEnable: APIGetAVPortHotPlugStatus() returned ERROR!"));
            }
            is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
        }
#endif /* FEATURE_HDMI_ENABLER */

    if(TRUE == enable)
    {
        if(TRUE == is_hdmi_hot_plug)
        {
            if((FALSE == is_setup_done) ||
                ((TRUE == is_setup_done) && (TRUE == is_enable_hdmi_service)))
            {
                /* ULive01462083: Enable the port if it is active port*/
                if (EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT)
                {
                     status = STORAGE_GetActiveVideoOutputPorts(&video_output_port);
                     port_mask = GetPortBitMaskFromAVOutputPort((AV_OUTPUT_PORT)port);
                     enable = (video_output_port.port_mask & port_mask) ? TRUE : FALSE;
                }
                status = APIEnableAVOutputPort((AV_OUTPUT_PORT)port, enable);
                EPGE_DBG(("ENGAPIHIDEFSetEnable : APIEnableAVOutputPort Status = %d ,EnableAVOutputPort = %d", status,enable));
            }
            else
            {
                /**
                Engine is expected to return OK even if CORE API is not called,
                as JEPG uses this funtion as guard to enter "HD settings" screen.
                */
                status = OK;
            }
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = APIEnableAVOutputPort((AV_OUTPUT_PORT)port, enable);
        EPGE_DBG(("ENGAPIHIDEFSetEnable : APIEnableAVOutputPort Status = %d ,EnableAVOutputPort = %d", status,enable));
    }
    EPGE_EXIT_DBG((" ENGAPIHIDEFSetEnable "));
    return status;
}

STATUS ENGAPIHIDEFSetAspectRatioDisplayFormat(UBYTE aspect_ratio,UBYTE display_format)
{
    STATUS status = ERROR;
	AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
	int i=0;
	DisplayFormatType disp_format_type;

	EPGE_ENTRY_DBG((" ENGAPIHIDEFSetAspectRatioDisplayFormat "));
	EPGE_DBG(("ENGAPIHIDEFSetAspectRatioDisplayFormat: aspect_ratio=%d, display_format=%d",aspect_ratio,display_format));


	status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

	if(status == OK)
	{
		if( (display_format) < DISPLAY_MODE_LAST_VALUE )
		{
			status = SYSTEM_MapDisplayModeTypeToDisplayFormatType((DisplayModeType)display_format,&disp_format_type);
		}
		else
		{
			disp_format_type = (DisplayModeType)display_format;
		}

		if(status == OK)
		{
			for(i=0;i<video_output_groups.num_video_out_groups;i++)
			{
				if(video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION)
				{
						status =  ENGAPISystemSetAspectRatioDisplayFormat(video_output_groups.video_out_group[i].video_out_group_id,
								aspect_ratio,disp_format_type);
						if(status != OK)
						{
							EPGE_ERROR_DBG(("ENGAPIHIDEFSetAspectRatioDisplayFormat: ENGAPISystemSetAspectRatioDisplayFormat failed status = %u", status));

						}
						break;
				}
			}
		}
		else
		{
			EPGE_ERROR_DBG(("ENGAPIHIDEFSetAspectRatioDisplayFormat: SYSTEM_MapDisplayModeTypeToDisplayFormatType failed status = %u", status));
		}
	}
	else
    {
		EPGE_ERROR_DBG(("ENGAPIHIDEFSetAspectRatioDisplayFormat: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
    }

	EPGE_EXIT_DBG(("ENGAPIHIDEFSetAspectRatioDisplayFormat: Return Status = %u",status));

    return status ;

}


STATUS ENGAPIHIDEFSetTransientAspectRatioDisplayFormat(_in_ UBYTE aspect_ratio,_in_ UBYTE display_mode)
{
    STATUS status = ERROR;
	AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
	int i=0;
	DisplayFormatType disp_format_type;

	EPGE_ENTRY_DBG((" ENGAPIHIDEFSetTransientAspectRatioDisplayFormat "));
	EPGE_DBG(("ENGAPIHIDEFSetTransientAspectRatioDisplayFormat: aspect_ratio=%d, display_mode=%d",aspect_ratio,display_mode));

	status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);
	if(status == OK)
	{
		if( (display_mode) < DISPLAY_MODE_LAST_VALUE )
		{
			status = SYSTEM_MapDisplayModeTypeToDisplayFormatType((DisplayModeType)display_mode,&disp_format_type);
		}
		else
		{
			disp_format_type = (DisplayModeType)display_mode;
		}
		if(status == OK)
		{
			for(i=0;i<video_output_groups.num_video_out_groups;i++)
			{
				if(video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION)
			        {
					status =  ENGAPISystemSetTransientAspectRatioDisplayFormat(video_output_groups.video_out_group[i].video_out_group_id,
							aspect_ratio,disp_format_type,OVERRIDE_CURRENT_SERVICE);
					if(status != OK)
					{
						EPGE_ERROR_DBG(("ENGAPIHIDEFSetAspectRatioDisplayFormat: ENGAPISystemSetTransientAspectRatioDisplayFormat failed status = %u", status));

					}

					break;
			        }
			}
		}
		else
    {
			EPGE_ERROR_DBG(("ENGAPIHIDEFSetTransientAspectRatioDisplayFormat: SYSTEM_MapDisplayModeTypeToDisplayFormatType failed status = %u", status));
    }


	}
	else
	{
		EPGE_ERROR_DBG(("ENGAPIHIDEFSetTransientAspectRatioDisplayFormat: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
}

	EPGE_EXIT_DBG(("ENGAPIHIDEFSetTransientAspectRatioDisplayFormat: Return Status = %u",status));
        return status;
    }

STATUS ENGAPIHIDEFGetTransientDisplayFormat(UBYTE * pdisplay_format)
{
    STATUS status = ERROR;
	AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
	int i=0;
	UBYTE aspect_ratio;
	DisplayFormatType disp_format_type;
	DisplayModeType disp_mode_type;

	EPGE_ENTRY_DBG((" ENGAPIHIDEFGetTransientDisplayFormat "));

	if(pdisplay_format != NULL)
	{
		status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

		if(status == OK)
		{
			for(i=0;i<video_output_groups.num_video_out_groups;i++)
			{
				if(video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION)
				{
					status =  ENGAPISystemGetCurrentAspectRatioDisplayFormat(video_output_groups.video_out_group[i].video_out_group_id,
							&aspect_ratio,&disp_format_type);
					if(status != OK)
    {
						EPGE_ERROR_DBG(("ENGAPIHIDEFGetTransientDisplayFormat: ENGAPISystemGetCurrentAspectRatioDisplayFormat disp_format_type %d", disp_format_type));

					}

					break;
				}
			}
			if(status == OK)
			{
				if(aspect_ratio != TV_ALL_RATIOS)
				{

			status =	SYSTEM_MapDisplayFormatTypeToDisplayModeType((ASPECT_RATIOS)aspect_ratio,disp_format_type,&disp_mode_type);
			if(status != OK)
        {
				EPGE_ERROR_DBG(("ENGAPIHIDEFGetTransientDisplayFormat: SYSTEM_MapDisplayFormatTypeToDisplayModeType failed status = %u", status));

        }
        else
        {
				*pdisplay_format = (UBYTE)disp_mode_type;

			        }
        }
				else
				{
					status = ERROR;
					/* If aspect ratio is TV_ALL_RATIOS , then it is a pass through mode and hence core does not
						apply any display format settings , since APIGetCurrentDisplayFormat() returns both aspect ratio
						and display format it cannot return any error. Also EPGE cannot map core type to DisplayModeType when
						aspect ratio is TV_ALL_RATIOS
					*/
				}
		        }
    }
		else
		{
			EPGE_ERROR_DBG(("ENGAPIHIDEFGetTransientDisplayFormat: ENGAPISystemAPIGetVideoOutputGroups failed status = %u", status));
}


	}
	else
    {
		EPGE_ERROR_DBG(("ENGAPIHIDEFGetTransientDisplayFormat: pdisplay_format is null"));
    }

	EPGE_EXIT_DBG(("ENGAPIHIDEFGetTransientDisplayFormat: Return Status = %u",status));
    return status;
}

STATUS
    ENGAPIHIDEFIsDeviceConnected(_in_ UBYTE port, _out_ BOOLEAN *connected)
    {
        return APIGetAVPortHotPlugStatus((AV_OUTPUT_PORT)port, connected);

    }

STATUS
    ENGAPIHIDEFGetSupportedResolution(_in_ UBYTE port, _out_ VIDEO_MODE_EXT * video_mode_ext )
    {
        STATUS status = ERROR;
        USHORT mode_index = 0;
        USHORT num_video_modes = 0;
        USHORT list_size = 0;
        BOOLEAN ready = FALSE;
        UBYTE *client_supported_resolution = NULL ;
        UBYTE flag = 0;

        EPGE_ENTRY_DBG((" ENGAPIHIDEFGetSupportedResolution "));
        CLIENT_SupportedListHDMI(&flag);
        if((port == HDMI_AV_PORT)&&(!flag))
        {
            status = APIGetNumAVPortVideoModes((AV_OUTPUT_PORT)port, &num_video_modes, &ready);
            EPGE_DBG(("ENGAPIHIDEFGetSupportedResolution : APIGetNumAVPortVideoModes No of video modes = %d\t Status = %d ", num_video_modes,status));

            if((status == OK) && (ready == TRUE) && (num_video_modes > 0))
            {
                if(video_mode_ext != NULL)
                {
                    for(mode_index = 0; mode_index<num_video_modes; mode_index++)
                    {
                        status = APIGetAVPortVideoMode((AV_OUTPUT_PORT)port, mode_index, &video_mode_ext[mode_index]);
                        EPGE_DBG(("ENGAPIHIDEFGetSupportedResolution : APIGetNumAVPortVideoMode Status = %d ", status));
                    }
                }
            }

            if((ready == TRUE) && (num_video_modes == 0))
            {
                status = HD_EDID_BLOCK_ERROR ;
            }
            EPGE_DBG(("ENGAPIHIDEFGetSupportedResolution Status = %d ", status));

        }

        if((port ==  YPrPb_AV_PORT)||((port == HDMI_AV_PORT)&&(flag)))
        {
            CLIENT_GetDefaultResolutionListSize(&list_size);
            client_supported_resolution = APIMalloc(sizeof(UBYTE) * list_size);
            status = CLIENT_GetDefaultResolutionList(client_supported_resolution);
            EPGE_DBG(("ENGAPIHIDEFGetSupportedResolution : list_size:%d Status = %d ",list_size,status));

            for(mode_index = 0; mode_index < list_size; mode_index++)
            {
#ifdef FEATURE_AUTO_EDID_SUPPORT
                if (client_supported_resolution[mode_index] == 0xFE)
                {
                    ((video_mode_ext + mode_index)->video_mode.resolution)=(int)client_supported_resolution[mode_index] ;
                    ((video_mode_ext + mode_index)->video_mode.refresh_rate)=(int)client_supported_resolution[mode_index];
                    ((video_mode_ext + mode_index)->optimal_mode) = TRUE;
                }
                else
#endif
                {
                    ((video_mode_ext + mode_index )->video_mode.resolution ) =
                        (int)(((client_supported_resolution[mode_index]) & RESOLUTION_MASK)>> BIT_TO_SHIFT);
                    ((video_mode_ext + mode_index)->video_mode.refresh_rate) =
                        (int)(client_supported_resolution[mode_index] & REFRESH_RATE_MASK);
                    ((video_mode_ext + mode_index)->optimal_mode)    = TRUE;
                }
            }
            APIFree((void *)client_supported_resolution);
        }
        EPGE_EXIT_DBG((" ENGAPIHIDEFGetSupportedResolution "));
        return status ;

    }

STATUS
    ENGAPIHIDEFGetCopyProtectionStatus(_in_ UBYTE port, _out_ UBYTE *cp_status)
    {
        STATUS      status      = ERROR;
        HDCP_STATUS hdcp_status = 0;

        EPGE_ENTRY_DBG((" ENGAPIHIDEFGetCopyProtectionStatus "));
        status = APIGetAVPortHDCPStatus((AV_OUTPUT_PORT)port, &hdcp_status);
        EPGE_DBG(("ENGAPIHIDEFGetCopyProtectionStatus : APIGetAVPortHDCPStatus Status = %d,hdcp_status = %d", status,hdcp_status));
        if(status == OK)
        {
        *cp_status = hdcp_status;
        EPGE_DBG((" ENGAPIHIDEFGetCopyProtectionStatus Copy Protection Status = %d ",*cp_status));
        }
    EPGE_EXIT_DBG((" ENGAPIHIDEFGetCopyProtectionStatus "));
        return status;
    }

STATUS
    ENGAPIHIDEFGetPortDiagnostics( _in_ UBYTE port, _out_ AV_PORT_DIAGS * PortDiag)
    {
        STATUS     status     = ERROR;

        EPGE_ENTRY_DBG((" ENGAPIHIDEFGetPortDiagnostics "));
        status = APIGetAVPortDiagnostics((AV_OUTPUT_PORT)port,PortDiag);
        EPGE_DBG(("ENGAPIHIDEFGetPortDiagnostics : APIGetAVPortDiagnostics Status = %d ", status));
        EPGE_EXIT_DBG((" ENGAPIHIDEFGetPortDiagnostics "));
        return status;
    }

STATUS
    ENGAPIHIDEFGetNumAVPortVideoModes(UBYTE jPort , USHORT * size)
    {
        STATUS  status = ERROR;
        BOOLEAN ready  = FALSE;
        UBYTE    flag              = 0;

        EPGE_ENTRY_DBG((" ENGAPIHIDEFGetNumAVPortVideoModes "));
         status = CLIENT_SupportedListHDMI(&flag);
        EPGE_DBG(("ENGAPIHIDEFGetNumAVPortVideoModes : CLIENT_SupportedListHDMI Status = %d,SupportedListHDMI = %d ", status,flag));
        if((jPort == HDMI_AV_PORT)&&(!flag))
        {
            status     = APIGetNumAVPortVideoModes((AV_OUTPUT_PORT) jPort, size, &ready);
            EPGE_DBG(("ENGAPIHIDEFGetNumAVPortVideoModes : APIGetNumAVPortVideoModes Status = %d,num_video_modes = %d ", status,*size));

            if(status == OK)
            {
                if((ready == TRUE) && (*size == 0))
                {
                    status = HD_EDID_BLOCK_ERROR;
                }
            }
                EPGE_DBG(("ENGAPIHIDEFGetNumAVPortVideoModes Status = %d ", status));
        }

        if((jPort ==  YPrPb_AV_PORT)||((jPort == HDMI_AV_PORT)&&(flag)))
        {
            CLIENT_GetDefaultResolutionListSize(size);
            status = OK;
            EPGE_DBG(("ENGAPIHIDEFGetNumAVPortVideoModes : CLIENT_GetDefaultResolutionListSize list_size:%d", *size));
        }
        EPGE_EXIT_DBG((" ENGAPIHIDEFGetNumAVPortVideoModes "));
        return status;
    }

STATUS  ENGAPIHIDEFGetAVPortEDID (_in_ AV_OUTPUT_PORT port, _out_ UBYTE *edid_buffer, _in_out_ USHORT *pBuffer_len)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIHIDEFGetAVPortEDID "));

    if ((edid_buffer != NULL) && (pBuffer_len != NULL))
    {
        status = APIGetAVPortEDID(port,edid_buffer, pBuffer_len);
        EPGE_DBG(("ENGAPIHIDEFGetAVPortEDID. APIGetAVPortEDID status: %d", status));
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG((" ENGAPIHIDEFGetAVPortEDID. Invalid paraemters!"));
    }

    EPGE_EXIT_DBG((" ENGAPIHIDEFGetAVPortEDID " ));
    return status;
}

STATUS HIDEF_SetHDControlPropertiesWithCore(_in_ PERSISTENT_HD_CONTROL *hd_control)
{
    STATUS      status        = ERROR;
    BOOLEAN     is_enable_hdmi_service = TRUE;

    EPGE_ENTRY_DBG((" HIDEF_SetHDControlPropertiesWithCore "));

    if (hd_control != NULL)
    {
    #ifdef FEATURE_HDMI_ENABLER
        status = IsHDMIEnabled(HDMI_AV_PORT, &is_enable_hdmi_service);
    #endif /* FEATURE_HDMI_ENABLER */
        if (TRUE == is_enable_hdmi_service)
        {
            status = APISetScreenOffset(hd_control->screen_horizontal_offset,
            hd_control->screen_vertical_offset);
            EPGE_DBG(("HIDEF_SetHDControlPropertiesWithCore : APISetScreenOffset Status = %d ", status));
            EPGE_DBG(("HIDEF_SetHDControlPropertiesWithCore : APISetScreenOffset horizontal_offset = %d,vertical_offset = %d", hd_control->screen_horizontal_offset,hd_control->screen_vertical_offset));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HIDEF_SetHDControlPropertiesWithCore: hd_control is NULL"));
    }

    EPGE_EXIT_DBG((" HIDEF_SetHDControlPropertiesWithCore "));
    return status;
}

STATUS
    HIDEF_SetConstrainImageSizePortWithCore(void)
    {
        STATUS status   = ERROR;
        UBYTE  idx    = 0;
        UBYTE  no_of_ports = 0;
        CONSTRAIN_IMAGE_SIZE_PORT* constrain_size = NULL;

        EPGE_ENTRY_DBG(("HIDEF_SetConstrainImageSizePortWithCore"));

        if (OK == CLIENT_GetConstrainImageSizePort(&no_of_ports, &constrain_size))
        {
            if ((constrain_size != NULL ) && ( no_of_ports != 0))
            {
                EPGE_DBG(("HIDEF_SetConstrainImageSizePortWithCore:no_of_ports=[%d]", no_of_ports));
                for (idx = 0 ; idx < no_of_ports; idx++)
                {
                    EPGE_DBG(("AV_Port:[%d],hor_size[%d], veri_size[%d]", \
                                constrain_size[idx].port,               \
                                constrain_size[idx].horizontal,         \
                                constrain_size[idx].vertical));

                    status = APISetConstrainedImageSize((AV_OUTPUT_PORT)constrain_size[idx].port,
                                                        constrain_size[idx].horizontal,
                                                        constrain_size[idx].vertical);
                    EPGE_DBG(("APISetConstrainedImageSize: status=[%d]",status));
                }
                status = OK;
           }
       }
       else
       {
            EPGE_ERROR_DBG(("APISetConstrainedImageSize: Invalid client configuration"));
       }
       EPGE_EXIT_DBG(("HIDEF_SetConstrainImageSizePortWithCore"));
       return status;
    }


/*************************************************************************/
/* Function:     HIDEF_UpdateHDMIHotplugStatus                           */
/*                                                                       */
/* Description:  Sets the HDMI Hotplug status                            */
/*                                                                       */
/* Returns:      NONE                                                    */
/*                                                                       */
/* Parameters:   _in_ BOOLEAN hotplug_stat                               */
/*************************************************************************/
void HIDEF_UpdateHDMIHotplugStatus(_in_ BOOLEAN hotplug_stat )
{
    EPGE_ENTRY_DBG(("HIDEF_UpdateHDMIHotplugStatus"));

    (void)APIUpdateHDMIHotplugStatus(hotplug_stat);
}

STATUS HIDEF_SetHDPortPropertiesWithCore(_in_ PERSISTENT_HD_PORT *hd_port)
{
    STATUS              status              = ERROR    ;
    VIDEO_MODE          video_mode           = {0}    ;
    VIDEO_MODE          pref_video_modes[EPGE_NV_MAX_USER_VIDEO_MODES]  = {{0}}    ;
    BOOLEAN     is_enable_hdmi_service = TRUE;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT video_output_port = {0};
    USHORT port_mask = 0;
    BOOLEAN enable = TRUE;
	USHORT res = 0;

    EPGE_ENTRY_DBG((" HIDEF_SetHDPortPropertiesWithCore "));


    if (hd_port != NULL)
    {

#ifdef FEATURE_HDMI_ENABLER
        status = IsHDMIEnabled( hd_port->port_type, &is_enable_hdmi_service);
#endif /* FEATURE_HDMI_ENABLER */
        if (TRUE == is_enable_hdmi_service)
        {
            /* ULive01462083: Enable the port if it is active port*/
            if (EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT)
            {
                status = STORAGE_GetActiveVideoOutputPorts(&video_output_port);
                port_mask = GetPortBitMaskFromAVOutputPort((AV_OUTPUT_PORT)hd_port->port_type);
                enable = (video_output_port.port_mask & port_mask) ? TRUE : FALSE;
            }

            status = APIEnableAVOutputPort((AV_OUTPUT_PORT)hd_port->port_type, enable);
            EPGE_DBG(("HIDEF_SetHDPortPropertiesWithCore : APIEnableAVOutputPort Status = %d,port type = %d ", status,hd_port->port_type));

            if (status == OK)
            {
#ifdef FEATURE_HDMI_CEC_SUPPORT
                if (((AV_OUTPUT_PORT)hd_port->port_type == HDMI_AV_PORT) &&
                    (TRUE == enable))
                {
                    (void)ENGAPIHdmiCecApplyNvramSettings();
                }
#endif
                /* Set the Client preferences video modes to MW  */
                res = CreatePrefferedVideoMode(pref_video_modes);
                status |= APISetAVPortPrefVideoModes((AV_OUTPUT_PORT)hd_port->port_type, res, pref_video_modes);
                EPGE_DBG(("HIDEF_SetHDPortPropertiesWithCore : APISetAVPortPrefVideoModes Status = %d ", status));

                /* In Auto resolution mode, refresh rate should be also Auto. 
                          The resolution will be set using the EDID information */
#ifdef FEATURE_AUTO_EDID_SUPPORT
                if (hd_port->active_video_mode == DR_AUTO)
                {
                    status |= APISetCoreConfigParam(ENABLE_AUTO_VIDEO_MODE,(TAG)(BOOLEAN)TRUE);
                    video_mode.resolution   = DR_AUTO;
                    video_mode.refresh_rate = RF_AUTO;
                }
                else
#endif
                {	
#ifdef FEATURE_AUTO_EDID_SUPPORT
                    /*The Auto resolution mode is disabled and user preference resolution is set*/
                    status |= APISetCoreConfigParam(ENABLE_AUTO_VIDEO_MODE,(TAG)(BOOLEAN)FALSE);
#endif
                    video_mode.resolution     = ((hd_port->active_video_mode & RESOLUTION_MASK) >> BIT_TO_SHIFT);
                    video_mode.refresh_rate = (hd_port->active_video_mode  & REFRESH_RATE_MASK);
                }
                status |= APISetAVPortResolution((AV_OUTPUT_PORT)hd_port->port_type, video_mode);
                EPGE_DBG(("HIDEF_SetHDPortPropertiesWithCore : APISetAVPortResolution Status = %d ", status));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HIDEF_SetHDPortPropertiesWithCore: hd_port is NULL"));
    }

    EPGE_EXIT_DBG((" HIDEF_SetHDPortPropertiesWithCore "));
    return status;
}

static USHORT
    CreatePrefferedVideoMode(_out_ VIDEO_MODE video_modes[])
    {
        USHORT     mode_index    = 0 ;
        USHORT   res = 0;
        USHORT list_size = 0;
        UBYTE *supported_res_modes = NULL;

        CLIENT_GetDefaultResolutionListSize(&list_size);
        supported_res_modes = APIMalloc(sizeof(UBYTE) * list_size);
        CLIENT_GetDefaultResolutionList(supported_res_modes);
        EPGE_DBG(("CreatePrefferedVideoMode : CLIENT_GetDefaultResolutionList list_size:%d ", list_size));

        for(mode_index = 0 ; mode_index < list_size; mode_index++)
        {
            /* Skip the passthrough Mode & add rest to preferred Video mode */
            if (supported_res_modes[mode_index] != 0 && supported_res_modes[mode_index] != DR_AUTO)
            {
                video_modes[res].resolution    =  ((supported_res_modes[mode_index] & RESOLUTION_MASK) >> BIT_TO_SHIFT);
                video_modes[res].refresh_rate    =  (supported_res_modes[mode_index] & REFRESH_RATE_MASK);
                res++;
            }
        }
        APIFree((void *)supported_res_modes);

        return res;
    }

#ifdef FEATURE_HDMI_ENABLER
static STATUS IsHDMIEnabled(UBYTE port, BOOLEAN *is_enable_hdmi_service)
{
    STATUS status = ERROR;
    if (port == HDMI_AV_PORT)
    {
        *is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("IsHDMIEnabled: port type is [%d]",port));
    }
    return status;
}
#endif /* FEATURE_HDMI_ENABLER */

static USHORT GetPortBitMaskFromAVOutputPort(AV_OUTPUT_PORT port)
{
    USHORT port_mask = 0;

    switch(port)
    {
        case DVI_AV_PORT: port_mask = DVI_PORT_BITMASK; break;
        case HDMI_AV_PORT: port_mask = HDMI_PORT_BITMASK; break;
        case RGBHV_AV_PORT: port_mask = RGBHV_PORT_BITMASK; break;
        case YPrPb_AV_PORT: port_mask = YPrPb_PORT_BITMASK; break;
        case SD_AV_PORT: port_mask = SD_PORT_BITMASK; break;
        default: EPGE_DBG(("GetPortBitMaskFromAVOutputPort: Wrong port")); break;
    }

    return port_mask;
}

#endif /* FEATURE_HDSUPPORT */

