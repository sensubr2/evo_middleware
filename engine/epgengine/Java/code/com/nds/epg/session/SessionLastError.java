//[FEATURE_IP_PDL_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        	:  IP Progressive Download
 *  Task/Module Name 		:  Session
 *  File Name           	:  SessionLastError.java
 *  Author              	:  SHIV KEDIA
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   $$Author:   $$Date:  $
 *
 ******************************************************************************/

package com.nds.epg.session;

/**
 * The <code>SessionLastError</code> provides information on error code of the
 * last session.
 */

/*
 * These values maps to error codes exposed in x37_common.h interface with
 * prefix XSTATUS_IP_
 */
public interface SessionLastError {

	/**
	 * The session failed because of bad NFF file (version, bad syntax or
	 * semantics)
	 */
	public static final int IMPORT_BAD_FILE = 120;

	/**
	 * The session failed because application requested abort of transaction
	 */
	public static final int USER_ABORT = 121;

	/**
	 * The session failed because server refused to fulfill the request
	 */

	public static final int ACCESS_FORBIDDEN = 122;

	/**
	 * The session failed because server has not understood the request because
	 * of malformed syntax
	 */
	public static final int BAD_REQUEST = 123;

	/**
	 * The session failed because name lookup failed
	 */
	public static final int NO_DATA = 125;

	/**
	 * The function failed because no more data
	 */
	public static final int NAME_LOOKUP_FAILED = 124;

	public static final int PROTO_ERROR = 126;

	/**
	 * The session failed because an HTTP protocol error occurred
	 */
	public static final int SOCKET_CONNECTION_ERROR = 127;

	/**
	 * The session failed because of a problem with making a socket connection
	 */
	public static final int TCP_ERROR = 128;

	/**
	 * The session failed because TCP error
	 */
	public static final int CONTENT_GONE = 129;

	/**
	 * The session failed because content moved to another URI
	 */
	public static final int CONTENT_NOT_FOUND = 130;

	/**
	 * The session failed because server has not found the requested URI
	 */
	public static final int INVALID_URL = 131;

	/**
	 * The session failed because of invalid URL
	 */
	public static final int OBJECT_REDIRECTED = 132;

	/**
	 * The session failed because the response to the request should be found
	 * under a different URI
	 */
	public static final int INTERNAL = 133;

	/**
	 * The session failed because of internal error
	 */
	public static final int SERVER_ERROR = 134;

	/**
	 * The session failed because of an error at server
	 */
	public static final int UNSPECIFIED = 135;

	/**
	 * The session failed because of some unspecified error
	 */
	public static final int IP_NETWORK_DOWN = 136;

	/**
	 * The session failed because no IP network
	 */
	public static final int CONNECTION_REFUSED = 137;

	/**
	 * The session failed because connection refused by server
	 */
	public static final int COMMUNICATION_CONNECTION_ERROR = 138;

	/**
	 * The session failed because communication problem
	 */
	public static final int CA_BAD_CARD = 139;

	/**
	 * The session failed because signing the NMT114 packets are not correct
	 */
	public static final int CA_CONTENT_ERROR = 140;

	/**
	 * The session failed because CA content error
	 */
	public static final int CA_CONTENT_NOT_FOUND = 141;

	/**
	 * The session failed because missing OECMs at PAS
	 */
	public static final int CA_INTERNAL = 142;

	/**
	 * The session failed because the answer is with wrong signature 
	 */
	public static final int SMARTCARD_ERROR = 143;
	/**
	 * The session failed because can not convert packet
	 */

	/**
	 * The session failed because the file operation (write/read/other)failed 
	 */
	public static final int FILE_ERROR  = 144;
	
	/**
	 * The session failed because of the general error 
	 */
	public static final int FATAL_DOWNLOAD_ERROR  = 145;
	
	/**
	 * The session failed because the server is taking too long to serve the 
	 * request  
	 */
	public static final int REQUEST_TIMEOUT  = 146;
	
	/**
	 * The session failed because the server can't supply a portion of the file 
	 * the client asked for - eg: HTTP status 416  
	 */
	public static final int REQUEST_OUT_OF_RANGE  = 147;
	
	/**
	 * The session failed because the metadata in file NFF has wronge event  
	 */
	public static final int METADATA_WRONG_EVENT  = 148;
	
	/**
	 * The session failed because the metadata in file NFF has wrong packet 
	 * number  
	 */
	public static final int METADATA_WRONG_PACKET  = 149;
	
	/**
	 * The session failed because the metadata in file NFF has wrong time  
	 */
	public static final int METADATA_WRONG_TIME  = 150;
	
	/**
	 * The session failed because the metadata in file NFF has out of order 
	 * packet number (or time) 
	 */
	public static final int METADATA_OUT_OF_ORDER  = 151;
	
	/**
	 * The session failed because the metadata in file NFF has missing event  
	 */
	public static final int METADATA_MISSING_EVENT  = 152;
	
	/**
	 * The session failed because the metadata in file NFF has unexpected event  
	 */
	public static final int METADATA_UNEXPECTED_EVENT  = 153;
	
	/**
	 * The session failed because the invalid value of one of the fields of 
	 * the NFF file parameter 
	 */
	public static final int METADATA_INVALID_PARAM  = 154;

	/**
	 * The session failed because the Asset's clear content status from OIG and
	 * the ECM info in NFF file are not matching
	 */
	public static final int CA_SCRAMBLING_INFO_ERROR = 155;

}

//[FEATURE_IP_PDL_END]//
