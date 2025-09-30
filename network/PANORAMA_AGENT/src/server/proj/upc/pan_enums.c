 /*
   Copyright (c) NDS Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#include "pan_common.h"
#include "pan_enums.h"
#include "pan_params.h"
#include "dcf.h"

static struct DCF_ENUM_VALUE_DATA rows1[] = {
	{PAN_ENUM_NULL, PAN_PARAM_NULL, ""},
	{PAN_ENUM_HDMI_CurrentResolution_576p,PAN_PARAM_E_HDMI_CURRENT_RESOLUTION,"576p"},
	{PAN_ENUM_HDMI_CurrentResolution_720p,PAN_PARAM_E_HDMI_CURRENT_RESOLUTION,"720p"},
	{PAN_ENUM_HDMI_CurrentResolution_1080i,PAN_PARAM_E_HDMI_CURRENT_RESOLUTION,"1080i"},
	{PAN_ENUM_HDMI_CurrentResolution_1080p,PAN_PARAM_E_HDMI_CURRENT_RESOLUTION,"1080p"},
	{PAN_ENUM_HDMI_CurrentResolution_Auto,PAN_PARAM_E_HDMI_CURRENT_RESOLUTION,"Auto"},
	{PAN_ENUM_PVRSettings_DiskManagement_AUTOMATIC,PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT,"AUTOMATIC"},
	{PAN_ENUM_PVRSettings_DiskManagement_WARNING,PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT,"WARNING"},
	{PAN_ENUM_PVRSettings_DiskManagement_MANUAL,PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT,"MANUAL"},
        {PAN_ENUM_PAN_DeviceStatus_Up,PAN_PARAM_E_PAN_DeviceStatus,"Up"},
	{PAN_ENUM_USB_HOST_i_STATUS_Active,PAN_PARAM_E_USB_HOST_i_STATUS, "Active"},
	{PAN_ENUM_USB_HOST_i_STATUS_Not_Connected,PAN_PARAM_E_USB_HOST_i_STATUS, "Not Connected"},
	{PAN_ENUM_USB_HOST_i_STATUS_Error,PAN_PARAM_E_USB_HOST_i_STATUS, "Error"},
	{PAN_ENUM_EPG_ASSETS_VIEW_LIBRARY_LIST,PAN_PARAM_E_EPG_ASSETS_VIEW_LIBRARY,"List"},
	{PAN_ENUM_EPG_ASSETS_VIEW_LIBRARY_MOSAIC,PAN_PARAM_E_EPG_ASSETS_VIEW_LIBRARY,"Mosaic"},
	{PAN_ENUM_EPG_ASSETS_VIEW_STORE_LIST,PAN_PARAM_E_EPG_ASSETS_VIEW_STORE,"List"},
	{PAN_ENUM_EPG_ASSETS_VIEW_STORE_MOSAIC,PAN_PARAM_E_EPG_ASSETS_VIEW_STORE,"Mosaic"},
};

struct DCF_ENUM_VALUE_DATA_TABLE dcfEnumValueDataTable={
	.rows=rows1,
	.numRows = ARRAY_SIZE(rows1),
};

static struct DCF_PARAM_2_ENUM_DATA rows2[] = {
	{PAN_PARAM_NULL , PAN_ENUM_NULL},
	{PAN_PARAM_E_HDMI_CURRENT_RESOLUTION , PAN_ENUM_HDMI_CurrentResolution_576p},
	{PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT , PAN_ENUM_PVRSettings_DiskManagement_AUTOMATIC},
	{PAN_PARAM_E_USB_HOST_i_STATUS, PAN_ENUM_USB_HOST_i_STATUS_Active},
	{PAN_PARAM_E_EPG_ASSETS_VIEW_LIBRARY, PAN_ENUM_EPG_ASSETS_VIEW_LIBRARY_LIST},
	{PAN_PARAM_E_EPG_ASSETS_VIEW_STORE, PAN_ENUM_EPG_ASSETS_VIEW_STORE_LIST},
        {PAN_PARAM_E_PAN_DeviceStatus, PAN_ENUM_PAN_DeviceStatus_Up},

};
struct DCF_PARAM_2_ENUM_DATA_TABLE dcfParam2EnumTable={
	.rows = rows2,
	.numRows = ARRAY_SIZE(rows2),
};

