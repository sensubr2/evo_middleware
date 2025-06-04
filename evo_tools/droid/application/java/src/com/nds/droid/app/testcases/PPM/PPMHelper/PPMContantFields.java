package com.nds.droid.app.testcases.PPM.PPMHelper;

import com.nds.epg.si.service.ServiceLocator;

/**
 * <strong>constant used in test cases</strong>
 * */
public interface PPMContantFields {

	/**
	 * 
	 * invalid contant
	 */
	int INVALID = -1;

	/**
	 * service number
	 * 
	 */

	int SERVICE_NUMBER_101 = 101;

	/**
	 * service number
	 * 
	 */
	int SERVICE_NUMBER_001 = 001;
	int SERVICE_NUMBER_002 = 002;
	int SERVICE_NUMBER_021 = 021;
	int SERVICE_NUMBER_103 = 103;
	int SERVICE_NUMBER_104 = 104;
	int SERVICE_NUMBER_102 = 102;
	int NON_RECORDABLE_SERVICE_107 = 107;
	int SERVICE_NUMBER_109 = 109;
	int SERVICE_NUMBER_112 = 112;
	int SERVICE_NUMBER_114 = 114;
	int SERVICE_NUMBER_115 = 115;
	int SERVICE_NUMBER_116 = 116;
	int SERVICE_NUMBER_117 = 117;
	int SERVICE_NUMBER_118 = 118;
	int SERVICE_NUMBER_120 = 120;
	int SERVICE_NUMBER_972 = 972;
	int SERVICE_NUMBER_989 = 989;
	
	/**
	 * service number which does have not nPVR enabled
	 * 
	 */
	int SERVICE_NUMBER_111 = 111;

	/**
	 * waiting time for event to be booked
	 * 
	 */
	int WAIT_TIME_FOR_EVENT_BOOK = 10 * 1000;

	/**
	 * waiting time for tuning
	 * 
	 */
	int WAIT_TIME_FOR_TUNE = 10 * 1000;

	/**
	 * waiting time for record
	 * 
	 */
	int WAIT_TIME_FOR_RECORD = 20 * 1000;

	/**
	 * clear timer
	 * 
	 */
	int CLEAR_WAITING_TIME = 0;

	/**
	 * waiting time to delete an booked event
	 * 
	 */
	int WAIT_TIME_FOR_EVENT_DELETE = 10 * 1000;

	int WAIT_TIME_FOR_PDL_COMPLETE = 60 * 1000;
	
	int WAIT_TIME_FOR_STREAM_PROCESS = 10 * 1000;

	/**
	 * Max number booking
	 * 
	 */
	int MAX_NO_BOOKING = 200;

	/**
	 * 
	 * The duration to be used by the filter
	 * 
	 * */
	int DEFAULT_EVENT_DURATION = 6 * 60 * 60;

	/**
	 * 
	 * AUTO_TUNE_ENABLE
	 * 
	 * */
	int AUTO_TUNE_ENABLE = 1;

	/**
	 * 
	 * AUTO_TUNE_DISABLE
	 * 
	 * */
	int AUTO_TUNE_DISABLE = 0;

	/**
	 * 
	 * REMINDER_NOTIFICATION_DURATION
	 * 
	 * */
	int REMINDER_NOTIFICATION_DURATION = 300;

	/**
	 * 
	 * Gsa max results
	 * */

	int MAX_GSA_RESULTS = 100;

	/**
	 * GSA Threshold limit
	 * */
	int GSA_THRESHOLD_LIMIT = 5;

	/**
	 * 
	 * GSA search waiting time.
	 */
	int GSA_WIATING_TIME = 5 * 2000;

	/**
	 * 
	 * NPVR MAX session at time
	 */
	int NPVR_MAX_REQUEST_SESSION = 4;

	/**
	 * 
	 * Event ONE
	 */
	int EVENT_ONE = 1;
	/**
	 * 
	 * Event TWO
	 */
	int EVENT_TWO = 2;

	/**
	 * wait for event list acquire
	 */
	int WAIT_FOR_EVENT_LIST_ACQUIRE = 180 * 1000;
	
	int EXTEND_STALL_TIME = 22 * 1000;

	int WAIT_FOR_PDL_CONFIG = 6 * 60 * 1000;

	/**
	 * The retrieval page size
	 */
	public static final int PAGE_SIZE = 5;

	public static final int LOCAL_PVR = 1;

	static final int FUTURE_TIME_SECS = 1800;

}
