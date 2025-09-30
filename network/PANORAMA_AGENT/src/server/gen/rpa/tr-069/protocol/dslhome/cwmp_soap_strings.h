/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/cwmp_soap_strings.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _CWMP_SOAP_STRINGS_H_
#define _CWMP_SOAP_STRINGS_H_

#include <xml/rg_xml.h>
/* Strings definitions.
 * The general rule is that all outgoing messages should contain name space
 * identifiers, while name spaces are ignored on all incoming messages.
 * To support WT-121v2 (actually the defined schema), only global elements
 * contains name spaces.
 * Strings are defined here without thier name space prefix. To use them with
 * name space - SOAP_NS or CWMP_NS macros should be used.
 */

/* !!! NOTE: We have changed the name spaces of the SOAP/CWMP message to match
 * the name spaces used by the D-Link router */
#define SOAP_NS(str) "SOAP-ENV:" str
#define CWMP_NS(str) "cwmp:" str

/* General SOAP Envelope strings */
#define SOAP_ENVELOPE "Envelope"
#define SOAP_HEADER "Header"
#define SOAP_BODY "Body"

#define SOAP_NS_NS "xmlns"
#define SOAP_NS_NAME SOAP_NS_NS ":SOAP-ENV"
#define SOAP_NS_VALUE "http://schemas.xmlsoap.org/soap/envelope/"
#define SOAP_ENCODING_NS "SOAP-ENC"
#define SOAP_ENCODING_NAME SOAP_NS_NS ":" SOAP_ENCODING_NS
#define SOAP_ENCODING_VALUE "http://schemas.xmlsoap.org/soap/encoding/"
#define SOAP_ENCODING_STYLE_NAME SOAP_NS("encodingStyle")
#define CWMP_NS_NAME SOAP_NS_NS ":cwmp"
#define CWMP_NS_VALUE "urn:dslforum-org:cwmp-1-0"
#define SOAP_ARRAY_NS SOAP_ENCODING_NS ":Array"
#define SOAP_ARRAY_TYPE_NS SOAP_ENCODING_NS ":arrayType"

/* General CWMP type strings */
#define CWMP_TYPE_STRING "string"

/* General CWMP Envelope strings */
#define CWMP_ID "ID"
#define SOAP_MUST_UNDERSTAND "mustUnderstand"
#define CWMP_HOLD_REQUESTS "HoldRequests"
#define CWMP_NO_MORE_REQUESTS "NoMoreRequests"

/* CWMP Fault strings */
#define SOAP_FAULT "Fault"
#define SOAP_FAULT_CODE "faultcode"
#define SOAP_FAULT_STR "faultstring"
#define SOAP_DETAIL "detail"
#define CWMP_FAULT "Fault"
#define CWMP_FAULT_CODE "FaultCode"
#define CWMP_FAULT_STR "FaultString"
#define CWMP_SET_PARAMETER_VALUE_FAULT "SetParameterValuesFault"
#define CWMP_PARAMETER_NAME "ParameterName"

/* Inform */
#define CWMP_INFORM "Inform"
#define CWMP_DEVICE_ID "DeviceId"
#define CWMP_EVENT "Event"
#define CWMP_EVENT_STRUCT "EventStruct"
#define CWMP_EVENT_CODE "EventCode"
#define CWMP_CURRENT_TIME "CurrentTime"
#define CWMP_RETRY_COUNT "RetryCount"
#define CWMP_MANUFACTURER "Manufacturer"
#define CWMP_OUI "OUI"
#define CWMP_PRODUCT_CLASS "ProductClass"
#define CWMP_SERIAL_NUMBER "SerialNumber"
#define CWMP_MAX_ENVELOPES "MaxEnvelopes"
#define CWMP_UNKNOWN_TIME_VALUE "0001-01-01T00:00:00Z"

/* InformResponse */
#define CWMP_INFORM_RESPONSE "InformResponse"

/* ScheduleInform */
#define CWMP_SCHEDULE_INFORM "ScheduleInform"

/* ScheduleInformResponse */
#define CWMP_SCHEDULE_INFORM_RESPONSE "ScheduleInformResponse"

/* GetRPCMethods */
#define CWMP_GET_RPC_METHODS "GetRPCMethods"

/* GetRPCMethodsResponse */
#define CWMP_GET_RPC_METHODS_RESPONSE "GetRPCMethodsResponse"
#define CWMP_METHOD_LIST "MethodList"

/* SetParameterValues */
#define CWMP_SET_PARAMETER_VALUES "SetParameterValues"
#define CWMP_PARAMETER_LIST "ParameterList"
#define CWMP_PARAMETER_VALUE_STRUCT "ParameterValueStruct"
#define CWMP_NAME "Name"
#define CWMP_VALUE "Value"
#define CWMP_PARAMETER_KEY "ParameterKey"

/* SetParameterValuesResponse */
#define CWMP_SET_PARAMETER_VALUES_RESPONSE "SetParameterValuesResponse"
#define CWMP_STATUS "Status"

/* GetParameterValues */
#define CWMP_GET_PARAMETER_VALUES "GetParameterValues"
#define CWMP_PARAMETER_NAMES "ParameterNames"

/* GetParameterValuesResponse */
#define CWMP_GET_PARAMETER_VALUES_RESPONSE "GetParameterValuesResponse"

/* GetParameterNames */
#define CWMP_GET_PARAMETER_NAMES "GetParameterNames"
#define CWMP_PARAMETER_PATH "ParameterPath"
#define CWMP_NEXT_LEVEL "NextLevel"

/* GetParameterNamesResponse */
#define CWMP_GET_PARAMETER_NAMES_RESPONSE "GetParameterNamesResponse"
#define CWMP_PARAMETER_INFO_STRUCT "ParameterInfoStruct"
#define CWMP_WRITABLE "Writable"

/* SetParameterAttributes */
#define CWMP_SET_PARAMETER_ATTRIBUTES "SetParameterAttributes"
#define CWMP_SET_PARAMETER_ATTRIBUTES_STRUCT "SetParameterAttributesStruct"
#define CWMP_NOTIFICATION_CHANGE "NotificationChange"
#define CWMP_NOTIFICATION "Notification"
#define CWMP_ACCESS_LIST_CHANGE "AccessListChange"
#define CWMP_ACCESS_LIST "AccessList"

/* SetParameterAttributesResponse */
#define CWMP_SET_PARAMETER_ATTRIBUTES_RESPONSE "SetParameterAttributesResponse"

/* GetParameterAttributes */
#define CWMP_GET_PARAMETER_ATTRIBUTES "GetParameterAttributes"
#define CWMP_PARAMETER_ATTRIBUTE_STRUCT "ParameterAttributeStruct"

/* GetParameterAttributesResponse */
#define CWMP_GET_PARAMETER_ATTRIBUTES_RESPONSE "GetParameterAttributesResponse"

/* AddObject */
#define CWMP_ADD_OBJECT "AddObject"
#define CWMP_OBJECT_NAME "ObjectName"

/* AddObjectResponse */
#define CWMP_ADD_OBJECT_RESPONSE "AddObjectResponse"
#define CWMP_INSTANCE_NUMBER "InstanceNumber"

/* DeleteObject */
#define CWMP_DELETE_OBJECT "DeleteObject"

/* DeleteObjectResponse */
#define CWMP_DELETE_OBJECT_RESPONSE "DeleteObjectResponse"

/* Upload/Download */
#define CWMP_UPLOAD "Upload"
#define CWMP_DOWNLOAD "Download"
#define CWMP_COMMAND_KEY "CommandKey"
#define CWMP_URL "URL"
#define CWMP_USERNAME "Username"
#define CWMP_PASSWORD "Password"
#define CWMP_FILE_TYPE "FileType"
#define CWMP_DELAY_SECONDS "DelaySeconds"
#define CWMP_FILE_SIZE "FileSize"
#define CWMP_TARGET_FILE_NAME "TargetFileName"

/* UploadResponse/DownloadResponse */
#define CWMP_UPLOAD_RESPONSE "UploadResponse"
#define CWMP_DOWNLOAD_RESPONSE "DownloadResponse"
#define CWMP_START_TIME "StartTime"
#define CWMP_COMPLETE_TIME "CompleteTime"
#define CWMP_UNKNOWN_TIME "0001-01-01T00:00:00Z"

/* Reboot */
#define CWMP_REBOOT "Reboot"

/* RebootResponse */
#define CWMP_REBOOT_RESPONSE "RebootResponse"

/* FactoryReset */
#define CWMP_FACTORY_RESET "FactoryReset"

/* FactoryResetResponse */
#define CWMP_FACTORY_RESET_RESPONSE "FactoryResetResponse"

/* TransferComplete */
#define CWMP_TRANSFER_COMPLETE "TransferComplete"
#define CWMP_FAULT_STRUCT "FaultStruct"

/* TransferCompleteResponse */
#define CWMP_TRANSFER_COMPLETE_RESPONSE "TransferCompleteResponse"

/* AutonomousTransferComplete */
#define CWMP_AUTONOMOUS_TRANSFER_COMPLETE "AutonomousTransferComplete"

/* AutonomousTransferCompleteResponse */
#define CWMP_AUTONOMOUS_TRANSFER_COMPLETE_RESPONSE \
	"AutonomousTransferCompleteResponse"

/* X_JUNGO_COM_RGCommand */
#define CWMP_X_JUNGO_COM_RGCOMMAND "X_JUNGO_COM_RGCommand"
#define CWMP_RGCOMMAND "RGCommand"

/* X_JUNGO_COM_RGCommandResponse */
#define CWMP_X_JUNGO_COM_RGCOMMAND_RESPONSE "X_JUNGO_COM_RGCommandResponse"
#define CWMP_RESULT "Result"

/* GetOptions */
#define CWMP_GET_OPTIONS "GetOptions"
	
#define CWMP_GET_OPTIONS_RESPONSE "GetOptionsResponse"
#define CWMP_OPTION_STRUCT "OptionStruct"
#define CWMP_OPTION_LIST "OptionList"

#define CWMP_OPTION_NAME "OptionName"
#define CWMP_VOUCHER_SN "VoucherSN"
#define CWMP_STATE "State"
#define CWMP_MODE "Mode"
#define CWMP_START_DATE "StartDate"
#define CWMP_EXPIRATION_DATE "ExpirationDate"
#define CWMP_IS_TRANSFERABLE "IsTransferable"

/* SetVouchers */
#define CWMP_SET_VOUCHERS "SetVouchers"
#define CWMP_VOUCHER_LIST "VoucherList"
#define CWMP_SET_VOUCHERS_RESPONSE "SetVouchersResponse"

#define CWMP_OPTION "Option"
#define CWMP_OPTION_IDENT "OptionIdent"
#define CWMP_OPTION_DESC "OptionDesc"
#define CWMP_DURATION "Duration"
#define CWMP_DURATION_UNITS "DurationUnits"
#define CWMP_TRANSFERABLE "Transferable"

#define CWMP_OBJECT "Object"
#define CWMP_SIGNATURE "Signature"

#define START_TAG(tag, attributes) "<" tag attributes ">"
#define END_TAG(tag) "</" tag ">\n"
#define EMPTY_TAG(tag) "<" tag "/>\n"
#define ATTRIBUTE(name, value) " " name "=\"" value "\""
#define SIMPLE_TAG(name, attributes, value) \
	"<" name attributes ">" value "</" name ">\n"
#define FULL_TAG(name, attributes, value) \
	START_TAG(name, attributes) value END_TAG(name)

#define CWMP_SOAP_ARRAY_FULL_TAG(name, base_type, length, content) \
	FULL_TAG(name, ATTRIBUTE(SOAP_ARRAY_TYPE_NS, base_type "[" length "]"), \
	content)

#define SOAP_ENVELOPE_TAG(content) \
	FULL_TAG(SOAP_NS(SOAP_ENVELOPE), \
	ATTRIBUTE(SOAP_NS_NAME, SOAP_NS_VALUE) \
	ATTRIBUTE(SOAP_ENCODING_NAME, SOAP_ENCODING_VALUE) \
	ATTRIBUTE(CWMP_NS_NAME, CWMP_NS_VALUE) \
	ATTRIBUTE(XML_XSI_NAME, XML_XSI_URL) \
	ATTRIBUTE(XML_XSD_NAME, XML_XSD_URL), \
		content)

#define SOAP_FULL_ENVELOPE(content) \
	XML_DECL "\n" \
	SOAP_ENVELOPE_TAG( \
	EMPTY_TAG(SOAP_NS(SOAP_HEADER)) \
	FULL_TAG(SOAP_NS(SOAP_BODY), ATTRIBUTE(SOAP_ENCODING_STYLE_NAME, SOAP_ENCODING_VALUE), \
		"\n\n" content) \
	)

#define CWMP_PARAM_VALUE_STRUCT(name, type, value) "\n" \
	FULL_TAG(CWMP_PARAMETER_VALUE_STRUCT, "", \
	SIMPLE_TAG(CWMP_NAME, "", name) \
	SIMPLE_TAG(CWMP_VALUE, ATTRIBUTE(XML_TYPE, type), value) \
	)

#endif
