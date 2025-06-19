/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VM Engine
 *  Task/Module Name    :  com.nds.core
 *  File Name           :  CoreFileErrorInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  Devendhiran Subbaiah
 *
 *
 ******************************************************************************/

package com.nds.core;

/**
 * CoreFileErrorInfo allows applications to get error information of CoreFile
 * request.
 * 
 * @see com.nds.core.CoreFile
 */
public class CoreFileErrorInfo {

	/* Additional error information */
	byte[] errorInfo;

	int errorCode = 0;

	/**
	 * No error code
	 */
	public static final int ERR_CODE_NO_ERROR = 0;

	/**
	 * Unknown error code
	 */
	public static final int ERR_CODE_UNKNOWN = 1;

	/**
	 * HTTP status code 400: Bad Request. The request could not be understood by
	 * the server due to malformed syntax.
	 */
	public static final int ERR_CODE_HTTP_BAD_REQUEST = 2;

	/**
	 * HTTP status code 403: Forbidden. The server understood the request, but
	 * is refusing to fulfill it.
	 */
	public static final int ERR_CODE_HTTP_ACCESS_FORBIDDEN = 3;

	/**
	 * HTTP status code 404: Not Found. The server has not found anything
	 * matching the Request-URI.
	 */
	public static final int ERR_CODE_HTTP_CONTENT_NOT_FOUND = 4;

	/**
	 * HTTP status code 410: Gone. The requested resource is no longer available
	 * at the server and no forwarding address is known.
	 */
	public static final int ERR_CODE_HTTP_CONTENT_GONE = 5;

	/**
	 * HTTP status code 5XX: Server Error. The server is unable to perform the
	 * request.
	 */
	public static final int ERR_CODE_HTTP_SERVER_ERROR = 6;

	/**
	 * Requested file data is not valid with respect to hashfile.
	 * 
	 */
	public static final int ERR_FILE_DATA_INVALID = 7;

	/**
	 * HTTP status code 204: ACK_NO_REPLY no content is returned from the
	 * server.
	 */
	public static final int ERR_CODE_HTTP_ACK_NO_REPLY = 8;

	/**
	 * Error in accessing file from FFS.
	 * 
	 */
	public static final int ERR_FFS_FILE_ERROR = 9;

	/**
	 * HTTP status code 301, 302: Moved. The requested resource has moved to
	 * some other location.
	 */
	public static final int ERR_CODE_HTTP_OBJECT_MOVED = 10;

	/**
	 * HTTP status code 303: Redirected. The requested resource has redirected
	 * to some other location.
	 */
	public static final int ERR_CODE_HTTP_OBJECT_REDIRECTED = 11;

	/**
	 * default constructor to create a new instance of an CoreFileErrorInfo.
	 */
	protected CoreFileErrorInfo() {
		/* Default Constructor */
	}

	/**
	 * Get the error code that was set for the CoreFile object after state was
	 * changed to {@link com.nds.core.FileListener#FILE_NOT_ACQUIRED}. This
	 * error code will be reset to {@link #ERR_CODE_NO_ERROR} after its state is
	 * changed to {@link com.nds.core.FileListener#FILE_ACQUIRED}.
	 * 
	 * @return An extended error code constant. The following values are
	 *         supported: <br> {@link #ERR_CODE_NO_ERROR},<br> {@link #ERR_CODE_UNKNOWN}
	 *         ,<br> {@link #ERR_CODE_HTTP_BAD_REQUEST},<br>
	 *         {@link #ERR_CODE_HTTP_ACCESS_FORBIDDEN},<br>
	 *         {@link #ERR_CODE_HTTP_CONTENT_NOT_FOUND},<br>
	 *         {@link #ERR_CODE_HTTP_CONTENT_GONE},<br>
	 *         {@link #ERR_CODE_HTTP_SERVER_ERROR},<br>
	 *         {@link #ERR_CODE_HTTP_ACK_NO_REPLY},<br>
	 *         {@link #ERR_CODE_HTTP_OBJECT_MOVED},<br>
	 *         {@link #ERR_CODE_HTTP_OBJECT_REDIRECTED}
	 */
	public int getErrorCode() {
		return this.errorCode;
	}

	/**
	 * Get the additional error information that was set for this object when
	 * the {@link CoreFileErrorInfo#getErrorCode()} changed to
	 * {@link #ERR_CODE_HTTP_OBJECT_MOVED} or
	 * {@link #ERR_CODE_HTTP_OBJECT_REDIRECTED}.
	 * 
	 * @return the error information in byte array.
	 */
	public byte[] getInfo() {
		return this.errorInfo;
	}
}
