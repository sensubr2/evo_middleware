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
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi								*
 *  File Name           :  IRecordReasonCode            						*
 *  Author              :                                                   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to describe various record failure reasonws.		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Aug 11 2006 16:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.iXTV.xtvsi;

/**
 * <code>IRecordReasonCode</code>Interface Provides the values of the Recording
 * Failed reason. This is used to know the reason when the XtvEvent status is
 * partial recording or Failed recording.
 */

public interface IRecordReasonCode {

	/**
	 * When the user expilictly stops the recording during the recording
	 * process.
	 */
	public static final int OK = 0;

	/**
	 * When the user expilictly stops the recording during the recording
	 * process.
	 */
	public static final int USER_REQUESTED = 1;

	/**
	 * Recording restarted after recording toggle, in which a recording of an
	 * event started, stopped, and restarted recording.
	 */
	public static final int RECORD_RESUMED = 2;

	/**
	 * STB was off when the program was broadcast
	 */
	public static final int TIME_PASSED = 3;

	/**
	 * Lack of disk space available.
	 */
	public static final int LOW_DISK_SPACE = 4;

	/**
	 * Reserved value
	 */
	public static final int RESERVED_1 = 5;

	/**
	 * Power off or crash in middle of recording should result. Recovery process
	 * not initiated
	 */
	public static final int RECORD_NEVER_ENDED = 6;

	/**
	 * Reserved value
	 */
	public static final int RESERVED_2 = 7;

	/**
	 *Power off or crash in midst of recording, recovery process failed
	 */
	public static final int PFR_FAILURE = 8;

	/**
	 *Notifications never arrived to stop a recording
	 */
	public static final int TIMEOUT = 9;

	/**
	 * Lack of the availability of the tuner
	 */
	public static final int TUNER_UNAVAILABLE = 10;

	/**
	 *Power off or crash in midst of recording, recovery process Successful
	 */
	public static final int PFR_SUCCESS = 11;

	/**
	 *Failed to unrealize the previously used hardware path
	 */
	public static final int UNREALIZE_FAIL = 12;

	/**
	 *Pipe realize failure
	 */
	public static final int REALIZE_FAIL = 13;

	/**
	 *Failed to retrieve SVL handle
	 */
	public static final int SVL_FAIL = 14;

	/**
	 *Failed to retrieve SVL index using channel key
	 */
	public static final int SVL_INDEX_FAIL = 15;

	/**
	 *The currently broadcast program is scheduled after the program that was
	 * requested to record. Therefore the program that was requested to record
	 * was missed.
	 */
	public static final int CURRENT_EVENT_IS_LATER = 16;

	/**
	 *The content could not be run due to CA error
	 */
	public static final int CA_NORUN = 17;

	/**
	 *The content was stopped due to CA error
	 */
	public static final int CA_STOPPED = 18;

	/**
	 *The recorded file was faulty
	 */
	public static final int FILE_ERROR = 19;

	/**
	 * Recording booked after scheduled program start time.
	 */
	public static final int BOOKED_AFTER_PROGRAM_STARTED = 20;

	/**
	 * Failed to tune due to "no signal"
	 */
	public static final int TUNE_FAILED = 21;

	/**
	 * Failed to retrieve SDT handle
	 */
	public static final int SERVICE_FAILED = 22;

	/**
	 * Failed because of XTV Shutdown
	 */
	public static final int MW_SHUTDOWN = 23;

	/**
	 * Streaming on an xconnection has stopped due to an unknown reason.
	 */
	public static final int RECORD_FAILED = 24;

	/**
	 * Failed to tune for reason other than "no signal"
	 */
	public static final int PROGRAM_FAILED = 25;

	/**
	 * Failed to retrieve one of the essential streams.
	 */
	public static final int STREAM_FAILED = 26;

	/**
	 * The user requested to cancel this program through an interactive conflict
	 * session.
	 */
	public static final int CONFLICT_USER_REQUEST = 27;

	/**
	 * Recording was stopped unexpectedly and no other reason is supplied.
	 */
	public static final int RECORD_STOPPED = 28;

	/**
	 * The card was not inserted in the STB when starting to record.
	 */
	public static final int SMART_CARD_UNAVAILABLE = 29;

	/**
	 * The XTV subscription was not set in the card when starting to record.
	 */
	public static final int UNAUTHORIZED = 30;

	/**
	 *An unknown conditional access error occurred.
	 */
	public static final int CA_UNKNOWN = 31;

	/**
	 * Loss of signal during the recording process.
	 */
	public static final int SIGNAL_LOSS = 32;

	/**
	 * Recording stopped since higher priority program should have started.
	 */
	public static final int CONFLICTED = 33;

	/**
	 * Conflicts with another program due to schedule changes.
	 */
	public static final int CONFLICT_SCHEDULE_CHANGE = 34;

	/**
	 * Service unknown
	 */
	public static final int SERVICE_NON_AVAILABLE = 35;

	/**
	 * File wasn't found during cleanup process at boot time.
	 */
	public static final int DELETED = 36;

	/**
	 * File chop & save action failed for that event.
	 */
	public static final int FILE_NOT_FULLY_SAVED = 37;

	/**
	 * The program is broadcast using a streaming type that is not supported by
	 * the STB (e.g. HD channels on a non-HD STB).
	 */
	public static final int UNSUPPORTED_STREAM_TYPE = 38;

	/**
	 * The recording was stopped due to a disk test asked by the viewer
	 */
	public static final int DISK_CHECK = 39;

	/**
	 * unknown error reason
	 */
	public static final int UNKNOWN_ERROR = 40;

	/**
	 * unknown Warning reason
	 */
	public static final int UNKNOWN_WARNING = 41;

	/**
	 * There was no valid tier table in the STB at the event record time
	 */
	public static final int WRONG_TIER_TABLE = 42;

	/**
	 * FECM Available but not authorized; No purchase options from FECM bundle
	 */
	public static final int CA_NO_PERMISSIONS = 43;

	/**
	 * The event is not part of its signup group any more
	 */
	public static final int WRONG_CONTENT_GROUP = 44;

	/**
	 * The event has been marked as disappeared
	 */
	public static final int DISAPPEARED = 45;

	/* Error codes from 46 to 98 were exposed in DownloadReasonCode.java */

	/**
	 * Recording failure due to Thermal Shutdown.
	 */
	public static final int THERMAL_SHUTDOWN = 99;

	/**
	 * For IP connection - Error during connection config
	 */
	public static final int CONNECTION_ERROR = 100;

	/**
	 * For IP connection - HTTP request time out
	 */
	public static final int HTTP_REQUEST_TIMED_OUT = 101;

	/**
	 * For IP connection - Bad HTTP request
	 */
	public static final int HTTP_BAD_REQUEST = 102;

	/**
	 * For IP connection - Bad HTTP Protocol error
	 */
	public static final int HTTP_PROTOCOL_ERR = 103;

	/**
	 * For IP connection - Connection request failed
	 */
	public static final int CONNECT_REQ_FAILED = 104;

	/**
	 * For IP connection - HTTP internal error
	 */
	public static final int HTTP_INTERNAL_ERROR = 105;

	/**
	 * For IP connection - Server error
	 */
	public static final int SERVER_ERROR = 106;

	/**
	 * For IP connection - Network down
	 */
	public static final int NETWORK_DOWN = 107;

	/**
	 * For IP connection - Connection refused
	 */
	public static final int CONNECTION_REFUSED = 108;

	/**
	 * For IP connection - Access denied
	 */
	public static final int ACCESS_DENIED = 109;

	/**
	 * For IP connection - DNS failed
	 */
	public static final int DNS_FAILED = 110;

	/**
	 * For IP connection - error unspecified
	 */
	public static final int ERROR_UNSPECIFIED = 111;

	/**
	 * For IP connection - protocol not supported
	 */
	public static final int PROTOCOL_NOT_SUPPORTED = 112;

	/**
	 * For ABR - pointer file acquistion failed
	 */
	public static final int ABR_POINTER_FILE_ACQUISITION_FAILED = 113;

	/**
	 * For ABR - bitrate not supported
	 */
	public static final int ABR_AVAILABLE_BITRATE_NOT_SUPPORTED = 114;

	/**
	 * For ABR - pointer file service not available
	 */
	public static final int ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE = 115;

	/**
	 * For ABR - metadata is not available
	 */
	public static final int ABR_META_DATA_IS_NOT_AVAILABLE = 116;

	/**
	 * PMT is not available
	 */
	public static final int PMT_IS_NOT_AVAILABLE = 117;

	/**
	 * underflow observed
	 */
	public static final int EVENT_UNDERFLOW = 118;

	/* Error codes from 119 to 125 & 128 were exposed in DownloadReasonCode.java */
	/* Error code 126 is exposed in RecordReasonCode.java */

	/**
	 * Recording was stopped due removal of external device in dvrlite
	 */
	public static final int DEVICE_ACTIVITY_STOPPED = 127;

	/**
	 * MR-DVR Server reached maximum supported clients
	 */
	public static final int MAX_SESSION_REACHED = 129;

	/**
	 * Pluggable DTT tuner not connected (Viasat DTT)
	 */
	public static final int TUNER_DEVICE_NOT_CONNECTED = 130;

	/**
	 * For DTT service recording booked earlier and box gets rebooted without
	 * signal. Core can't return appropriate error code
	 */
	public static final int UNKNOWN_SERVICE = 131;

	/**
	 * Underflow observed
	 */
	public static final int UNDERFLOW = 132;

	/**
	 * Underflow recovered
	 */
	public static final int UNDERFLOW_RECOVERED = 133;

	/**
	 * File start failed
	 */
	public static final int START_FAILED = 134;

	/**
	 * CODEC configuration failed
	 */
	public static final int CODEC_CONFIG_FAILED = 135;

	/**
	 * Configuration of tuner failed
	 */
	public static final int TUNER_CONFIG_FAILED = 136;

	/**
	 * Configuration of file source failed
	 */
	public static final int FILE_SRC_CONFIG_FAILED = 137;

	/**
	 * Demux Initialization failed
	 */
	public static final int DEMUX_INIT_FAILED = 138;

	/**
	 * xconnection Configuration timedout
	 */
	public static final int XCONN_CONFIG_TIMEDOUT = 139;

	/**
	 * Run timed out
	 */
	public static final int XCONN_RUN_TIMEDOUT = 140;

	/**
	 * Recording triggere failed with unknown error
	 */
	public static final int REC_TRIGGER_FAILED_UNKNOWN = 141;

	/**
	 * xconnection Run  failed
	 */
	public static final int RUN_FAILED = 142;

	/**
	 * No enough content to play
	 */
	public static final int NOT_ENOUGH_CONTENT = 143;

	/**
	 * DRM license localisation issue
	 */
	public static final int DRM_LICENSE_LOCALISATION_NOT_ALLOWED = 152;

	/**
	 * DRM license not valid
	 */
	public static final int DRM_NOT_ENTITLED = 153;

	/**
	 * DRM license expired
	 */
	public static final int DRM_ENTITLEMENT_EXPIRED = 154;

	/**
	 * DRM identity renewal was failed
	 */
	public static final int DRM_IDENTITY_RENEWAL_FAILED = 155;

	/**
	 * DRM server not reachable
	 */
	public static final int DRM_SERVER_COMMUNICATION_FAILED = 156;

	/**
	 * DRM server timeout
	 */
	public static final int DRM_SERVER_COMMUNICATION_TIMEDOUT = 157;

	/**
	 * CA descrambling is not allowed by DRM
	 */
	public static final int DRM_CA_DESCRAMBLING_NOT_ALLOWED = 158;
	
	/**
	 * DRM domain is not valid
	 */
	public static final int DRM_DOMAIN_RESTRICTED = 159;
	
	/**
	 * DRM license invalid encryption
	 */
	public static final int DRM_LICENSE_INVALID_ENCRYPTION_SCHEME = 160;

	/**
	 * DRM Sub license is missing
	 */
	public static final int DRM_SUBLICENSE_MISSING = 161;

	/**
	 * DRM license template issue
	 */
	public static final int DRM_LICENSE_TEMPLATE_ERROR = 162;

	/**
	 * DRM access is not allowed
	 */
	public static final int DRM_ACCESS_DENIED = 163;

	/**
	 * DRM concurrency error
	 */
	public static final int DRM_CONCURRENCY_ERROR = 164;

	/**
	 * DRM license template missing
	 */
	public static final int DRM_LICENSE_TEMPLATE_MISSING = 165;
	
	/**
	 * DRM security device error
	 */
	public static final int DRM_SEC_DEVICE_ERROR = 166;
	
	/**
	 * DRM launch SDLL failed
	 */
	public static final int DRM_LAUNCH_SDLL_FAIL = 167;
	
	/**
	 * DRM missing activation data
	 */
	public static final int DRM_MISSING_ACTIVATION_DATA = 168;
	
	/**
	 * DRM no device error
	 */
	public static final int DRM_NO_DEVICE_ERROR = 169;
	
	/**
	 * Last Error Code
	 */
	public static final int UNKNOWN = 144;

}

