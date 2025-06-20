/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.voice
 *  File Name           :  ResponseStatus.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <code>ResponseStatus</code> provides various response status constants
 * exposed to application
 *
 */
public interface ResponseStatus {

	/** *********** status codes ************* */
	/**
	 * response status Invalid
	 */
	public static final byte STATUS_INVALID = 0;

	/**
	 * response status success
	 */
	public static final byte STATUS_SUCCESS = 1;

	/**
	 * response status failure
	 */
	public static final byte STATUS_FAILED = 2;

	/**
	 * the requested action did not complete as expected, and that retrying is
	 * suggested. <strong>NOTE:</strong>If status is STATUS_QUERY_RETRY,
	 * Application can further get specific error code using
	 * {@link VoiceRecognitionStatusInfo#getErrorCode}
	 */
	public static final byte STATUS_QUERY_RETRY = 3;

	/**
	 * the requested action did not complete as expected, some error occured.
	 * <strong>NOTE:</strong>If status is STATUS_QUERY_ERROR, Application can
	 * further get specific error code using
	 * {@link VoiceRecognitionStatusInfo#getErrorCode}
	 */
	public static final byte STATUS_QUERY_ERROR = 4;

	/**
	 * Request is not formed correctly (for example, missing mandatory fields)
	 */
	public static final byte STATUS_BAD_REQUEST = 5;

	/**
	 * Requester is not authorized to use the requested service
	 */
	public static final byte STATUS_UNAUTHORIZED = 6;

	/**
	 * Server couldn't handle request because of internal error.
	 */
	public static final byte STATUS_SERVER_ERROR = 7;

	/**
	 * Error received from Input source (remote) <strong>NOTE:</strong>If status
	 * is STATUS_SOURCE_ERROR, Application can further get specific error code
	 * using {@link VoiceRecognitionStatusInfo#getErrorCode}
	 */
	public static final byte STATUS_SOURCE_ERROR = 8;

	/**
	 * Constant to be used to Return when error occurred during HTTP
	 * communication or internal error in HTTP. <strong>NOTE:</strong>If status
	 * is STATUS_HTTP_COMM_ERROR, Application can further get specific error
	 * code using {@link VoiceRecognitionStatusInfo#getErrorCode}
	 */
	public static final byte STATUS_HTTP_COMM_ERROR = 9;

	/**
	 * Received timeout response from server
	 */
	public static final byte STATUS_TIMEOUT = 10;

	/**
	 * Received Invalid parameter from core
	 */
	public static final byte STATUS_INVALID_PARAMETER = 11;

	/**
	 * Received an empty response from server
	 */
	public static final byte STATUS_EMPTY_FINAL_RESPONSE = 100;

	/**
	 * Server returned invalid response
	 */
	public static final byte STATUS_RESPONSE_ERROR = 101;

	/** *********** Speech listening events ************* */
	/**
	 * Invalid event
	 */
	public static final byte VOICE_DATA_EVENT_INVALID = 0;

	/**
	 * Speech listening started/initiated
	 */
	public static final byte VOICE_DATA_EVENT_START = 1;

	/**
	 * listening to speech stopped
	 */
	public static final byte VOICE_DATA_EVENT_STOP = 2;

	/**
	 * Valid speech starts
	 */
	public static final byte VOICE_DATA_EVENT_BEGIN_OF_SPEECH = 3;

	/**
	 * Confirming valid speech start
	 */
	public static final byte VOICE_DATA_EVENT_CONFIRM_OF_SPEECH = 4;

	/**
	 * End of speech input
	 */
	public static final byte VOICE_DATA_EVENT_END_OF_SPEECH = 5;

	/**
	 * Voice recognition transaction gets completed. No further call is
	 * expected.
	 */
	public static final byte VOICE_DATA_EVENT_TRANSACTION_COMPLETED = 6;

	/** ******************** Error Id ************************* */
	/**
	 * Invalid error id
	 */
	public static final byte VOICE_ERROR_RESP_ID_INVALID = 0;

	/**
	 * generic error id
	 */
	public static final byte VOICE_ERROR_RESP_ID_GENERAL = 1;

	/**
	 * Extended error code for Error status STATUS_SOURCE_ERROR, to indicate
	 * Format mismatch received from Input source (Remote)
	 */
	public static final byte VOICE_ERROR_RESP_ID_AUDIO_FORMAT_MISMATCH = 2;

	/**
	 * Extended error code for Error status STATUS_SOURCE_ERROR, to indicate
	 * Audio data is not received from Input source (Remote)
	 */
	public static final byte VOICE_ERROR_RESP_ID_AUDIO_DATA_NOT_STARTED = 3;

	/**
	 * Extended error code for Error status STATUS_SOURCE_ERROR, to indicate
	 * Audio data is lost when received from Input source (Remote)
	 */
	public static final byte VOICE_ERROR_RESP_ID_AUDIO_DATA_LOSS = 4;

	/** *********** Error Id specific to STATUS_HTTP_COMM_ERROR ************* */
	/**
	 * Extended error code for Error status STATUS_HTTP_COMM_ERROR, to indicate
	 * that STB couldn't resolve host name of HTTP server.
	 */
	public static final int VOICE_ERROR_RESP_ID_HTTP_COULDNT_RESOLVE_HOST = 5;

	/**
	 * Extended error code for Error status STATUS_HTTP_COMM_ERROR, to indicate
	 * that STB couldn't connect to HTTP server.
	 */
	public static final int VOICE_ERROR_RESP_ID_HTTP_COULDNT_CONNECT = 6;

	/**
	 * Extended error code for Error status STATUS_HTTP_COMM_ERROR, to indicate
	 * that STB couldn't create SSL connection to reach HTTP server.
	 */
	public static final int VOICE_ERROR_RESP_ID_HTTP_SSL_COULDNT_CONNECT = 7;

	/**
	 * Extended error code for Error status STATUS_HTTP_COMM_ERROR, to indicate
	 * that STB couldn't use proper SSL certificate to reach HTTP server.
	 */
	public static final int VOICE_ERROR_RESP_ID_HTTP_SSL_CERTIFICATE_ISSUE = 8;

	/** *********** Error Id specific to STATUS_QUERY_ERROR ************* */
	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * STB used INVALID params to reach HTTP server.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_INVALID_PARAMS = 100;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with UNKNOWN params.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_UNKNOWN_PARAMS = 101;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with No command action found in server.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_NO_COMMAND_ACTION_FOUND = 102;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with resource init failed in server.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_RESOURCE_INIT_FAILED = 103;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with result processing failed.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_RESULT_PROCESSING_FAILURE = 104;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with Recognition start failed.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_RECOGNITION_START_FAILURE = 105;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with DB related issues in server.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_IN_DB_SETTINGS = 106;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with authentication failed.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHENTICATION_FAILURE = 107;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with internal resource disconnected in server.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_RESOURCE_DISCONNECTED = 108;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with UNKNOWN error.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_UNKNOWN_ERROR = 109;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with MAX limit reached.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_MAX_LIMIT = 110;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with user blacklisted by server.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_USER_BLACKLISTED = 111;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with Authorize issues.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_AUTHORIZE_ERROR_GENERAL = 112;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with client connection/disconnection issues.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_CLIENT_ERROR = 113;

	/**
	 * Extended error code for Error status STATUS_QUERY_ERROR, to indicate that
	 * server returned error with invalid codec.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_ERROR_INVALID_CODEC = 114;

	/** *********** Error Id specific to STATUS_QUERY_RETRY ************* */
	/**
	 * Extended error code for Error status STATUS_QUERY_RETRY, to indicate that
	 * server requested to resend the data with unknown reason.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_RETRY_REASON_UNKNOWN = 200;

	/**
	 * Extended error code for Error status STATUS_QUERY_RETRY, to indicate that
	 * server requested to resend the data with recognition not found reason.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_RETRY_AUDIO_NOT_MATCHED_WITH_SERVER = 201;

	/**
	 * Extended error code for Error status STATUS_QUERY_RETRY, to indicate that
	 * server requested to resend the data with empty audio reason.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_RETRY_EMPTY_AUDIO_RECEIVED = 202;

	/**
	 * Extended error code for Error status STATUS_QUERY_RETRY, to indicate that
	 * server requested to resend the data with recognition timeout reason.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_RETRY_RECOGNITION_TIMEOUT = 203;

	/**
	 * Extended error code for Error status STATUS_QUERY_RETRY, to indicate that
	 * server requested to resend the data with General failure reason.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_RETRY_GENERAL_FAILURE = 204;

	/**
	 * Extended error code for Error status STATUS_QUERY_RETRY, to indicate that
	 * server requested to resend the data with Speech too early reason.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_RETRY_SPEECH_TOO_EARLY = 205;

	/**
	 * Extended error code for Error status STATUS_QUERY_RETRY, to indicate that
	 * server requested to resend the data with too much speech reason.
	 */
	public static final int VOICE_ERROR_RESP_ID_QUERY_RETRY_TOO_MUCH_SPEECH = 206;

	/**
	 * ***** Error Id specific to Voice command on STATUS_SERVER_ERROR ***
	 * 
	 */
	/**
	 * Received input parameter error from Server
	 */
	public static final int VOICE_COMMAND_ERROR_RESP_ID_INPUT_PARAMETER_ERROR = 301;

	/**
	 * Internal error in schema in Server
	 */
	public static final int VOICE_COMMAND_ERROR_RESP_ID_INTERNAL_ERROR_IN_SCHEMA_FILE = 302;

	/**
	 * The request command is missing in Server
	 */
	public static final int VOICE_COMMAND_ERROR_RESP_ID_COMMAND_MISSING_IN_SERVER_ERROR = 303;

	/**
	 * Server Internal Error
	 */
	public static final int VOICE_COMMAND_ERROR_RESP_ID_INTERNAL_SERVER_ERROR = 304;
}
