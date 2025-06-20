/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataRequestStatus.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

//[FEATURE_SYSTEM_HEALTH_REPORT_START]//
import com.nds.epg.system.report.RequestData;
import com.nds.epg.system.report.SystemReportException;
import com.nds.epg.system.report.SystemReportInfo;
//[FEATURE_SYSTEM_HEALTH_REPORT_END]//

/**
 * <code>MetadataRequestStatus</code> provides interface to application to get
 * the requst status and error code in case of failure.
 * 
 * @see MetadataManager
 * @see MetadataRequestListener
 */
public interface MetadataRequestStatus {

	/** ******************** Return Status ******************** */
	/**
	 * Constant to be used to check for request success
	 */
	public static final byte SUCCESS = 0;

	/**
	 * Constant to be used to check for request failure
	 */
	public static final byte FAILURE = 1;

	/**
	 * One of the parameter provided as part of the request is not valid.
	 * 
	 * <p>
	 * Possible reasons for this status are:
	 * <ul>
	 * <li>If invalid schema property name is passed to server as part of
	 * {@link ParamBag#ParamBag(String[])} or
	 * {@link ParamBag#ParamBag(int[], String[])}</li>
	 * </ul>
	 * </p>
	 */
	public static final int INVALID_PARAMETER = 2;
	
	/**
	 * Constant to be used to when the MDM component is not supported
	 */
	public static final byte NOT_INITIALIZED = 3;
	
	/**
	 * Constant to be used to check for feature support
	 */
	public static final byte NOT_SUPPORTED = 4;
	
	/**
	 * Constant to be used to check for request timed out.
	 */
	public static final byte TIMEDOUT = 5;

	/**
	 * Constant to be used to check for partial request.
	 */
	public static final byte PARTIAL = 6;

	/**
	 * Constant to be used to Return when a request is already in progress for the same request handle.
	 */
	public static final byte REQUEST_IN_PROGRESS = 7;

	/**
	 * Constant to indicate that the request failed due to unavailability of
	 * memory.
	 * 
	 * <p>
	 * In such a scenario application shall free of the previous cached
	 * responses and retry the request once again.
	 * </p>
	 */
	public static final int MEMORY_UNAVAILABLE = 8;

	/**
	 * Constant to be used to Return in case of JSON PARSING Error.
	 */
	public static final byte PARSER_ERROR = 9;

	/**
	 * Constant to be used to Return when error occurred during HTTP communication or internal error in HTTP.
	 */
	public static final byte HTTP_COMM_ERROR = 10;
	
	/**
	 * Constant to be used to Return in case CMDC server throws an error while serving the request
	 */
	public static final byte SERVER_ERROR = 11;

	/**
	 * Constant to be used to Return when a CMDC-C is configured as  unavailable
	 */
	public static final byte UNAVAILABLE = 12;

	/** ******************** Error Id ************************* */
	/**
	* Constant to indicate the undefined error id.
	*/
	public static final int ERROR_ID_UNDEF = -1;

	/**
	 * Constant to indicate the general error i.e. internal error to the head
	 * end or like Head end is not able to recognize the STB identity etc.
	 */
	public static final int ERROR_ID_GENERAL = 0;

	/**
	 * Constant to indicate the error is because of bad request. Bad request
	 * could be something like wrong content identifier, language code is not of
	 * 3 characters etc.
	 */
	public static final int ERROR_ID_BAD_REQUEST = 1;

	/**
	 * Constant to indicate the head end is able to establish communication with
	 * other head end components like TRAXIS_WEB, TWC etc.
	 */
	public static final int ERROR_ID_DATA_COMMS_ERROR = 2;

	/**
	 * Constant to indicate the data is not available for the requested content.
	 */
	public static final int ERROR_ID_DATA_UNAVAILABLE = 3;

	/**
	 * Constant to indicate that the request failed to be executed on the
	 * Promotion Engine.
	 */
	public static final int ERROR_ID_REDEEM_COUPON_GENERAL_ERROR = 4;

	/**
	 * Constant to indicate that the request failed due to offer price has expired.
	 */
	public static final int ERROR_ID_OFFER_EXPIRED = 5;

	/**
	 * Constant to indicate that the request failed due to offer already reserved
	 */
	public static final int ERROR_ID_OFFER_ALREADY_RESERVED = 6;

	/**
	 * Constant to indicate that the request failed due to offer already entitled
	 */
	public static final int ERROR_ID_OFFER_ALREADY_ENTITLED = 7;

	/**
	 * Constant to indicate that the request failed due to Server too busy
	 */
	public static final int ERROR_ID_CMDC_SERVER_BUSY = 8;

	/**
	 * Extended error code for Error status HTTP_COMM_ERROR,
	 * to indicate that STB couldn't resolve host name of HTTP server.
	 */
	public static final int ERROR_ID_EXTND_ERRORCODE_HTTP_COULDNT_RESOLVE_HOST = 9;

	/**
	 * Extended error code for Error status HTTP_COMM_ERROR,
	 * to indicate that STB couldn't connect to HTTP server.
	 */
	public static final int ERROR_ID_EXTND_ERRORCODE_HTTP_COULDNT_CONNECT = 10;

	/** ******************** Error Source ************************* */

	/**
	* Constant to indicate the undefined error source id.
	*/
	public static final int ERROR_SOURCE_UNDEF = -1;

	/**
	 * Constant to indicate the source of error is cmdc.
	 */
	public static final int ERROR_SOURCE_CMDC = 0;

	/**
	 * Constant to indicate the source of error is two way catalogue(TWC).
	 */
	public static final int ERROR_SOURCE_TWC = 1;

	/**
	 * Constant to indicate the source of error is promotion engine.
	 */
	public static final int ERROR_SOURCE_PROMOTION_ENGINE = 2;

	/**
	 * Constant to indicate the source of error is recommendation engine.
	 */
	public static final int ERROR_SOURCE_RECOMMENDATION_ENGINE = 3;

	/**
	 * Constant to indicate the source of error is traxis web.
	 */
	public static final int ERROR_SOURCE_TRAXIS_WEB = 4;

	/**
	 * Constant to indicate the source of error is Home Network.
	 */
	public static final int ERROR_SOURCE_HOME_NETWORK = 5;

	/**
	 * Method to get the returned status as part of response to the
	 * {@link MetadataManager#createMetadataRequest(RequestInfo, ParamBag)}
	 * call.
	 * 
	 * @return status - {@link #SUCCESS } or {@link #FAILURE}
	 */
	public byte getStatus();

	/**
	 * Method to get the error code.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 * 
	 * @return the errorCode - could be any one of {@link #ERROR_ID_BAD_REQUEST}
	 *         , {@link #ERROR_ID_DATA_COMMS_ERROR},
	 *         {@link #ERROR_ID_DATA_UNAVAILABLE}, {@link #ERROR_ID_GENERAL} or
	 *         if {@link #getErrorSource()} is
	 *         {@link #ERROR_SOURCE_HOME_NETWORK} then error constants
	 *         corresponding to UPNP
	 */
	public int getErrorCode();

	/**
	 * Method to get the error source.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 * 
	 * @return the errorSource - could be any one of {@link #ERROR_SOURCE_CMDC},
	 *         {@link #ERROR_SOURCE_PROMOTION_ENGINE},
	 *         {@link #ERROR_SOURCE_RECOMMENDATION_ENGINE},
	 *         {@link #ERROR_SOURCE_TRAXIS_WEB},{@link #ERROR_SOURCE_TWC},
	 *         {@link #ERROR_SOURCE_HOME_NETWORK}
	 */
	public int getErrorSource();

	/**
	 * Method to get the error description.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 * 
	 * @return the errorDesc
	 */
	public String getErrorDescription();

//[FEATURE_SYSTEM_HEALTH_REPORT_START]//
	/**
	 * Method to get system health report on error.
	 * For more details on final report check {@link #SystemReportInfo}
	 *
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 *
	 * @param requestData
	 *            Application has to create {@link RequestData#getRequestData()} and
	 *            set the the mandatory parameters and other interested parameters
	 *
	 * @return system report
	 *            SystemReportInfo object which will have requested report
	 *            In case {@link SystemReportInfo#getReportStatus()} returns {@link SystemReportInfo#ASYNC}
	 *            another ResponseInfo objected will be given via previously registered listener
	 *            {@link #SystemReportListener}
	 * @throws SystemReportException
	 *            If failed to generate system report.
	 *
	 *<p>
	 * <strong>Code Snippet and the sequence of call flows:</strong><br>
	 *<pre>
	 * // Application gets the RequestData object and fill mandatory and other params
	 * RequestData requestData = RequestData.getRequestData()
	 * requestData.setErrorID(SearchFailureResponse.getErrorID())
	 * requestData.setErrorSource(SearchFailureResponse.getErrorSource())
	 * requestData.setAppData("OSD_ID_VALUE")
	 *  // Application has to register listener.
	 * requestData.registerListener(SystemReportListener())
	 *</pre>
	 *</p>
	 * @see SystemReportInfo
	 * @see RequestData
	 */
	public SystemReportInfo getSystemReport(RequestData requestData) throws SystemReportException;
//[FEATURE_SYSTEM_HEALTH_REPORT_END]//
}
