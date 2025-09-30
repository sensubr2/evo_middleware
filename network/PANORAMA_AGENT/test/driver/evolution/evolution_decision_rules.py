from evolution_params import PARAMS
from evo.status import *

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


