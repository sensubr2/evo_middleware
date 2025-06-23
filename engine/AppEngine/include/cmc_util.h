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
*  Task/Module Name    :  Utilities file for CMC components                   *
*  File Name           :  cmc_util.h                                          *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for CMC Module.                          *
*                      :                                                      *
******************************************************************************/
#ifndef _CMC_UTIL_H_
#define _CMC_UTIL_H_

/*****************************************************************************
*
* Function Name :   ENGAPICmcUtilGetDVBQuadrupletFromSysLocator
* Description   :   Function to get the DVB Quadruplet from System Locator.
* Parameters    :   _in_  SYSTEMLOCATOR_Handle sys_handle - The handle of the locator
*                   _out_ DVB_EVENT_REF *event_ref - DVB event reference
*
* Returns       :   STATUS - OK if locator properties are returned from System
*                                  Locator with status as SYSTEMLOCATOR_STATUS_OK.
*                            ERROR if input parameters are invalid or
*                                  status returned from System Locator is not
*                                  SYSTEMLOCATOR_STATUS_OK.
*
*****************************************************************************/
STATUS ENGAPICmcUtilGetDVBQuadrupletFromSysLocator(_in_ const SYSTEMLOCATOR_Handle sys_handle,
    _out_ DVB_EVENT_REF *event_ref);

/*****************************************************************************
*
* Function Name :   ENGAPICmcUtilGetDVBTripletFromSysLocator
* Description   :   Function to get the DVB Triplet from System Locator.
* Parameters    :   _in_  SYSTEMLOCATOR_Handle sys_handle - The handle of the locator
*                   _out_ SERVICE_REF *svc_ref - DVB Service reference
*
* Returns       :   STATUS - OK if locator properties are returned from System
*                                  Locator with status as SYSTEMLOCATOR_STATUS_OK.
*                            ERROR if input parameters are invalid or
*                                  status returned from System Locator is not
*                                  SYSTEMLOCATOR_STATUS_OK.
*
*****************************************************************************/
STATUS ENGAPICmcUtilGetDVBTripletFromSysLocator(_in_ const SYSTEMLOCATOR_Handle sys_handle,
    _out_ SERVICE_REF *svc_ref);

/*****************************************************************************
*
* Function Name :   ENGAPICmcUtilGetCByteArrayFromSysLocator
* Description   :   Function to get the C Byte Array from System Locator.
* Parameters    :   _in_ SYSTEMLOCATOR_Handle sys_loc_handle - The handle of the locator
*                   _in_ USHORT locator_property_id - The property identifier of System Locator
*                   _in_ USHORT max_len - maximum length of the returned array
*                   _out_USHORT *out_buffer - output buffer, where the data is copied.
*
* Returns       :   STATUS - OK if C byte array is returned from System Locator
*                                  with status as SYSTEMLOCATOR_STATUS_OK.
*                            ERROR if input parameters are invalid or
*                                  the status from the System Locator returned
*                                  is not SYSTEMLOCATOR_STATUS_OK.
*
*****************************************************************************/
STATUS ENGAPICmcUtilGetCByteArrayFromSysLocator(_in_ SYSTEMLOCATOR_Handle sys_loc_handle,
    _in_ ULONG locator_property_id, _in_ ULONG max_len, _out_ UBYTE *out_buffer);

/*****************************************************************************
*
* Function Name : ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet
* Description   :    Function to create a system locator handle from
*                            DVB Quadruplet.
* Parameters    :  _in_ SYSTEMLOCATOR_Protocol protocol_type -
*                           System locator protocol type
*                         _in_ USHORT on_id - Original Network Id
*                         _in_ USHORT ts_id - Transport Stream Id
*                         _in_ USHORT on_id - Service Id
*                         _in_ USHORT evt_id - Event Id
*                         _out_ SYSTEMLOCATOR_Handle sys_handle -
*                               The handle of System Locator
*
* Returns       :     OK, if sys_handle is got from DVB Quadruplet.
*                              ERROR, otherwise.
*
*****************************************************************************/
STATUS ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet(_in_ SYSTEMLOCATOR_Protocol protocol_type,
    _in_ USHORT on_id, _in_ USHORT ts_id, _in_ USHORT svc_id, _in_ USHORT evt_id,
    _out_ SYSTEMLOCATOR_Handle *sys_handle);

/*****************************************************************************
*
* Function Name : ENGAPICmcUtilCreateSysLocFromStr
* Description   :    Function to create a system locator handle from a String
* Parameters    :  _in_ SYSTEMLOCATOR_Propid property_id -
*                           System locator property Id
*                         _in_ UBYTE *prop_str - Property String
*                         _in_ SYSTEMLOCATOR_Type loc_type -system locator type
*                         _in_ SYSTEMLOCATOR_Protocol loc_protocol - Locator Protocol
*                         _out_ SYSTEMLOCATOR_Handle *handle -
*                               The handle of System Locator
*
* Returns       :   OK, if sys_handle is got from a String.
*                              ERROR, otherwise.
*
*****************************************************************************/
STATUS ENGAPICmcUtilCreateSysLocFromStr(_in_ SYSTEMLOCATOR_Propid property_id,
    _in_ UBYTE *prop_str, _in_ SYSTEMLOCATOR_Type loc_type,
    _in_ SYSTEMLOCATOR_Protocol loc_protocol, _out_ SYSTEMLOCATOR_Handle *sys_handle);

/*****************************************************************************
*
* Function Name :   ENGAPICmcUtilGetCByteArrayFromSystemString
* Description   :   Function to convert System string to Plain string.
*
* Parameters    :   _in_ SYSTEMSTRING_Handle data - System string handle
*                   out_ UBYTE *out_data - pointer to data which to which
*                               plain string need to be copied
*                   _in_ ULONG max_len - Maximum length of the out_data
*
* Returns       :   OK, if byte array is retrieved successfully.
*
*****************************************************************************/

STATUS ENGAPICmcUtilGetCByteArrayFromSystemString(
    _in_ SYSTEMSTRING_Handle handle, _out_ UBYTE *out_data, _in_ ULONG max_len);

/*****************************************************************************
*
* Function Name : ENGAPICmcUtilCreateSystemString
* Description   :    Function to create a system string handle from a String
* Parameters    :  _in_ UBYTE *encoded_string - UFT8 encoded string
*                         _in_ UBYTE *iso639 - language string
*                         _in_ USHORT len -encoded string length
*                         _out_ SYSTEMSTRING_Handle *handle -The handle of System String
*
* Returns       :   OK, if handle is got from a String. ERROR, otherwise.
*
*****************************************************************************/
STATUS ENGAPICmcUtilCreateSystemString(_in_ UBYTE *encoded_string,
    _in_ UBYTE *iso639,_in_ USHORT len,  _out_ SYSTEMSTRING_Handle *handle);

/*****************************************************************************
*
* Function Name : ENGAPICmcUtilGetUtf8SystemStringFromDvbString
* Description   :    Function to create a UTF8 system string from a DVB String
* Parameters    :  _in_ UBYTE *encoded_string - DVB encoded string
*                         _out_ SYSTEMSTRING_Handle *handle -The handle of UTF8 System String
*
* Returns       :   OK, if handle is got from a String. ERROR, otherwise.
*
*****************************************************************************/
STATUS ENGAPICmcUtilGetUtf8SystemStringFromDvbString(_in_ UBYTE *encoded_string,
    _out_ SYSTEMSTRING_Handle *handle);

/*******************************************************************************
 *
 *  Function Name : CMC_UTIL_ConvertHexStringToByteArray
 *  Description      : This function converts a HEX string to a byte array.
 *  Parameters      : _in_       hex_string      - Pointer to the stream of hex string.
 *                         _in_       hex_string_len - Number of bytes to be converted .
 *                         _out_     byte_array      - Pointer to store the converted byte string.
 *                         _in_       byte_array_len - Number of bytes pointed by byte_array.
 *
 *  Changes         : None
 *  Returns          : None
 ******************************************************************************/
void CMC_UTIL_ConvertHexStringToByteArray(_in_ UBYTE *hex_string,
    _in_ USHORT hex_string_len, _out_ UBYTE *byte_array, _in_ USHORT byte_array_len);

/*******************************************************************************
 *
 *  Function Name : CMC_UTIL_ConvertBytesToHexString
 *  Description      : This function converts a stream of bytes to a HEX string equivalent
 *  Parameters     : _in_       byte_array      - Pointer to the stream of bytes.
 *                        _in_       byte_array_len - Number of bytes to be converted .
 *                        _in_out_ hex_string       - Pointer to store the converted HEX string.
 *                        _in_       hex_string_len  - Number of bytes pointed by hex_string
 *
 *  Changes        : None
 *  Returns         : None
 ******************************************************************************/
void CMC_UTIL_ConvertBytesToHexString(_in_ UBYTE *byte_array, _in_ ULONG byte_array_len,
                             _out_ UBYTE *hex_string, _in_ ULONG hex_string_len);

/*******************************************************************************
 *
 *  Function Name : ENGAPICmcUtilRemoveControlChar
 *  Description      : This function remove charcters which can cause JSON errors.
 *                    *dest_string should be NULL on input.
 *                    *dest_string has to be freed by caller using APIFree()
 *  Parameters     : _in_   encoded_string        - Input DVB string.
 *                        _out_ dest_string       - Returned string. Freed by caller.
 *
 *  Changes        : None
 *  Returns         : STATUS - OK if the conversion was successful; ERROR otherwise.
 ******************************************************************************/
STATUS ENGAPICmcUtilRemoveControlChar(_in_ UBYTE *encoded_string, _out_ UBYTE **dest_string);


/*******************************************************************************
 *
 *  Function Name : ENGAPICmcUtilGetUtf8StringFromDvbString
 *  Description      : This function converts a DVB string to UTF-8 format.
 *  Parameters     : _in_   dvb_string        - Input DVB string.
 *                        _out_ utf8_string       - Cnverted UTF-8 string.
 *                        _out_ utf8_str_length - Length of the converted UTF-8 string.
 *
 *  Changes        : None
 *  Returns         : STATUS - OK if the conversion was successful; ERROR otherwise.
 ******************************************************************************/

STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(_in_ UBYTE *dvb_string, _out_ UBYTE **utf8_string,
    _out_ ULONG *utf8_str_length);

/*******************************************************************************
 *
 *  Function Name    : ENGAPICmcUtilGetLangStrFromSysLang
 *  Description      : This function will Parse the Language System string & will
 *                         return the pointer to the Language string.
 *  Parameters       : _in_   syslang_handle - Input System lang string.
 *                     _out_  lang_string - Converted language string.
 *
 *  Returns          : STATUS - OK if the lang is extracted from system lang
 *                         string successfully; ERROR otherwise.
 ******************************************************************************/
STATUS ENGAPICmcUtilGetLangStrFromSysLang(
                _in_ SYSTEMLANG_ISO639 syslang_handle, _out_ UBYTE * lang_string);

/*******************************************************************************
 *
 *  Function Name : ENGAPICmcUtilGetAsciiStringFromDvbString
 *  Description   : This function converts a DVB string to Ascii format.
 *  Parameters    : _in_   dvb_string        - Input DVB string.
 *                  _out_ ascii_string       - Cnverted Ascii string.
 *                  _out_ ascii_str_length - Length of the converted Ascii string.
 *
 *  Changes       : None
 *  Returns       : STATUS - OK if the conversion was successful; ERROR otherwise.
 ******************************************************************************/

STATUS ENGAPICmcUtilGetAsciiStringFromDvbString(_in_ UBYTE *dvb_string, _out_ UBYTE **ascii_string,
    _in_out_ USHORT *ascii_str_length);
#endif /* CMC_UTIL_H */

