/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  PPM
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerParam.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface for all kind of planner parameters constants
 *  
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerParam</code> provides all the planner parameters constants with
 * their respective group which should be an input value to hash
 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
 * {@link PlannerRequestParamType} when planner request info is being formed
 * using {@link PlannerRequestType} <br>
 * <Note>It provides the value pair in Hash table where key is
 * {@link PlannerRequestParamType}.
 * 
 * @see PlannerRequest
 * @see PlannerRequestInfo#setRequestParams(java.util.Hashtable[])
 * @see PlannerRequestParamType
 */
public interface PlannerParam {

	/**
	 * Interface <code>BookingPriority </code> provides the various booking
	 * priority supported by PPM.<br>
	 * Booking priority should be an input to hash
	 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} when
	 * planner request info is being formed using
	 * {@link PlannerRequestType#BOOK}
	 * 
	 */
	public static interface BookingPriority {
		/* Add booking priority here , if needed */
	}

	/**
	 * Interface <code>BookingType </code> provides the various booking types
	 * supported by PPM.<br>
	 * Booking type should be an input to hash
	 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
	 * {@link PlannerRequestParamType#BOOKING_TYPE} when planner request info is
	 * being formed using {@link PlannerRequestType#BOOK} Note: BookingType are
	 * mask values .
	 */
	public static interface BookingType {
		/*
		 * This field will indicate that the event is not booked. If this type
		 * has been used during booking there will be no effect.
		 */
		// protected static final int NONE = 0;

		/**
		 * To Book the event for recording. <br>
		 * Application needs to fill respective booking strategy as
		 * {@link BookingStrategy#SCHEDULE} for schedule recording or
		 * {@link BookingStrategy#TIMEBASE} for time based recording. <br>
		 * Application needs to fill respective booking recurrence as
		 * {@link BookingRecurrence#SINGLE} for one instance of recording or
		 * {@link BookingRecurrence#MULTIPLE} for multiple instances of [Series]
		 * recording.
		 */
		public static final int RECORD = 0x01;

		/**
		 * To Book the event for reminder. Application needs to fill respective
		 * booking strategy as {@link BookingStrategy#SCHEDULE} for schedule
		 * reminder or {@link BookingStrategy#TIMEBASE} for time based reminder. <br>
		 * Application shall indicate
		 * {@link PlannerRequestParamType#AUTO_TUNE_OPTION} in
		 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} if
		 * its an auto tune reminder. <br>
		 * Application needs to fill respective booking recurrence as
		 * {@link BookingRecurrence#SINGLE} for one instance of reminder or
		 * {@link BookingRecurrence#MULTIPLE} for multiple instances of [Series]
		 * reminders.
		 */
		public static final int REMIND = 0x02;

		/**
		 * To Book the content for Download.
		 */
		public static final int CONTENT_DOWNLOAD = 0x04;

		/**
		 * To Book the content for transcoding.
		 */
		public static final int TRANSCODE = 0x08;

		/**
		 * Content booking pushed by broadcaster through EMM. This constant
		 * required in case of notifying updates o application
		 */
		public static final int XPUSH = 0x10;

		/**
		 * Record Booking triggered remotely by user (For example: through
		 * broadcaster's web portal). <br>
		 * This constant required in case of notifying updates to application
		 */
		public static final int REMOTE_RECORD = 0x20;

		/**
		 * Reminder Booking triggered remotely by user (For example: through
		 * broadcaster's web portal). <br>
		 * This constant required in case of notifying updates to application
		 */
		public static final int REMOTE_REMIND = 0x40;

		/**
		 * PDL download triggered remotely by user (For example: through
		 * broadcaster's web portal). <br>
		 * This constant required in case of notifying updates to application
		 */
		public static final int REMOTE_CONTENT_DOWNLOAD = 0x80;
	}

	/**
	 * Interface <code>BookingRecurrence </code> provides the various recurrence
	 * option for booking supported by PPM.<br>
	 * Booking recurrence should be an input to hash
	 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
	 * {@link PlannerRequestParamType#BOOKING_RECURRENCE} when planner request
	 * info is being formed using {@link PlannerRequestType#BOOK}.
	 */
	public static interface BookingRecurrence {

		/**
		 * To Book the single instance of content/event/service.<br>
		 * Application needs to fill respective {@link BookingType} along with
		 * {@link BookingStrategy} while setting the booking recurrence.
		 */
		public static final int SINGLE = 1;

		/**
		 * To Book the multiple instance of content/event/service.<br>
		 * Application needs to fill respective {@link BookingType} along with
		 * {@link BookingStrategy} while setting the booking recurrence.
		 */
		public static final int MULTIPLE = 2;
	}

	/**
	 * Interface <code>BookingStrategy </code> provides the various strategy
	 * option supported by PPM for booking.<br>
	 * Booking strategy should be an input to hash
	 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
	 * {@link PlannerRequestParamType#BOOKING_STRATEGY} when planner request
	 * info is being formed using {@link PlannerRequestType#BOOK}.
	 */
	public static interface BookingStrategy {

		/**
		 * To Book the content with the strategy as start time [Content
		 * broadcast time]of content.<br>
		 * Application needs to fill respective {@link BookingType} along with
		 * {@link BookingRecurrence} while setting the booking strategy.
		 */
		public static final int SCHEDULE = 1;

		/**
		 * To Book the content with the strategy as system time [Time based
		 * booking].<br>
		 * Application needs to fill respective {@link BookingType} along with
		 * {@link BookingRecurrence} while setting the booking strategy.
		 */
		public static final int TIMEBASE = 2;

		/**
		 * To Book the content with the strategy as on demand. Strategy on
		 * demand indicate on demand booking instances (CONTENT_DOWNLOAD /
		 * TRANSCODE)<br>
		 * Application needs to fill respective {@link BookingType} along with
		 * {@link BookingRecurrence} while setting the booking strategy.
		 */
		public static final int ON_DEMAND = 3;
	}

	/**
	 * Interface <code>BookingUpdateType </code> provides the various option to
	 * upgrade/down-grade the existing booking.<br>
	 * Booking update type should be an input to hash
	 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
	 * {@link PlannerRequestParamType#BOOKING_UPDATE_TYPE} when planner request
	 * info is being formed using {@link PlannerRequestType#UPDATE}
	 */

	public static interface BookingUpdateType {

		/**
		 * Below constant can be used to update the existing recording to series
		 * recording.
		 */

		public static final byte UPDATE_RECORD_TO_SERIES = 1;
		/**
		 * Below constant can be used to update the existing reminder booking to
		 * series booking.
		 */
		public static final byte UPDATE_REMINDER_TO_SERIES = 2;
		/**
		 * Below constant can be used to update the existing reminder booking to
		 * event based record booking.
		 */
		public static final byte UPDATE_REMINDER_TO_RECORD = 3;

		/**
		 * Below constant can be used to update the existing recording to event
		 * based reminder booking.
		 */
		public static final byte UPDATE_RECORD_TO_REMINDER = 4;
		/**
		 * Below constant can be used to update the review buffer event to
		 * record booking.
		 */
		public static final byte UPDATE_REVIEW_BUFFER_TO_RECORD = 5;

		/**
		 * Below constant can be used to update the xpush event to PDL event.
		 */
		public static final byte UPDATE_XPUSH_TO_PDL = 6;
	}

	/**
	 * Interface <code>TargetType</code> provides all the possible traget where
	 * planner request can be formed.
	 * 
	 * Target type should be an input to hash
	 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
	 * {@link PlannerRequestParamType#TARGET_TYPE} when planner request info is
	 * being formed using {@link PlannerRequestType}.
	 * 
	 */
	public static interface TargetType {
		/*
		 * Booking target is NONE. This is a default value.
		 */
		// public static final int NONE = 0;

		/**
		 * Booking target is any (i.e. PPM (Personal planer manager)will decide
		 * the target to be used for booking).Its is also know as auto booking.
		 */
		public static final int ANY = 1;

		/**
		 * Booking target is local hard disk or esata/USB device.
		 */
		public static final int LOCAL_PVR = 2;
		/**
		 * Booking target is network PVR.(i.e. Disk on server).
		 */
		public static final int NETWORK_PVR = 3;
		/**
		 * Booking target is home network PVR. (i.e. Disk of other STB with in
		 * home network)
		 */
		public static final int HOME_NETWORK_PVR = 4;

	}

	/**
	 * Interface <code>BookingCancellationType</code> exposes the constants
	 * which can be used to perform any cancellation or stop operation.<br>
	 * Cancellation type should be an input to hash
	 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
	 * {@link PlannerRequestParamType#CANCELLATION_TYPE} when planner request
	 * info is being formed using {@link PlannerRequestType#CANCEL_BOOKING}
	 */
	public static interface BookingCancellationType {
		/**
		 * This constant can be used to stop any ongoing recording .
		 */
		public static final int STOP_ITEM = 1;
		/**
		 * This constant can be used to cancel and delete any schedule & ongoing
		 * recording .
		 */
		public static final int DELETE_ITEM = 2;
		/**
		 * This constant can be used to cancel & delete any already recorded,
		 * schedule & ongoing recording.
		 */
		public static final int DELETE_SERIES = 3;
		/**
		 * This constant can be used to cancel any schedule series. This is will
		 * retain the existing events which are already recorded.
		 */
		public static final int DELETE_SERIES_RETAIN_ALL_RECORDINGS = 4;

		/**
		 * This constant can be used to deleted all the planner items. This is
		 * applicable to delete all the entries of planner being as
		 * recording,recorded,downloading,downloaded etc.
		 */
		public static final int DELETE_PLANNER = 6;

	}

	/**
	 * 
	 * Interface <code>TBRFrequency </code> provides the constants for time base
	 * recording frequency.<br>
	 * 
	 * @see PlannerTBRInfo#setRecordFrequency(int)
	 */
	public static interface TBRFrequency {

		/**
		 * Time base record recurrence only once in a week like on MONDAY or
		 * WEDNESDAY.
		 */
		public static final int WEEKLY = 1;

		/**
		 * Time base record recurrence from MONDAY to FRIDAY.
		 */
		public static final int MONDAY_TO_FRIDAY = 2;

		/**
		 * Time base record recurrence from SUNDAY to THURSDAY.
		 */
		public static final int SUNDAY_TO_THURSDAY = 3;

		/**
		 * Time base record recurrence Daily(MONDAY to SUNDAY).
		 */
		public static final int DAILY = 4;

		/**
		 * Time base record recurrence Weekends
		 */
		public static final int WEEKEND = 5;

		/**
		 * Time base record recurrence for selected days.
		 */
		public static final int SELECT_DAYS = 6;
	}

	/**
	 * 
	 * Interface <code>TBRSelectedDay </code> provides the constants for time
	 * base recording specific days selection.
	 * 
	 * @see PlannerTBRInfo#setRecordSelectDays(int)
	 * 
	 */
	public static interface TBRSelectedDay {

		/**
		 * Constant for time base record on Sunday.
		 */
		public static final byte SUNDAY = 0x01;
		/**
		 * Constant for time base record on Monday.
		 */
		public static final byte MONDAY = 0x02;
		/**
		 * Constant for time base record on Tuesday.
		 */
		public static final byte TUESDAY = 0x04;
		/**
		 * Constant for time base record on Wednesday.
		 */
		public static final byte WEDNESDAY = 0x08;
		/**
		 * Constant for time base record on Thursday.
		 */
		public static final byte THURSDAY = 0x10;
		/**
		 * Constant for time base record on Friday.
		 */
		public static final byte FRIDAY = 0x20;
		/**
		 * Constant for time base record on Saturday.
		 */
		public static final byte SATURDAY = 0x40;
	}

	/**
	 * Interface <code>SessionParam</code> provides with all kinds of session
	 * related params which needs to be used for creating and managing and
	 * stopping a session
	 */
	public static interface SessionParam {

		/**
		 * Interface <code>SessionType</code> exposes the constants which can be
		 * used to specify the type of session
		 */
		public interface SessionType {

			/**
			 * Session type is download.
			 */
			public static final int DOWNLOAD = 1;

			/**
			 * Session type is transcode.
			 */
			public static final int TRANSCODE = 2;
		}

		/**
		 * Interface <code>SessionStartType</code> provides the various session
		 * start types.
		 */
		public interface SessionStartType {

			/**
			 * Start the session immediately, also can be queued.
			 */
			public static int IMMEDIATE = 1;

			/**
			 * Start the session at a scheduled time
			 */
			public static int SCHEDULED = 2;

			/**
			 * Manually start the session,equivalent to paused by user
			 */
			public static int MANUAL = 3;
		}

		/**
		 * Interface <code>SessionOperationType</code> provides the various
		 * session control operation types.
		 */
		public interface SessionOperationType {

			/**
			 * Re-Start/Resume the session.
			 */
			public static int RESUME = 1;

			/**
			 * Pause the session.
			 */
			public static int SUSPEND = 2;

			/**
			 * Stop the session.
			 */
			public static int STOP = 3;

			/**
			 * Start all the paused /suspended sessions.
			 */
			public static int ENABLE_ALL = 4;

			/**
			 * Pause all the sessions.
			 */
			public static int DISABLE_ALL = 5;
		}

		/**
		 * Interface <code>SessionQueueOption</code> provides the various queue
		 * options for the sessions
		 */
		public interface SessionQueueOption {

			/**
			 * Add to the bottom of the list
			 */
			public static final int ADD_TO_BOTTOM = 1;

			/**
			 * Add to the top of the list
			 */
			public static final int ADD_TO_TOP = 2;
		}

		/**
		 * Interface <code>SessionStartOption</code> provides the various
		 * options for starting the session
		 */
		public interface SessionStartOption {

			/**
			 * Start the session immediately
			 */
			public static final int START_NOW = 1;

			/**
			 * Queue the session and start when turn arrives.
			 */
			public static final int START_IN_TURN = 2;
		}

		/**
		 * Interface <code>SessionConfigInfo</code> provides the session config
		 */
		public interface SessionConfigInfo {

			/**
			 * Reserve disk space on download session creation
			 */
			public static final int RESERVE_DISK_ON_START_FLAG = 0x01;

			/**
			 * Clear previously downloaded contents if any. Use when re-queuing
			 */
			public static final int IGNORE_PREV_TRANSFER_ON_START_FLAG = 0x02;
			/* Add transcoding/transfer specific config info here */
		}

		/**
		 * Interface <code>SessionStopOption</code> provides with the various
		 * session stop options.
		 */
		public interface SessionStopOption {
			/**
			 * When session is completed
			 */
			public static final int NORMAL = 1;

			/**
			 * Remove catalog entry on destroying
			 */
			public static final int REMOVE_HISTORY = 2;
		}

		/**
		 * Interface <code>SessionStatus</code> provides with the various
		 * session notifications.
		 */
		public interface SessionStatus {
			/**
			 * Download/Transcode session is either queued or scheduled
			 */
			public static final int SESSION_STATUS_PENDING = 1;

			/**
			 * Download/Transcode session started
			 */
			public static final int SESSION_STATUS_STARTED = 2;

			/**
			 * Download/Transcode session stopped -- Also check reason for
			 * stopping
			 */
			public static final int SESSION_STATUS_STOPPED = 3;

			/**
			 * Download/Transcode progress update. Current transfer rate is in
			 * Kbps
			 */
			public static final int SESSION_STATUS_PROGRESS = 4;

			/**
			 * Error occured in Download/Transcode session
			 */
			public static final int SESSION_STATUS_ERROR_OCCURED = 5;

			/**
			 * Download/Transcode session is currently waiting prior to retry
			 */
			public static final int SESSION_STATUS_WAITING_FOR_RETRY = 6;

			/**
			 * Retry is attempted
			 */
			public static final int SESSION_STATUS_RETRY_ATTEMPT = 7;

			/**
			 * Download/Transcode transfer Completed.
			 */
			public static final int SESSION_STATUS_COMPLETED = 8;

			/**
			 * Download/Transcode Session is destroyed.
			 */
			public static final int SESSION_STATUS_DESTROYED = 9;

			/**
			 * Download/Transcode session is getting started with redirected URL
			 */
			public static final int SESSION_STATUS_REDIRECT_ATTEMPT = 10;

			/**
			 * MSP Download sessions disabled
			 */
			public static final int SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED = 50;

			/**
			 * MSP Download sessions enabled
			 */
			public static final int SESSION_STATUS_DOWNLOAD_SESSIONS_ENABLED = 51;
			/* Add transcode and transfer specific params if needed */
		}

		/**
		 * Interface <code>SessionDisbaleReason</code> provides with the various
		 * session Disable reason.<br>
		 * It can be queried using
		 * {@link PlannerSessionEvent#getSessionData(int)} only if
		 * {@link PlannerSessionEvent#getSessionStatus()} returns
		 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED}
		 */
		public interface SessionDisbaleReason {

			/**
			 * This session disable reason suggests that session is not disabled
			 * at all.
			 */
			public static final int INVALID = 0;

			/**
			 * This session disable reasons suggested that disabling happened
			 * due to some unexpected reason, such as out of memory.
			 */
			public static final int UNEXPECTED = 1;

			/**
			 * This reason suggests that session disable has happened because of
			 * user requested for disabling. For future use.
			 */
			public static final int USER_REQUESTED = 2;

			/**
			 * This reason suggests a problem with smart card, like card
			 * removed, card invalid or others.
			 */
			public static final int CARD_ERROR = 3;

			/**
			 * This reason suggests that session have been disabled due to
			 * session error.
			 */
			public static final int SESSION_ERROR = 4;

			/**
			 * This reason suggested session have been disabled because of disk
			 * space conflict.
			 */
			public static final int DISK_CONFLICT = 5;

			/**
			 * This reason suggested session have been disabled because network
			 * is not available or network cable may be removed.
			 */
			public static final int NETWORK_UNAVILABLE = 6;

			/**
			 * This reason suggests that session have been disabled due to
			 * system initialization failure.
			 */
			public static final int SYSTEM_INIT_FAILED = 7;

			/**
			 * This reason suggests that session have been disabled as the user
			 * is not entitled to XTV services.
			 */
			public static final int XTV_NOT_ENTITLED = 8;

			/**
			 * This reason suggests that session have been disabled as the user
			 * is not entitled to PDL services. For future use.
			 */
			public static final int PDL_NOT_ENTITLED = 9;

			/**
			 * This reason suggests that session have been disabled as the time
			 * information is not available to STB.
			 */
			public static final int TIME_INFO_UNAVAILABLE = 10;
			/**
			 * This reason suggests that session have been disabled because
			 * system is not in PVR mode. Device removed or not connected.
			 */
			public static final int NOT_IN_PVR_MODE = 11;
			/**
			 * This reason suggests that session have been disabled as system
			 * not entitle for transcoding.
			 */
			public static final int NOT_ENTITLED_SIDELOADING = 12;
			/**
			 * This reason suggests that session have been disabled as smart
			 * card not paired.
			 */
			public static final int SMART_CARD_NOT_PAIRED = 13;
			/**
			 * This reason suggests that session have been disabled as DRM
			 * entity expired.
			 */
			public static final int DRM_IDENTITY_EXPIRED = 14;
			/**
			 * This reason suggests that session have been disabled as DRM
			 * entity renewal fails
			 */
			public static final int DRM_IDENTITY_RENEWAL_FAILED = 15;
			/**
			 * This reason suggests that session have been disabled as DRM
			 * server time out.
			 */
			public static final int DRM_SERVER_TIMEDOUT = 16;
			/**
			 * This reason suggests that session have been disabled as DRM
			 * server communication fails.
			 */
			public static final int DRM_SERVER_COMMUNICATION_FAILED = 17;
		}

		/**
		 * Interface <code>SessionSuspendReason</code> provides with the various
		 * session stop reason.<br>
		 * It can be queried using
		 * {@link PlannerSessionEvent#getSessionData(int)} only if
		 * {@link PlannerSessionEvent#getSessionStatus()} returns
		 * {@link PlannerParam.SessionParam.SessionStatus#SESSION_STATUS_STOPPED}
		 */
		public interface SessionSuspendReason {

			/**
			 * Session Stop Reason is unknown
			 */
			public static final int UNKNOWN = 0;

			/**
			 * Session Stop reason is stopped by user etc.
			 */
			public static final int STOPPED_BY_USER = 1;

			/**
			 * Session Stop reason is stopped because of fatal error.
			 */
			public static final int NON_RETRYABLE_ERROR = 2;

			/**
			 * Session Stop reason is stopped because retry failed.
			 */
			public static final int STOPPED_RETRY_FAILED = 3;

			/**
			 * Session Stop reason when session is stopped for deletion.
			 */
			public static final int STOPPED_FOR_DELETION = 4;

			/**
			 * Session Stop reason is deferred.
			 */
			public static final int DEFERRED = 5;

			/**
			 * Session stopped because of errors such as TCP error, server
			 * error.
			 */
			public static final int RECOVERABLE_ERROR = 6;

			/**
			 * Session Stop the session as credit is insufficient.
			 */
			public static final int INSUFFICIENT_CREDIT_LIMIT = 7;

			/**
			 * Session Stop the session as IPPV slots in the Smart card is full.
			 */
			public static final int IPPV_SLOT_FULL = 8;
			/**
			 * Session Stop reason is no disk space.
			 */
			public static final int IN_SUFFICIENT_DISK_SPACE = 9;
			/**
			 * Session Stop as its aborted by user.
			 */
			public static final int ABORTED_BY_USER = 10;
		}

		/**
		 * Interface <code>SessionError</code> provides information on error
		 * code of the last session.<br>
		 * It can be queried using
		 * {@link PlannerSessionEvent#getSessionLastError()}
		 */
		/*
		 * These values maps to error codes exposed in apippm.h which is mapped
		 * to x37_common.h interface with prefix XSTATUS_IP_
		 */
		public interface SessionError {

			/**
			 * The session failed because of bad NFF file (version, bad syntax
			 * or semantics)
			 */
			public static final int IMPORT_BAD_FILE = 120;

			/**
			 * The session failed because application requested abort of
			 * transaction
			 */
			public static final int USER_ABORT = 121;

			/**
			 * The session failed because server refused to fulfill the request
			 */

			public static final int ACCESS_FORBIDDEN = 122;

			/**
			 * The session failed because server has not understood the request
			 * because of malformed syntax
			 */
			public static final int BAD_REQUEST = 123;

			/**
			 * The function failed because no more data
			 */
			public static final int NAME_LOOKUP_FAILED = 124;
			/**
			 * The session failed because no more data.
			 */
			public static final int NO_DATA = 125;
			/**
			 * The session failed because HTTP protocol error occurred.
			 */

			public static final int PROTO_ERROR = 126;

			/**
			 * The session failed because of a problem with making a socket
			 * connection
			 */
			public static final int SOCKET_CONNECTION_ERROR = 127;

			/**
			 * The session failed because of because TCP error connection
			 */
			public static final int TCP_ERROR = 128;

			/**
			 * The session failed because content moved to another URI.
			 */
			public static final int CONTENT_GONE = 129;

			/**
			 * The session failed because server has not found the requested
			 * URI.
			 */
			public static final int CONTENT_NOT_FOUND = 130;

			/**
			 * The session failed because of invalid URL
			 */
			public static final int INVALID_URL = 131;

			/**
			 * The session failed because the response to the request should be
			 * found under a different URI
			 */
			public static final int OBJECT_REDIRECTED = 132;

			/**
			 * The session failed because of internal error
			 */
			public static final int INTERNAL = 133;

			/**
			 * The session failed because of an error at server
			 */
			public static final int SERVER_ERROR = 134;

			/**
			 * The session failed because of some unspecified error
			 */
			public static final int UNSPECIFIED = 135;

			/**
			 * The session failed because no IP network
			 */
			public static final int IP_NETWORK_DOWN = 136;
			/**
			 * The session failed because connection refused by server
			 */

			public static final int CONNECTION_REFUSED = 137;
			/**
			 * The session failed because communication problem
			 */

			public static final int COMMUNICATION_CONNECTION_ERROR = 138;

			/**
			 * The session failed because signing the NMT114 packets are not
			 * correct
			 */
			public static final int CA_BAD_CARD = 139;

			/**
			 * The session failed because CA content error
			 */
			public static final int CA_CONTENT_ERROR = 140;

			/**
			 * The session failed because missing OECMs at PAS
			 */
			public static final int CA_CONTENT_NOT_FOUND = 141;
			/**
			 * The session failed because the answer is with wrong signature 
			 */

			public static final int CA_INTERNAL = 142;
			/**
			 * The session failed because can not convert packet
			 */

			public static final int SMARTCARD_ERROR = 143;

			/**
			 * The session failed because the file operation
			 * (write/read/other)failed
			 */
			public static final int FILE_ERROR = 144;

			/**
			 * The session failed because of the general error 
			 */
			public static final int FATAL_DOWNLOAD_ERROR = 145;

			/**
			 * The session failed because the server is taking too long to serve
			 * the request  
			 */
			public static final int REQUEST_TIMEOUT = 146;

			/**
			 * The session failed because the server can't supply a portion of
			 * the file the client asked for - eg: HTTP status 416  
			 */
			public static final int REQUEST_OUT_OF_RANGE = 147;

			/**
			 * The session failed because the meta data in file NFF has wrong
			 * event  
			 */
			public static final int META_DATA_WRONG_EVENT = 148;

			/**
			 * The session failed because the meta data in file NFF has wrong
			 * packet number  
			 */
			public static final int META_DATA_WRONG_PACKET = 149;

			/**
			 * The session failed because the meta data in file NFF has wrong
			 * time  
			 */
			public static final int META_DATA_WRONG_TIME = 150;

			/**
			 * The session failed because the meta data in file NFF has out of
			 * order packet number (or time) 
			 */
			public static final int META_DATA_OUT_OF_ORDER = 151;

			/**
			 * The session failed because the meta data in file NFF has missing
			 * event  
			 */
			public static final int META_DATA_MISSING_EVENT = 152;

			/**
			 * The session failed because the meta data in file NFF has
			 * unexpected event  
			 */
			public static final int META_DATA_UNEXPECTED_EVENT = 153;

			/**
			 * The session failed because the invalid value of one of the fields
			 * of the NFF file parameter 
			 */
			public static final int META_DATA_INVALID_PARAM = 154;

			/**
			 * The session failed because the Asset's clear content status from
			 * OIG and the ECM info in NFF file are not matching
			 */
			public static final int CA_SCRAMBLING_INFO_ERROR = 155;

			/**
			 * The session failed because the time it took exceeded allotted
			 * time.
			 */
			public static final int TIME_OUT_ERROR = 156;
			/**
			 * The session failed because the content is in external disk and
			 * the eHDD is not connected.
			 */
			public static final int CONTENT_NOT_AVAILABLE = 157;
			/**
			 * The session failed because the external disk entitlement bit is
			 * not enabled
			 */
			public static final int EHDD_NOT_ENABLED = 158;

		}
	}

	/**
	 * Interface <code>DiskPartitionType</code> provides disk partition types.<br>
	 *
	 * It will be used when application makes request of type
	 * {@link PlannerRequestType#FETCH} for getting
	 * {@link com.nds.epg.system.DiskSpace} Object.<br>
	 */
	public interface DiskPartitionType extends
			com.nds.epg.system.DiskPartitionType {
	}

	/**
	 * Interface <code>FetchDataType</code> provides possible data requests
	 * by Planner Manager.<br>
	 *
	 * It will be used when application makes request of type
	 * {@link PlannerRequestType#FETCH}.<br>
	 */
	public interface FetchDataType {
		/**
		 * Query type to get Disk space object.<br>
		 *
		 * Application has to set the following parameters in request,
		 * {@link PlannerRequestParamType#FETCH_DATA_TYPE},
		 * {@link PlannerRequestParamType#DISK_PARTITION_TYPE},
		 * {@link PlannerRequestParamType#TARGET_TYPE}<br>
		 * for getting disk space information.<br>
		 */
		public static final int DISK_SPACE_DURATION = 1;
		
		
	}

}
