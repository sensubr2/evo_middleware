/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamStateEvent.java								*
 *  Author              :  Ajith J                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class holding stream state data, received through   *
 *						   StreamstateListenerEx notification					*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * The StreamStateEvent provides the current stream state. StreamStateEvent
 * Object can obtained only through StreamStateListenerEx notification. As of
 * now StreamStateEvent will provide the following information: stream type
 * (LIVE or PLAYBACK or RB_PLAYBACK), stream state (see stream state constants
 * defined in this interface) and reason code (see reason code constants defined
 * in this interface). However StreamStateEvent can be extended in future if
 * requirements arise.
 *
 * @see StreamStateListenerEx
 */

public interface StreamStateEvent {

    /**
     * Notification type that a new Stream has been started.
     */
    public static final int STREAM_STATE_STARTED = 0;

    /**
     * Notification type that a currently running Stream has been stopped
     */
    public static final int STREAM_STATE_STOPPED = 1;

    /**
     * Notification that the requested stream start has failed.
     */
    public static final int STREAM_STATE_START_FAILED = 2;

    /**
     * Reason code that the stream playback was stopped succesfully, with no
     * errors.
     */
    public static final int REASON_CODE_OK = 0;

    /**
     * Reason code that the stream playback was stopped by the user.
     */
    public static final int REASON_CODE_USER_REQUESTED = 1;

    /**
     * Reason code that the stream playback failed due to a file access error at
     * the server.
     */
    public static final int REASON_CODE_FILE_ERROR = 2;

    /**
     * Reason code that the stream playback failed as the server is down or not
     * on the network.
     */
    public static final int REASON_CODE_IP_SERVER_ERROR = 3;

    /**
     * Reason code that the stream playback failed as the client lost the
     * network connection.
     */
    public static final int REASON_CODE_IP_NETWORK_DOWN = 4;

    /**
     * Reason code that the stream playback failed as the socket connect request
     * failed.
     */
    public static final int REASON_CODE_IP_CONNECT_REQ_FAILED = 5;

    /**
     * Reason code that the stream playback failed as the Server has reached the
     * maximum number of supported clients.
     */
    public static final int REASON_CODE_IP_MAX_SESSION_REACHED = 6;

    /**
     * Reason code that the stream playback failed due to an error in the
     * Client/Server Verifier handshake.
     */
    public static final int REASON_CODE_IP_ACCESS_DENIED = 7;

    /**
     * Reason code that the stream playback failed as the socket read timed out.
     */
    public static final int REASON_CODE_HTTP_REQUEST_TIMED_OUT = 8;

    /**
     * Reason code that the stream playback failed as recorded content is
     * in external disk and user is not authorized to access the disk.
     */
    public static final int REASON_CODE_EHDD_NOT_ENABLED = 9;

    /**
     * Reason code that the stream playback failed due to a tuner conflict.
     * This is introduced for TBR on a single tuner box with DVRLite.
     * The review buffer playback will not occur due to the tuner conflict
     */
    public static final int REASON_CODE_TUNER_CONFLICT = 12;

    /**
     * Reason code that the stream Stopped as Media Gateway Server is not
     * responding.
     */
    public static final int REASON_CODE_MGW_NOT_RESPONDING = 13;

    /**
     * Reason code that the stream Stopped as Media Gateway Server Reached to
     * Max Connection Limit.
     */
    public static final int REASON_CODE_MGW_MAX_CONNECTIONS_REACHED = 14;

    /**
     * Reason code that the stream Stopped as Communication Error from Media
     * Gateway Server.
     */
    public static final int REASON_CODE_MGW_COMMUNICATION_ERROR = 15;

    /**
     * Reason code that the stream playback failed due to no disk space.
     * This is introduced for single tuner box with DVRLite.
     * The review buffer playback will not occur due to no disk space.
     * TODO: THIS REASON CODE SHALL HANDLE ALL DISK FULL SCENARIOS, ONCE STREAMLINED, CURRENTLY HANDLES ONLY TBR SPECIFIC USECASE.
     */
    public static final int REASON_CODE_DISK_FULL = 16;

    /**
     * Stream playback failed. Reason invalid response from PRM server
     */
    public static final int REASON_CODE_PRM_RESPONSE_PARAM_ERROR = 17;

    /** 
     * Stream playback failed. Reason client internal error 
     */
    public static final int REASON_CODE_PPSC_INTERNAL_ERROR = 19;

    /** 
     * Stream playback failed. Reason communication with server failed. 
     */
    public static final int REASON_CODE_PPS_COMMUNICATION_ERROR = 20;
    
    /**
     * Stream playback failed. Reason unexpected condition was encountered
     * and no more specific message is suitable
     */
    public static final int REASON_CODE_PPS_INTERNAL_SERVER_ERROR = 21;
    
    /**
     * Stream playback failed. Reason the server does not recognize the request method
     */
    public static final int REASON_CODE_PPS_SERVER_NOT_IMPLEMENTED = 22;

    /**
     * Stream playback failed. Reason the server is currently unavailable
     * (because it is overloaded or down for maintenance)
     */
    public static final int REASON_CODE_PPS_SERVICE_UNAVAILABLE = 23;
    
    /**
     * Stream playback failed. Reason the server cannot or will not process the request due
     * to something that is perceived to be a client error (e.g., malformed request syntax, 
     * invalid request message framing, or deceptive request routing)
     */
    public static final int REASON_CODE_PPS_BAD_REQUEST = 24;

    /**
     * Stream playback failed. Reason the requested resource could not be found.
     */
    public static final int REASON_CODE_PPS_RESOURCE_DOES_NOT_EXIST = 25;

    /**
     * Stream playback failed. Reason the requested resource is only capable of
     * generating content not acceptable according to the Accept headers sent in the request.
     */
    public static final int REASON_CODE_PPS_INVALID_ACCEPT_HEADER = 26;

    /**
     * Stream playback failed. Reason the server timed out waiting for the request.
     */
    public static final int REASON_CODE_PPS_TRANSACTION_TIMEOUT = 27;
    
    /**
     * Stream playback failed. Reason the missing metadata.
     */
    public static final int REASON_CODE_PPS_MISSING_METADATA = 28;

    /**
     *  Stream playback failed. Reason the request was a valid request,but authentication is required.
     */
    public static final int REASON_CODE_PPS_NOT_AUTHORIZED = 29;

    /**
     * Stream playback failed. Reason undefined.
     */
     public static final int REASON_CODE_PPS_UNKNOWN = 30;
     
    /**
     * Get the current stream state.
     * 
     * @return stream state
     * @see STREAM_STATE_STARTED
     * @see STREAM_STATE_STOPPED
     * @see STREAM_STATE_START_FAILED
     */
    public int getStreamState();

    /**
     * Get the stream type of current stream.
     *
     * @return stream type
     * @see StreamType.LIVE
     * @see StreamType.PLAYBACK
     * @see StreamType.RB_PLAYBACK
     */
    public int getStreamType();

    /**
     * Get the reason for which the stream state notification was sent. This can
     * be used to handle playback errors. If there is any error which resulted
     * in StreamStateListenerEx notification then the reason code can give more
     * information about it. See the reason codes defined in this interface.
     *
     * @return notification reason code
     */
    public int getReasonCode();
}
