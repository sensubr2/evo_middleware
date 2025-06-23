/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  DownloadReasonCode.java		 						*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Xtv SI module		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi;

/**
 * <code>DownloadReasonCode</code>Interface Provides the values of the
 * Downloading Failed reason. This is used to know the reason when the PDLEvent
 * status is ENDED.
 */

/*
 * These values maps to XRECORD_REASON enum exposed in x37_common.h interface
 */
public interface DownloadReasonCode extends RecordReasonCode {

	/**
	 * VOD RTSP ERR 401 RTSP Setup not authorized
	 */
	public static final int VOD_401_UNAUTHORIZED = 46;

	/**
	 * VOD RTSP ERR 402
	 */
	public static final int VOD_402_PAYMENT_REQUIRED = 47;

	/**
	 * VOD RTSP ERR 404 content not found; therefore, there is nothing playable.
	 * This probably means that the primary asset (or the trailer) cannot be
	 * located
	 */
	public static final int VOD_404_NOT_FOUND = 48;

	/**
	 * VOD RTSP ERR 414 (Requested URI too large) – In current implementation,
	 * this error code denotes any error with the Delivery-uri.
	 */
	public static final int VOD_414_URI_TOO_LONG = 49;

	/**
	 * VOD RTSP ERR 451 (Invalid parameter) e.g., invalid Client.
	 */
	public static final int VOD_451_INVALID_PARAMETER = 50;

	/**
	 * VOD RTSP ERR 453 Not enough bandwidth
	 */
	public static final int VOD_453_NO_BANDWIDTH = 51;

	/**
	 * VOD RTSP ERR 457
	 */
	public static final int VOD_457_INVALID_RANGE = 52;

	/**
	 * VOD RTSP ERR 462 Destination unreachable.
	 */
	public static final int VOD_462_DESTINATION_UNREACH = 53;

	/**
	 * Any other error returned by SRM
	 */
	public static final int VOD_UNEXPECTED_CLIENT_ERROR = 54;

	/**
	 * VOD RTSP ERR 500
	 */
	public static final int VOD_500_INTERNAL_SERVER_ERROR = 55;

	/**
	 * VOD RTSP ERR 501
	 */
	public static final int VOD_501_NOT_IMPLEMENTED = 56;

	/**
	 * VOD RTSP ERR 502
	 */
	public static final int VOD_502_BAD_GATEWAY = 57;

	/**
	 * VOD RTSP ERR 503
	 */
	public static final int VOD_503_SERVICE_UNAVAILABLE = 58;

	/**
	 * VOD RTSP ERR 504
	 */
	public static final int VOD_504_GATEWAY_TIMEOUT = 59;

	/**
	 * VOD RTSP ERR 505
	 */
	public static final int VOD_505_RTSP_VERSION_NOT_SUPPORT = 60;

	/**
	 * VOD RTSP ERR 551
	 */
	public static final int VOD_551_OPTION_NOT_SUPPORT = 61;

	/**
	 * Any other VOD server error
	 */
	public static final int VOD_UNEXPECTED_SERVER_ERROR = 62;

	/**
	 * The VOD playback session has reached the time limit defined by
	 * broadcaster. This is a warning that session teardown is imminent.
	 * However, the STB has sufficient time to teardown the session gracefully.
	 * If the STB does not do so, server shutdown will follow (Announce
	 * Event-Code 5403)
	 */
	public static final int VOD_2401_TICKET_EXPIRED = 63;

	/**
	 * VOD RTSP ERR 4400 Error Reading Content Data :the play out has stopped
	 * (from VOD server only)
	 */
	public static final int VOD_4400_ERROR_READING_CONTENT = 64;

	/**
	 * VOD RTSP ERR 5200 Server Resources Unavailable: the play out as stopped
	 * (from SRM server only)
	 */
	public static final int VOD_5200_RESOURCE_UNAVAILABLE = 65;

	/**
	 * VOD RTSP ERR 5402 Client Session Terminated: teardown has been initiated
	 * by the server, the session is closed (from SRM server only)
	 */
	public static final int VOD_5402_CLIENT_TERMINATED = 66;

	/**
	 * VOD RTSP ERR 5403 Server Shutting Down: the play out has stopped, if from
	 * SRM server, the session is closed. If from VOD server, the client must
	 * issue a Teardown of the session
	 */
	public static final int VOD_5403_SERVER_SHUTDOWN = 67;

	/**
	 * VOD RTSP ERR 5502 Internal Server error: the play out has stopped. The
	 * client must issue a Teardown of the session. (from either SRM server or
	 * VOD server)
	 */
	public static final int VOD_5502_INTERNAL_SERVER_ERROR = 68;

	/**
	 * An ANNOUNCE code was received that is different from those in this list
	 */
	public static final int VOD_UNEXPECTED_ANNOUNCE_CODE = 69;

	/**
	 * The VOD Server has not responded in time to a GET PARAMETER (heartbeat)
	 * request
	 */
	public static final int VOD_HEART_BEAT_TIMEOUT = 70;

	/**
	 * The VOD Server has returned an error in response to a GET PARAMETER
	 * (heartbeat) request
	 */
	public static final int HEART_BEAT_ERROR = 71;

	/**
	 * For VOD connection - invalid request signature.
	 */
	public static final int VOD_CA_INVALID_REQUEST_SIGNATURE = 72;

	/**
	 * For VOD connection - purchase not validated
	 */
	public static final int VOD_CA_CARD_PURCHASE_NOT_VALIDATED = 73;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_1 = 74;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_2 = 75;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_3 = 76;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_4 = 77;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_5 = 78;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_6 = 79;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_7 = 80;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_8 = 81;

	/**
	 * For VOD connection - failure due to internal CA error
	 */
	public static final int VOD_CA_INTERNAL_ERROR_9 = 82;

	/* Error codes from 83 to 89 were not exposed by XTV */

	/**
	 * The download failed because content moved to another URI
	 */
	public static final int CONTENT_GONE = 90;

	/**
	 * The download failed because server has not found the requested URI
	 */
	public static final int CONTENT_NOT_FOUND = 91;

	/**
	 * The download failed because of invalid URL
	 */
	public static final int INVALID_URL = 92;

	/**
	 * The download failed because the response to the request should be found
	 * under a different URI
	 */
	public static final int OBJECT_REDIRECTED = 93;

	/**
	 * The download failed because signing the NMT114 packets are not correct
	 */
	public static final int CA_BAD_CARD = 94;

	/**
	 * The download failed because CA content error
	 */
	public static final int CA_CONTENT_ERROR = 95;

	/**
	 * The download failed because missing OECMs at PAS
	 */
	public static final int CA_CONTENT_NOT_FOUND = 96;

	/**
	 * The download failed because of bad NFF file (version, bad syntax or
	 * semantics)
	 */
	public static final int IMPORT_BAD_FILE = 97;

	/**
	 * The download failed because the answer is with wrong signature 
	 */
	public static final int ERR_CA_INTERNAL = 98;

	/* Constants from 100 to 118 are not required for DownloadReasonCode */

	/**
	 * The download failed because the metadata in file NFF has wronge event  
	 */
	public static final int METADATA_WRONG_EVENT = 119;

	/**
	 * The Download failed because the metadata in file NFF has wrong packet
	 * number  
	 */
	public static final int METADATA_WRONG_PACKET = 120;

	/**
	 * The Download failed because the metadata in file NFF has wrong time  
	 */
	public static final int METADATA_WRONG_TIME = 121;

	/**
	 * The Download failed because the metadata in file NFF has out of order
	 * packet number (or time) 
	 */
	public static final int METADATA_OUT_OF_ORDER = 122;

	/**
	 * The Download failed because the metadata in file NFF has missing event  
	 */
	public static final int METADATA_MISSING_EVENT = 123;

	/**
	 * The Download failed because the metadata in file NFF has unexpected event
	 *  
	 */
	public static final int METADATA_UNEXPECTED_EVENT = 124;

	/**
	 * The Download failed because the invalid value of one of the fields of the
	 * NFF file parameter  
	 */
	public static final int METADATA_INVALID_PARAM = 125;

	/**
	 * The reason code indicates session failed because the Asset's clear
	 * content status from OIG and the ECM info in NFF file are not matching
	 */
	public static final int CA_SCRAMBLING_INFO_ERROR = 128;

}
