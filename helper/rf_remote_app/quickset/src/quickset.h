/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  Quickset
*  File Name           :  quickset.h
*  Author              :  Uvaraja Pandian
*
*  Description         :  Interface between the quickset library function and rf remote app.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef QUICKSET_H_
#define QUICKSET_H_

#define QS_MAX_DEVICE_TYPE_SUPPORTED 5

/* referred from QSP_get_available_devices libray function header comments, keeping MAX_NO_OF_DEVICES as 16 */
#define MAX_NO_OF_DEVICES           16

/*****************************************************************************
* Function Name :   QUICKSET_Start
* Description   :   Function to start the quickset feature with the given
*                   configuration path.
* Parameters    :   QS_STRING config_path - Path of the config file
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_Start(_in_ QS_STRING config_path);

/*****************************************************************************
* Function Name :   QUICKSET_Stop
* Description   :   Function to stop the quickset feature.
* Parameters    :   Nothing
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_Stop(void);

/*****************************************************************************
* Function Name :   QUICKSET_GetSession
* Description   :   Function to get the session from quickset.
* Parameters    :   QS_DB_MODE mode - The mode could be Local/Online
*                   QS_SESSION_HANDLE *uei_session - Out variable to get the session.
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_GetSession(_in_ QS_DB_MODE mode, _out_ QS_SESSION_HANDLE *uei_session);

/*****************************************************************************
* Function Name :   QUICKSET_ReleaseSession
* Description   :   Function to release the session acquired using the GetSession method.
* Parameters    :   QS_SESSION_HANDLE uei_session - Session handle
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_ReleaseSession(_in_ QS_SESSION_HANDLE uei_session);

/*****************************************************************************
* Function Name :   QUICKSET_GetDBVersion
* Description   :   Function to get the DB version.
* Parameters    :   QS_DB_MODE mode - The mode could be Local/Online
*                   QS_UINT32 version_len - max length of the destination buffer
*                   QS_STRING db_version - Out variable to get the db version.
*                   Memory should be allocated by the user. Max string length is QS_MAX_DB_STRING_LENGTH.
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_GetDBVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING db_version);

/*****************************************************************************
* Function Name :   QUICKSET_GetVersion
* Description   :   Function to get the quickset library version.
* Parameters    :   QS_DB_MODE mode - The mode could be Local/Online
*                   QS_UINT32 version_len - max length of the destination buffer
*                   QS_STRING db_version - Out variable to get the library version.
*                   Memory should be allocated by the user. Max string length is QS_MAX_DB_STRING_LENGTH.
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_GetVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING qs_version);

/*****************************************************************************
* Function Name :   QUICKSET_DoAutoDiscovery
* Description   :   Function to do the auto discovery.
* Parameters    :   QS_SESSION *qs_session - Session
*                   QS_AUTO_DISCOVERY *discovery_data - Discovered info will be stored.
*                   QS_UINT32 *data_length - Data length
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_DoAutoDiscovery(_in_ QS_SESSION *qs_session,
                                            _out_ QS_AUTO_DISCOVERY *discovery_data, _out_ QS_UINT32 *data_length);

/*****************************************************************************
* Function Name :   QUICKSET_AddDevice
* Description   :   Function to add the device to the QS, this will invoke the QS CB.
* Parameters    :   QS_SESSION *qs_session - Session
*                   QS_DEVICE_INFO *device_info - Device to be added.
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_AddDevice(_in_ QS_SESSION *qs_session,
                                        _in_ QS_DEVICE_INFO *device_info);

/*****************************************************************************
* Function Name :   QUICKSET_GetAvailableDeviceType
* Description   :   Function to get the available device type from the quickset library.
*                   Memory should be freed by the caller.
* Parameters    :   QS_SESSION *qs_session - Session
*                   QS_DEVICE_TYPE **device_type_name - Device type fetched from the library.
*                   QS_UINT32 *count - Maximum list fetched.
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_GetAvailableDeviceType(_in_ QS_SESSION *qs_session,
                                                    _out_ QS_DEVICE_TYPE **device_type_name,
                                                    _out_ QS_UINT32 *count);

/*****************************************************************************
* Function Name :   QUICKSET_GetAvailableBrandListType
* Description   :   Function to get the available brand list type from the quickset library.
*                   Memory should be freed by the caller.
* Parameters    :   QS_SESSION *qs_session - Session
*                   QS_BRAND_LIST_TYPE **list_type - Brands list type fetched from the library.
*                   QS_UINT32 *count - Maximum list fetched.
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_GetAvailableBrandListType(_in_ QS_SESSION *qs_session,
                                                        _out_ QS_BRAND_LIST_TYPE **list_type,
                                                        _out_ QS_UINT32 *count);

/*****************************************************************************
* Function Name :   QUICKSET_PrepareBrandInfo
* Description   :   Function to get the available brand infomration for the given filter string.
*                   Memory should be freed by the caller.
* Parameters    :   QS_SESSION *qs_session - Session
*                   QS_BRAND_LIST_TYPE brand_list_type - Brand list
*                   QS_STRING filter_str - Filter string
*                   QS_BRAND_INFO **brand_info - Brand Info list
*                   QS_UINT32 *total_brand_count - Total brand count.
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_PrepareBrandInfo(_in_ QS_SESSION *qs_session,
                                        _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                        _in_ QS_STRING filter_str,
                                        _out_ QS_BRAND_INFO **brand_info,
                                        _out_ QS_UINT32 *total_brand_count);

/*****************************************************************************
* Function Name :   QUICKSET_SetRegion
* Description   :   Function to set the locale region for which this feature to be used.
* Parameters    :   QS_DB_MODE mode - DB Mode
*                   QS_STRING region - Region
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_SetRegion(_in_ QS_DB_MODE mode, _in_ QS_STRING region);

/*****************************************************************************
* Function Name :   QUICKSET_GetTestKey
* Description   :   Function to get test key to validate in TV.
* Parameters    :   QS_SESSION *qs_session - Session
*                   QS_UINT8 firstkey - fetch test key first time or validation iterations
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_GetTestKey(_in_ QS_SESSION *qs_session, _in_ QS_UINT8 firstkey);

/*****************************************************************************
* Function Name :   QUICKSET_ReportKeyValidationResult
* Description   :   Function to updtet key validation result in quickset libray.
* Parameters    :   QS_SESSION *qs_session - Session
*                   QS_BOOL result - Restul TRUE or FALSE
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_ReportKeyValidationResult(_in_ QS_SESSION *qs_session, _in_ QS_BOOL result);

/*****************************************************************************
* Function Name :   QUICKSET_OSMSendCodeset
* Description   :   Function to send OSM codeset to remote.
* Parameters    :   QS_SESSION *qs_session - Session
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_OSMSendCodeset(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   QUICKSET_OSMGetCurrentCodeset
* Description   :   Function to get current OSM codeset from quickset library.
* Parameters    :   QS_SESSION *qs_session - Session
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_OSMGetCurrentCodesetName(_in_ QS_SESSION *qs_session,QS_INT8 *osm_cur_codesetname);

/*****************************************************************************
* Function Name :   QUICKSET_OSMLookupforSelectedBrand
* Description   :   Function to do OSM lookup in the given brand.
* Parameters    :   QS_SESSION *qs_session - Session
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_OSMLookupforSelectedBrand(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   ConvertOSMKeyTypeEnumToString
* Description   :   Function to convert test key to string.
* Parameters    :   QS_UINT32 test_key - test key value
* Changes       :
* Returns       :   Returns the string of test key.
*****************************************************************************/
QS_STRING ConvertOSMKeyTypeEnumToString(_in_ QS_UINT32 test_key);

/*****************************************************************************
* Function Name :   QUICKSET_RemoveDevice
* Description   :   Function to removed the added device.
* Parameters    :   QS_SESSION *qs_session - Session
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_RemoveDevice(_in_ QS_SESSION *session);

/*****************************************************************************
* Function Name :   QUICKSET_Reset
* Description   :   Function to Reset the quickset feature.
* Parameters    :   Nothing
* Changes       :
* Returns       :   Returns the quickset error code.
*****************************************************************************/
QS_INTERNAL_STATUS QUICKSET_Reset(void);

#endif /* !QUICKSET_H_ */

