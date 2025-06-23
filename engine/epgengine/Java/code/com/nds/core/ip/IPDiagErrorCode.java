/* ****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name		:
 *  Task/Module Name	:  Proj.com.nds.epg.ip
 *  File Name			:  IPDiagErrorCode.java
 *  Author				:  SHIV KEDIA
 *  Originated			:
 *  Description			: Contains all the IP Diagnostics error code grouped in different
 *  					   groups defines in IPDiagErrorGroupType.java
 *
 *
 ******************************************************************************/
package com.nds.core.ip;

/**
 * Interface representing the various diagnostics error codes received from
 * lower layer. Error codes are grouped into different error categories. The
 * following constants represents the errors that could be received from the
 * system based on the requested error group type {@see
 * com.nds.core.ip.IPDiagErrorGroupType}.
 */
public interface IPDiagErrorCode {

	/*
	 * The below Constants are Directly mapped to CORE diagnostics error code
	 * exposed to Engine
	 */

	/**
	 * Constants for the diagnostics Error codes
	 */

	/**
	 * OCT Acquisition error code base value
	 */
	public static final int OCT_ACQUISITION = 0x0100;

	/**
	 * OCT Acquisition error code OCT_ACQUISITION_UNSPECIFIED
	 */
	public static final int OCT_ACQUISITION_UNSPECIFIED = 0x0101;

	/**
	 * OCT Acquisition error code OCT_NOT_RECEIVED
	 */
	public static final int OCT_NOT_RECEIVED = 0x0102;

	/**
	 * OCT Acquisition error code DEFAULT_REGION_MISSING
	 */
	public static final int DEFAULT_REGION_MISSING = 0x0103;

	/**
	 * CONF_DOC Acquisition error code base value
	 */
	public static final int CONF_DOC_ACQUISITION = 0x0200;

	/**
	 * CONF_DOC Acquisition error code CONF_DOC_UNSPECIFIED
	 */
	public static final int CONF_DOC_UNSPECIFIED = 0x0201;

	/**
	 * CONF_DOC Acquisition error CONF_DOC_UNKNOWN
	 */
	public static final int CONF_DOC_UNKNOWN = 0x0202;

	/**
	 * CONF_DOC Acquisition error CONF_DOC_SERVER_UNREACHABLE
	 */
	public static final int CONF_DOC_SERVER_UNREACHABLE = 0x0203;

	/**
	 * CONF_DOC Acquisition error CONF_DOC_ACQUISITION_IN_PROGRESS
	 */
	public static final int CONF_DOC_ACQUISITION_IN_PROGRESS = 0x0204;

	/**
	 * Localisation error code base value
	 */
	public static final int LOCALISE = 0x0300;

	/**
	 * Localisation error code LOCALISE_UNSPECIFIED
	 */
	public static final int LOCALISE_UNSPECIFIED = 0x0301;

	/**
	 * Localisation error code LOCALISE_OIG_NOT_DEFINED
	 */
	public static final int LOCALISE_OIG_NOT_DEFINED = 0x0303;

	/**
	 * Localisation error code LOCALISE_SGW_NOT_DEFINED
	 */
	public static final int LOCALISE_SGW_NOT_DEFINED = 0x0304;

	/**
	 * Localisation error code LOCALISE_SRM_NOT_DEFINED
	 */
	public static final int LOCALISE_SRM_NOT_DEFINED = 0x0305;

	/**
	 * Localisation error code LOCALISE_XTVS_NOT_DEFINED
	 */
	public static final int LOCALISE_XTVS_NOT_DEFINED = 0x0306;

	/**
	 * Localisation error code LOCALISE_SWDWLD_NOT_DEFINED
	 */
	public static final int LOCALISE_SWDWLD_NOT_DEFINED = 0x0307;

	/**
	 * Localisation error code LOCALISE_SWDWLD_MCAST_NOT_DEFINED
	 */
	public static final int LOCALISE_SWDWLD_MCAST_NOT_DEFINED = 0x0308;

	/**
	 * Localisation error code LOCALISE_SI_GROUP_NOT_DEFINED
	 */
	public static final int LOCALISE_SI_GROUP_NOT_DEFINED = 0x0309;

	/**
	 * Localisation error code LOCALISE_EMM_GROUP_NOT_DEFINED
	 */
	public static final int LOCALISE_EMM_GROUP_NOT_DEFINED = 0x030a;

	/**
	 * OIG server error code base value
	 */
	public static final int OIG = 0x0400;

	/**
	 * OIG server error code OIG_UNSPECIFIED
	 */
	public static final int OIG_UNSPECIFIED = 0x0401;

	/**
	 * OIG server error code OIG_SERVER_UNREACHEABLE
	 */
	public static final int OIG_SERVER_UNREACHEABLE = 0x0402;

	/**
	 * OIG server error code OIG_OQTP_ERRORS
	 */
	public static final int OIG_OQTP_ERRORS = 0x0403;

	/**
	 * OIG server error code OIG_CATALOGUE_RESPONSE_ERROR
	 */
	public static final int OIG_CATALOGUE_RESPONSE_ERROR = 0x0404;

	/**
	 * OIG server error code OIG_CLASSIFICATION_LIST_ERROR
	 */
	public static final int OIG_CLASSIFICATION_LIST_ERROR = 0x0405;

	/**
	 * OIG server error code OIG_ASSET_LIST_ERROR
	 */
	public static final int OIG_ASSET_LIST_ERROR = 0x0406;

	/**
	 * OIG server error code OIG_ASSET_INFO_ERROR
	 */
	public static final int OIG_ASSET_INFO_ERROR = 0x0407;

	/**
	 * OIG server error code OIG_SCHEDULE_ERROR
	 */
	public static final int OIG_SCHEDULE_ERROR = 0x0408;

	/**
	 * OIG server error code OIG_SERIES_ERROR
	 */
	public static final int OIG_SERIES_ERROR = 0x0409;

	/**
	 * OIG server error code OIG_EVENT_EXTENDED_INFO
	 */
	public static final int OIG_EVENT_EXTENDED_INFO = 0x040A;

	/**
	 * OIG server error code OIG_VOD_OFFER_ERROR
	 */
	public static final int OIG_VOD_OFFER_ERROR = 0x040B;

	/**
	 * OIG server error code OIG_FECM_QUERY_ERROR
	 */
	public static final int OIG_FECM_QUERY_ERROR = 0x040C;

	/**
	 * service group id acquisition error code base value
	 */
	public static final int VOD_SERVICE_GROUP_ID_ACQUISITION = 0x0600;

	/**
	 * service group id acquisition error code VOD_SERVICE_GROUP_ID_UNSPECIFIED
	 */
	public static final int VOD_SERVICE_GROUP_ID_UNSPECIFIED = 0x0601;

	/**
	 * service group id acquisition error code VOD_SERVICE_GROUP_ID_NIT_ABSENT
	 */
	public static final int VOD_SERVICE_GROUP_ID_NIT_ABSENT = 0x0602;

	/**
	 * service group id acquisition error code
	 * VOD_SERVICE_GROUP_ID_BARKER_DESC_ABSENT
	 */
	public static final int VOD_SERVICE_GROUP_ID_BARKER_DESC_ABSENT = 0x0603;

	/**
	 * service group id acquisition error code
	 * VOD_SERVICE_GROUP_BARKER_TUNE_FAIL
	 */
	public static final int VOD_SERVICE_GROUP_BARKER_TUNE_FAIL = 0x0604;

	/**
	 * service group id acquisition error code
	 * VOD_SERVICE_GROUP_RESOURCES_UNAVAILABLE
	 */
	public static final int VOD_SERVICE_GROUP_RESOURCES_UNAVAILABLE = 0x0605;

	/**
	 * secure gateway communication error code base value
	 */
	public static final int SGW = 0x0700;

	/**
	 * secure gateway communication error SGW_UNSPECIFIED
	 */
	public static final int SGW_UNSPECIFIED = 0X0701;

	/**
	 * secure gateway communication error SGW_UNREACHEABLE
	 */
	public static final int SGW_UNREACHEABLE = 0X0702;

	/**
	 * secure gateway communication error SGW_AUTHORISATION_ERROR
	 */
	public static final int SGW_AUTHORISATION_ERROR = 0X0703;

	/**
	 * XTV server communication error code base value
	 */
	public static final int XTVS = 0x0800;

	/**
	 * XTV server communication error code XTVS_UNSPECIFIED
	 */
	public static final int XTVS_UNSPECIFIED = 0x0801;

	/**
	 * XTV server communication error code XTVS_UNREEACHABLE
	 */
	public static final int XTVS_UNREEACHABLE = 0x0802;

	/**
	 * XTV server communication error codeXTVS_ASSET_KEY_RETRIEVAL_ERROR
	 */
	public static final int XTVS_ASSET_KEY_RETRIEVAL_ERROR = 0x0803;

	/**
	 * SRM server communication error code base value
	 */
	public static final int SRM = 0X0900;

	/**
	 * SRM server communication error code SRM_UNSPECIFIED
	 */
	public static final int SRM_UNSPECIFIED = 0x0901;

	/**
	 * SRM server communication error code SRM_UNREACHABLE
	 */
	public static final int SRM_UNREACHABLE = 0x0902;

	/**
	 * SRM server communication error code SRM_AUTHENTICATION_FAILURE
	 */
	public static final int SRM_AUTHENTICATION_FAILURE = 0x0903;

	/**
	 * SRM server communication error code SRM_SESSION_FAILURE
	 */
	public static final int SRM_SESSION_FAILURE = 0x0904;

	/**
	 * SRM server communication error code SRM_SESSION_TERMINATED
	 */
	public static final int SRM_SESSION_TERMINATED = 0x0905;

	/**
	 * SRM server communication error code SRM_INVALID_TUNING_PARAMS
	 */
	public static final int SRM_INVALID_TUNING_PARAMS = 0x0906;

	/**
	 * SRM server communication error code SRM_INVALID_ASSET_ID
	 */
	public static final int SRM_INVALID_GRP_ID = 0x0907;

	/**
	 * SRM server communication error code SRM_INVALID_ASSET_ID
	 */
	public static final int SRM_INVALID_ASSET_ID = 0x0908;

	/**
	 * SRM server communication error code SRM_NOT_SUPPORTED
	 */
	public static final int SRM_NOT_SUPPORTED = 0x0909;

	/**
	 * SRM server communication error code SRM_INVALID_REQUEST
	 */
	public static final int SRM_INVALID_REQUEST = 0x090A;

	/**
	 * SRM server communication error code SRM_SERVER_ERROR
	 */
	public static final int SRM_SERVER_ERROR = 0x090B;

	/**
	 * SRM server communication error code SRM_SERVER_INTERNAL_ERROR
	 */
	public static final int SRM_SERVER_INTERNAL_ERROR = 0x090C;

	/**
	 * SRM server communication error code SRM_BANDWIDTH_LIMIT_EXCEEDED
	 */
	public static final int SRM_BANDWIDTH_LIMIT_EXCEEDED = 0x090D;

	/**
	 * SRM server communication error code SRM_SESSION_IN_PROGRESS
	 */
	public static final int SRM_SESSION_IN_PROGRESS = 0x090E;

	/**
	 * SRM server communication error code SRM_PARAM_ERROR
	 */
	public static final int SRM_PARAM_ERROR = 0x090F;

	/**
	 * SRM server communication error code SRM_PRECONDITION_FAILURE
	 */
	public static final int SRM_PRECONDITION_FAILURE = 0x0910;

	/**
	 * SRM server communication error code SRM_PAYMENT_REQUIRED
	 */
	public static final int SRM_PAYMENT_REQUIRED = 0x0911;

	/**
	 * SRM server communication error code SRM_DOWNSTREAM_FAILURE
	 */
	public static final int SRM_DOWNSTREAM_FAILURE = 0x0912;

	/**
	 * SRM server communication error code SRM_STREAM_MARKER_MISMATCH
	 */
	public static final int SRM_STREAM_MARKER_MISMATCH = 0x0913;

	/**
	 * SRM server communication error code SRM_ENCRYPTION_ENGINE_FAILURE
	 */
	public static final int SRM_ENCRYPTION_ENGINE_FAILURE = 0x0914;

	/**
	 * SRM server communication error code SRM_STREAM_BANDWIDTH_EXCEEDS
	 */
	public static final int SRM_STREAM_BANDWIDTH_EXCEEDS = 0x0915;

	/**
	 * SRM server communication error code
	 * SRM_DOWNSTREAM_DESTINATION_UNREACHABLE
	 */
	public static final int SRM_DOWNSTREAM_DESTINATION_UNREACHABLE = 0x0916;

	/**
	 * SRM server communication error code SRM_COMPONENT_ENCRYPTION_FAILURE
	 */
	public static final int SRM_COMPONENT_ENCRYPTION_FAILURE = 0x0917;

	/**
	 * SRM server communication error code SRM_ECMG_SESSION_FAILURE
	 */
	public static final int SRM_ECMG_SESSION_FAILURE = 0x0918;

	/**
	 * SRM server communication error code SRM_SESSION_TICKET_EXPIRED
	 */
	public static final int SRM_SESSION_TICKET_EXPIRED = 0x0919;

	/**
	 * SRM server communication error code SRM_SESSION_PLAYOUT_RESUMED
	 */
	public static final int SRM_SESSION_PLAYOUT_RESUMED = 0x091A;

	/**
	 * SRM server communication error code SRM_SESSION_TERMINATED_HEART_BEAT_MISSED
	 */
	public static final int SRM_SESSION_TERMINATED_HEART_BEAT_MISSED = 0x091B;

	/**
	 * SRM server communication error code SRM_SESSION_TERMINATED_ASSET_DELETED
	 */
	public static final int SRM_SESSION_TERMINATED_ASSET_DELETED = 0x091C;

	/**
	 * SRM server communication error code SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE
	 */
	public static final int SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE = 0x091D;

	/**
	 * SRM server communication error code SRM_CLIENT_SESSION_TERMINATED
	 */
	public static final int SRM_CLIENT_SESSION_TERMINATED = 0x091E;

	/**
	 * SRM server communication error code SRM_DATA_READ_ERROR
	 */
	public static final int SRM_DATA_READ_ERROR = 0x091F;
	
	/**
	 * SRM server communication error code SRM_ASSET_NOT_FOUND
	 */
	public static final int SRM_ASSET_NOT_FOUND = 0x0920;
	
	/**
	 * SRM server communication error code SRM_PARAM_NOT_UNDERSTOOD
	 */
	public static final int SRM_PARAM_NOT_UNDERSTOOD = 0x0921;
	
	/**
	 * SRM server communication error code SRM_INVALID_CLIENT_SESSION
	 */
	public static final int SRM_INVALID_CLIENT_SESSION = 0x0922;
	
	/**
	 * SRM server communication error code SRM_INVALID_METHOD
	 */
	public static final int SRM_INVALID_METHOD = 0x0923;
	
	/**
	 * SRM server communication error code SRM_UNSUPPORTED_TRANSPORT
	 */
	public static final int SRM_UNSUPPORTED_TRANSPORT = 0x0924;
	
	/**
	 * SRM server communication error code SRM_VERSION_NOT_SUPPORTED
	 */
	public static final int SRM_VERSION_NOT_SUPPORTED = 0x0925;
	
	/**
	 * SRM server communication error code SRM_SERVICE_UNAVAILABLE
	 */
	public static final int SRM_SERVICE_UNAVAILABLE = 0x0926;

	/**
	 * VOD server communication error code base value
	 */
	public static final int VOD_SERVER_COMM = 0X0A00;

	/**
	 * VOD server communication error code VOD_SERVER_UNSPECIFIED
	 */
	public static final int VOD_SERVER_UNSPECIFIED = 0X0A01;

	/**
	 * VOD server communication error code VOD_SERVER_UNREACHABLE
	 */
	public static final int VOD_SERVER_UNREACHABLE = 0X0A02;

	/**
	 * VOD server communication error code VOD_SERVER_SESSION_FAILURE
	 */
	public static final int VOD_SERVER_SESSION_FAILURE = 0X0A03;

	/**
	 * VOD server communication error code VOD_SERVER_SESSION_TERMINATED
	 */
	public static final int VOD_SERVER_SESSION_TERMINATED = 0X0A04;

	/**
	 * VOD server communication error code VOD_SERVER_QAM_ABSENT
	 */
	public static final int VOD_SERVER_QAM_ABSENT = 0X0A05;

	/**
	 * VOD server communication error code VOD_SERVER_VOD_STREAM_ERROR
	 */
	public static final int VOD_SERVER_VOD_STREAM_ERROR = 0X0A06;

	/**
	 * VOD server communication error code VOD_SERVER_NO_IP_VOD_STREAM
	 */
	public static final int VOD_SERVER_NO_IP_VOD_STREAM = 0X0A07;

	/**
	 * VOD server communication error code VOD_SERVER_PARAM_ERROR
	 */
	public static final int VOD_SERVER_PARAM_ERROR = 0X0A08;

	/**
	 * VOD server communication error code VOD_SERVER_INVALID_REQUEST
	 */
	public static final int VOD_SERVER_INVALID_REQUEST = 0X0A09;

	/**
	 * VOD server communication error code VOD_SERVER_INVALID_RANGE
	 */
	public static final int VOD_SERVER_INVALID_RANGE = 0X0A0A;

	/**
	 * VOD server communication error code VOD_SERVER_NOT_SUPPORTED
	 */
	public static final int VOD_SERVER_NOT_SUPPORTED = 0X0A0B;

	/**
	 * VOD server communication error code VOD_SERVER_PLAYOUT_STALLED
	 */
	public static final int VOD_SERVER_PLAYOUT_STALLED = 0X0A0C;

	/**
	 * VOD server communication error code VOD_SERVER_PRECONDITION_FAILURE
	 */
	public static final int VOD_SERVER_PRECONDITION_FAILURE = 0X0A0D;
	
	/**
	 * VOD server communication error code VOD_SERVER_PARAM_NOT_UNDERSTOOD
	 */
	public static final int VOD_SERVER_PARAM_NOT_UNDERSTOOD = 0X0A25;
	
	/**
	 * VOD server communication error code VOD_SERVER_INVALID_CLIENT_SESSION
	 */
	public static final int VOD_SERVER_INVALID_CLIENT_SESSION = 0X0A26;
	
	/**
	 * VOD server communication error code VOD_SERVER_INVALID_METHOD
	 */
	public static final int VOD_SERVER_INVALID_METHOD = 0X0A27;
	
	/**
	 * VOD server communication error code VOD_SERVER_HEADER_INVALID_RANGE
	 */
	public static final int VOD_SERVER_HEADER_INVALID_RANGE = 0X0A28;
	
	/**
	 * VOD server communication error code VOD_SERVER_VERSION_NOT_SUPPORTED
	 */
	public static final int VOD_SERVER_VERSION_NOT_SUPPORTED = 0X0A29;
	
	/**
	 * VOD server communication error code VOD_SERVER_SERVICE_UNAVAILABLE
	 */
	public static final int VOD_SERVER_SERVICE_UNAVAILABLE = 0X0A2A;

	/**
	 * VOD general error code base value
	 */
	public static final int VOD_GENERAL = 0X0B00;

	/**
	 * VOD general error code VOD_GEN_UNSPECIFIED
	 */
	public static final int VOD_GEN_UNSPECIFIED = 0X0B01;

	/**
	 * VOD general error code VOD_GEN_CA_TICKET_ERROR
	 */
	public static final int VOD_GEN_CA_TICKET_ERROR = 0X0B02;

	/**
	 * VOD general error code VOD_GEN_CA_AUTHORISATION_ERROR
	 */
	public static final int VOD_GEN_CA_AUTHORISATION_ERROR = 0X0B03;

	/**
	 * VOD general error code VOD_GEN_SERVICE_REF_INVALID
	 */
	public static final int VOD_GEN_SERVICE_REF_INVALID = 0X0B04;

	/**
	 * VOD general error code VOD_GEN_PLAY_ISSUE
	 */
	public static final int VOD_GEN_PLAY_ISSUE = 0X0B05;

	/**
	 * Network communication error code base value
	 */
	public static final int NETWORK_COMM = 0X0C00;

	/**
	 * Network communication error code NETWORK_COMM_UNSPECIFIED
	 */
	public static final int NETWORK_COMM_UNSPECIFIED = 0X0C01;

	/**
	 * Network communication error code NETWORK_COMM_SERVER_DOWN
	 */
	public static final int NETWORK_COMM_SERVER_DOWN = 0X0C02;

	/**
	 * Network communication error code NETWORK_COMM_NETWORK_LINK_DOWN
	 */
	public static final int NETWORK_COMM_NETWORK_LINK_DOWN = 0X0C03;

	/**
	 * Network communication error code NETWORK_COMM_DNS_ERROR
	 */
	public static final int NETWORK_COMM_DNS_ERROR = 0X0C04;

	/**
	 * Network communication error code NETWORK_COMM_CABLE_MODEM_ERROR
	 */
	public static final int NETWORK_COMM_CABLE_MODEM_ERROR = 0X0C05;

	/**
	 * Network communication error code NETWORK_COMM_DHCP_NO_RESPONSE
	 */
	public static final int NETWORK_COMM_DHCP_NO_RESPONSE = 0X0C06;

	/**
	 * Network communication error code NETWORK_COMM_DHCP_PARAM_MISSING
	 */
	public static final int NETWORK_COMM_DHCP_PARAM_MISSING = 0X0C07;

	/**
	 * HTTP server error code base value.
	 */
	public static final int HTTP_GENERAL = 0X0D00;

	/**
	 * HTTP server error code HTTP_OK.
	 */
	public static final int HTTP_OK = 0X0D01;

	/**
	 * HTTP server error code HTTP_ERROR_UNKNOWN.
	 */
	public static final int HTTP_ERROR_UNKNOWN = 0X0D02;

	/**
	 * HTTP server error code HTTP_REQUEST_TIMED_OUT.
	 */
	public static final int HTTP_REQUEST_TIMED_OUT = 0X0D03;

	/**
	 * HTTP server error code HTTP_BAD_SYNTAX.
	 */
	public static final int HTTP_BAD_SYNTAX = 0X0D04;

	/**
	 * HTTP server error code GENERAL_PROTOCOL_NOT_SUPPORTED.
	 */
	public static final int GENERAL_PROTOCOL_NOT_SUPPORTED = 0X0D05;

	/**
	 * HTTP server error code HTTP_CONNECTION_FAILED.
	 */
	public static final int HTTP_CONNECTION_FAILED = 0X0D06;

	/**
	 * HTTP server error code HTTP_CONTENT_NOT_FOUND.
	 */
	public static final int HTTP_CONTENT_NOT_FOUND = 0X0D07;

	/**
	 * HTTP server error code HTTP_INVALID_URL.
	 */
	public static final int HTTP_INVALID_URL = 0X0D08;

	/**
	 * HTTP server error code HTTP_OBJECT_REDIRECTED.
	 */
	public static final int HTTP_OBJECT_REDIRECTED = 0X0D09;

	/**
	 * HTTP server error code HTTP_INTERNAL_ERROR.
	 */
	public static final int HTTP_INTERNAL_ERROR = 0X0D0A;

	/**
	 * HTTP server error code HTTP_SERVER_ERROR.
	 */
	public static final int HTTP_SERVER_ERROR = 0X0D0B;

	/**
	 * HTTP server error code HTTP_NETWORK_DOWN.
	 */
	public static final int HTTP_NETWORK_DOWN = 0X0D0C;

	/**
	 * HTTP server error code HTTP_CONNECTION_REFUSED.
	 */
	public static final int HTTP_CONNECTION_REFUSED = 0X0D0D;

	/**
	 * HTTP server error code HTTP_ACCESS_FORBIDDEN.
	 */
	public static final int HTTP_ACCESS_FORBIDDEN = 0X0D0E;

	/**
	 * HTTP server error code HTTP_NAME_LOOKUP_FAILED.
	 */
	public static final int HTTP_NAME_LOOKUP_FAILED = 0X0D0F;

	/**
	 * HTTP server error code HTTP_CONTENT_GONE.
	 */
	public static final int HTTP_CONTENT_GONE = 0X0D10;

}
