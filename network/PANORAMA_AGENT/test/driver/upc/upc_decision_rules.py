from upc_params import PARAMS
from fusion.status import *

#stubs_dic_values has the form:
#     {
#       'PREFS_API_TERMINAL_GetPictureFormat':
#       {'STUB': 'PREFS_API_TERMINAL_GetPictureFormat', 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat', 
#           'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 113377283},
#                     {'PRIORITY': 7, 'PARAM_NAME': 'l_picture_format', 'TYPE': 'PREFS_API_TERMINAL_PictureFormat', 'VALUE': [128]}
#                   ]
#       },
#       'PREFS_API_Session_GetTerminal':
#       {'STUB': 'PREFS_API_Session_GetTerminal', 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat', 
#               'PARAMS': [{'PRIORITY': 2, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 113377281}, 
#                         {'PRIORITY': 1, 'PARAM_NAME': 'l_terminal_handle', 'TYPE': 'PREFS_API_TerminalHandle', 'VALUE': [555]}]
#       },
#       'PREFS_API_TERMINAL_GetPropUint32': 
#       {'STUB': 'PREFS_API_TERMINAL_GetPropUint32', 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat',
#         'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 113377283},
#                  {'PRIORITY': 2, 'PARAM_NAME': 'l_value', 'TYPE': 'uint32_t', 'VALUE': [2]}
#                   ]
#      }
#    }

def Default_Get_Decision_Rule(stubs_dic_values):
	#Default rule: If one stub return a non Ok status, then GetParam fails.
	for param_dic in stubs_dic_values.values():
		if not all( [ FUSION_STATUS_IsOk(elem['VALUE']) for elem in param_dic['PARAMS'] if elem['PARAM_NAME'] == 'RETURN' ] ):
			return False

	return True


def Device_X_NDS_COM_Obj_AVSettings_SCARTTVVideoFormat_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_RGB,
				    PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_YUV,
				    PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_CVBS,
				    PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_YC]

	theDic = stubs_dic_values['PREFS_API_TERMINAL_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
		
	return True
	
def Device_X_NDS_COM_Obj_AVSettings_AnalogAudioOutput_Get_Decision_Rule(stubs_dic_values):
	legal_values = [2]

	theDic = stubs_dic_values['PREFS_API_TERMINAL_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
		
	return True


def Device_X_NDS_COM_Obj_UserSettings_SubtitlesActive_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_UI_SUBTITLE_ON, PREFS_API_UI_SUBTITLE_OFF]
	
	theDic = stubs_dic_values['PREFS_API_Session_GetUI']
	for param_dic in theDic['PARAMS']:
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(param_dic['VALUE']):
			return False
	
	theDic = stubs_dic_values['PREFS_API_UI_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
		
	return True
	
def Device_X_NDS_COM_Obj_UserSettings_HOHSubtitlesActive_Get_Decision_Rule(stubs_dic_values):
	legal_values = [1, 2]
	
	theDic = stubs_dic_values['PREFS_API_UI_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
		
	return True
	
def Device_X_NDS_COM_Obj_UserSettings_ReminderFlag_Get_Decision_Rule(stubs_dic_values):
	legal_values = [1, 2]
	
	theDic = stubs_dic_values['PREFS_API_UI_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
		
	return True
	
def Device_X_NDS_COM_Obj_UserSettings_SkipBackward_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_RECORD_AUTO_START_GUARD_TIME_ON]
	
	theDic = stubs_dic_values['PREFS_API_Record_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
			
	return True	
	
def Device_X_NDS_COM_Obj_UserSettings_SkipForward_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_RECORD_AUTO_START_GUARD_TIME_ON]
	
	theDic = stubs_dic_values['PREFS_API_Record_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
			
	return True	
	
def Device_X_NDS_COM_Obj_UserSettings_MasterPersonalizationFlag_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_RECORD_AUTO_START_GUARD_TIME_ON]
	
	theDic = stubs_dic_values['PREFS_API_Record_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
			
	return True	
	
def Device_X_NDS_COM_Obj_PVRSettings_AutoEndGuardTimeOn_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_RECORD_AUTO_END_GUARD_TIME_OFF,PREFS_API_RECORD_AUTO_END_GUARD_TIME_ON]
	
	theDic = stubs_dic_values['PREFS_API_Record_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
			
	return True	
	
def Device_X_NDS_COM_Obj_PVRSettings_AutoStartGuardTimeOn_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_RECORD_AUTO_START_GUARD_TIME_ON,PREFS_API_RECORD_AUTO_START_GUARD_TIME_OFF]
	
	theDic = stubs_dic_values['PREFS_API_Record_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
			
	return True	
	
def Device_X_NDS_COM_Obj_PVRSettings_SeriesBooking_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_RECORD_SINGLE_CHANNEL_SERIES_BOOKING_FLAG_ON,PREFS_API_RECORD_SINGLE_CHANNEL_SERIES_BOOKING_FLAG_OFF]
	
	theDic = stubs_dic_values['PREFS_API_Record_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
			
	return True	
	
def Device_X_NDS_COM_Obj_AVSettings_AudioDescriptionFlag_Get_Decision_Rule(stubs_dic_values):
	legal_values = [1, 2]
	
	theDic = stubs_dic_values['PREFS_API_UI_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
		
	return True
	
def Device_X_NDS_COM_Obj_EPGSettings_TVGuideBackground_Get_Decision_Rule(stubs_dic_values):
	legal_values = [1, 2]
	
	theDic = stubs_dic_values['PREFS_API_UI_GetPropUint32']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_values:
			return False
		
	return True
	
def Device_X_NDS_COM_Obj_LAN_u_ConnectionStatus_Get_Decision_Rule(stubs_dic_values):
	legal_connection_values = [SPM_API_NETWORK_CONNECTION_UNDEF,
							   SPM_API_NETWORK_CONNECTION_DOWN,
							   SPM_API_NETWORK_CONNECTION_10_FULL_DUPLEX,
							   SPM_API_NETWORK_CONNECTION_10_HALF_DUPLEX,
							   SPM_API_NETWORK_CONNECTION_100_FULL_DUPLEX,
							   SPM_API_NETWORK_CONNECTION_100_HALF_DUPLEX]
	
	theDic = stubs_dic_values['SPM_API_Network_GetConnectionStatus']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_value' and  p not in legal_connection_values:
			return False
		
	return True
							   
							   

def Device_X_NDS_COM_Obj_HardDisk_u_Manufacturer_Get_Decision_Rule(stubs_dic_values):
	legal_type_values = [PDM_DEVICES_DeviceTypeUSBStorage,
					PDM_DEVICES_DeviceTypeUSB_HID,
                    PDM_DEVICES_DeviceTypeESATA,
					PDM_DEVICES_DeviceTypeSATA]
	
	theDic = stubs_dic_values['PDM_FS_GetPrimaryDevice']
	for param_dic in theDic['PARAMS']:
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(param_dic['VALUE']):
			return False
	
	theDic = stubs_dic_values['PDM_DEVICES_GetType']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'type' and  p not in legal_type_values:
			return False
		else :
			device_type = p
	
	#if the type is legal, check the status of PDM_DEVICES_USBGetInfo
	if device_type == PDM_DEVICES_DeviceTypeUSBStorage or device_type == PDM_DEVICES_DeviceTypeUSB_HID:
		theDic = stubs_dic_values['PDM_DEVICES_USBGetInfo']
		for param_dic in theDic['PARAMS']:
			if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(param_dic['VALUE']):
				return False
	else :
		theDic = stubs_dic_values['PDM_DEVICES_GetWWNString']
		for param_dic in theDic['PARAMS']:
			if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(param_dic['VALUE']):
				return False
	
	return True
		
	
	
	
	
def Device_X_NDS_COM_Obj_HDMI_CurrentResolution_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_AUTOMATIC,
				    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576I,
				    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P,  
				    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720I,
				    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P,
				    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P,
				    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I]
	theDic = stubs_dic_values['PREFS_API_TERMINAL_GetHDResolutionOutput']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'l_hd_resolution_output' and  p not in legal_values:
			return False
		
	return True

def Device_X_NDS_COM_Obj_LED_u_State_Get_Decision_Rule(stubs_dic_values):
	legal_values = [PDM_FP_STATE_OFF,
				    PDM_FP_STATE_ON,
					PDM_FP_STATE_RED,
					PDM_FP_STATE_GREEN,
					PDM_FP_STATE_ORANGE,
					PDM_FP_STATE_YELLOW,
					PDM_FP_STATE_BLUE,
					PDM_FP_STATE_AMBER]

	theDic = stubs_dic_values['PDM_FP_GetNumIndicators']
	for param_dic in theDic['PARAMS']:
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(param_dic['VALUE']):
			return False

	theDic = stubs_dic_values['PDM_FP_GetState']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'state' and  p not in legal_values:
			return False
		
	return True

def Device_X_NDS_COM_Obj_RFTuner_u_Status_Get_Decision_Rule(stubs_dic_values):
	legal_values = [SPM_API_FRONTEND_SIGNALSTATUS_LOCKED,
					SPM_API_FRONTEND_SIGNALSTATUS_UNLOCKED]
	
	theDic = stubs_dic_values['SPM_API_FrontEnd_GetStatus']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'statusHandle' and  p not in legal_values:
			return False

	legal_values = [SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_STRENGTH,    
				    SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_STATUS,
				    SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_QUALITY,
				    SPM_API_FRONTEND_STATUS_PROPID_NETWORK_ID,
				    SPM_API_FRONTEND_STATUS_PROPID_TRANSPORT_STREAM,
				    SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_STRENGTH_PERCENTAGE,
				    SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_QUALITY_PERCENTAGE,
				    SPM_API_FRONTEND_STATUS_PROPID_NETWORK_STATUS,
				    SPM_API_FRONTEND_STATUS_PROPID_FREQUENCY,
				    SPM_API_FRONTEND_STATUS_PROPID_POLARIZATION]

	theDic = stubs_dic_values['SPM_API_FrontEnd_GetStatusProp']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		#we now have default values! No longer returning error
		#if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			#return False
		if param_dic['PARAM_NAME'] == 'value' and  p not in legal_values:
			return False
			
	return True
	

def Device_DeviceInfo_DeviceStatus_Get_Decision_Rule(stubs_dic_values):
	#GetParam fails on this parameter if 'SPM_API_System_GetPvrState' returns a status other than OK or if
	#the out parameter 'pvrState' has the value SPM_API_SYSTEM_PVR_STATE_UNDEF of SPM_API_SYSTEM_PVR_STATE_LAST_VALUE
	theDic = stubs_dic_values['SPM_API_System_GetPvrState']
	for param_dic in theDic['PARAMS']:
		if isinstance(param_dic['VALUE'], list):
			p =  param_dic['VALUE'][0]
		else :
			p =  param_dic['VALUE']
		if param_dic['PARAM_NAME'] == 'RETURN' and not FUSION_STATUS_IsOk(p):
			return False
		if param_dic['PARAM_NAME'] == 'pvrState' and (p == SPM_API_SYSTEM_PVR_STATE_UNDEF or p == SPM_API_SYSTEM_PVR_STATE_LAST_VALUE):
			return False
		
	return True

	
			
	
