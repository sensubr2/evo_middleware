/******************************************************************************  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 Engine Droid         
 * 	 Task/Module Name 	:	 NPVR
 * 	 File Name			:	 NPVRContantFields            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 3, 2013           
 *****************************************************************************
 */

package com.nds.droid.app.testcases.NPVR.NPVRHelper;



/**
 * <strong>constant used in test cases</strong>
 * */
public interface NPVRContantFields {

	/**
	 * 
	 *invalid contant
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
	int SERVICE_NUMBER_102 = 102;
	int SERVICE_NUMBER_103 = 103;
	/**
	 * service number which does have not nPVR enabled  
	 * 
	 */
	int SERVICE_NUMBER_111 = 111;
	
	/**
	 * waiting time for event to be booked
	 * 
	 */
	int WAIT_TIME_FOR_EVENT_BOOK = 30 * 1000;

	/**
	 * waiting time for tuning
	 * 
	 */
	int WAIT_TIME_FOR_TUNE = 30*1000;
	
	/**
	 * waiting time for record
	 * 
	 */
	int WAIT_TIME_FOR_RECORD = 60*1000;

	/**
	 * clear timer
	 * 
	 */
	int CLEAR_WAITING_TIME = 0;

	
	/**
	 * waiting time to delete an booked event 
	 * 
	 */
	int WAIT_TIME_FOR_EVENT_DELETE = 10*1000;

	/**
	 * Max number booking  
	 * 
	 */
	int MAX_NO_BOOKING = 200;

	/**
	 * 
	 *  The duration to be used by the filter 
	 *  
	 *  */
	 int DEFAULT_EVENT_DURATION = 6 * 60 * 60;

	 /**
	  * 
	  *  AUTO_TUNE_ENABLE  
	  *  
	  *  */
	 int AUTO_TUNE_ENABLE = 1;
	 
	 /**
	  * 
	  *  AUTO_TUNE_DISABLE
	  *  
	  *  */
	 int AUTO_TUNE_DISABLE = 0;
 
	 /**
	  * 
	  *  REMINDER_NOTIFICATION_DURATION 
	  *  
	  *  */
	 int REMINDER_NOTIFICATION_DURATION =300;
	 
	 /**
	  *
	  * Gsa max results
	  * */
	 
	 int MAX_GSA_RESULTS=100;
	 
	 
	 /**
	  * GSA Threshold limit 
	  * */
	 int GSA_THRESHOLD_LIMIT=5;

	 /**
	  *
	  *GSA search waiting time.
	  */
	 int GSA_WIATING_TIME = 5*2000;

	 /**
	  *
	  *NPVR MAX session at time
	  */
	int NPVR_MAX_REQUEST_SESSION = 4;

	/**
	 * 
	 *Event ONE
	 */
	int EVENT_ONE = 1;
	/**
	 * 
	 *Event TWO
	 */
	int EVENT_TWO = 2;

	/**
	 *wait for event list acquire 
	 */
	int WAIT_FOR_EVENT_LIST_ACQUIRE = 120 *1000;

	/**
	 * The retrieval page size
	 */
	public static final int PAGE_SIZE = 5;
	
	
	public static final int LOCAL_PVR = 1;
	
}
