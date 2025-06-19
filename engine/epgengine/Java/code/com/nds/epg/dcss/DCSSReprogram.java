/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.				       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  epgengine                                           	*
 *  Task/Module Name    :  com.nds.epg.dcss										*
 *  File Name           :  DCSSReprogram.java		            				*
 *  Author              :  Sandesh Mainkar                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  class  to deal with various DCSS Reprogram modules	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   															 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_DCSS_REPROGRAMMING_START]//
package com.nds.epg.dcss;

import com.nds.core.dcss.DCSSException;
import com.nds.core.dcss.DCSSReprogramManagerImpl;

/**
 * DCSSReprogram is an abstract class that provides various dCSS related functionalities such as
 *  startReprogramming, stopReprogramming, startTSScan and stopTSScan.
 * @author samainka
 *
 */
public abstract class DCSSReprogram {
	
	
	protected static final int JNI_OK = 0;
	
	protected static final int JNI_ERROR = -1;

	/**
	 * Reprogramming did not start as current stage is invalid.
	 * <p>
	 * The current stage is configured in head end to which reprogramming
	 * should happen. Whenever reprogramming starts, reprogramming data and
	 * Test scan parameters should be taken from current stage APP ID.
	 * If the current stage APP ID is invalid this error status is
	 * posted to the application.
	 * This constant corresponds to error code DCSS 01
	 * </p>
	 */
    public static final int INVALID_CURRENT_STAGE = 1;

    /**
	 * Reprogramming did not start as current stage info is not present
	 * <p>
	 * To start reprogramming the application information for the current stage
	 * should be present in the local data source. when ever box boots up we
	 * parse the pait.xml and store the application path, private data in local
	 * data source if this application details are not present in local data source,
	 * then this error will be returned.
	 * This constant corresponds to error code DCSS 02
	 * </p>
	 */
    public static final int DATA_UNAVAILABLE = 2;

    /**
	 * Reprogramming did not start as data read failed
	 * <p>
	 * whenever reprogramming starts the application information for the
	 * current stage should be read from the flash, if for a reason the
	 * reading failed then in that case dynamic DCSS reprogramming cannot
	 * start. This constant is used to acknowledge epg in that failure
	 * This constant corresponds to error code DCSS 03
	 * </p>
	 */
    public static final int DATA_READ_FAILED = 3;

    /**
	 * Reprogramming did not start as download of pait has failed
	 * <p>
	 * It is expected to have the pait present in the flash for the
	 * reprogramming to start, if the download is not success and
	 * the pait is not present in the flash then this constant
	 * is used to acknowledge epg on the failure
	 * This constant corresponds to error code DCSS 04
	 * </p>
	 */
    public static final int FAILED_DOWNLOAD = 4;

    /**
	 * Reprogramming did not start as there is incorrect pait data in flash
	 * <p>
	 * Before the test scan starts, it is expected to have proper tuning parameters
	 * in application file. This error can be shown if there is missing tuning parameter 
	 * in application data in Pait file
	 * (for example- frequency is not added as private data in application)
	 * This constant corresponds to error code DCSS 05
	 * </p>
	 */
    public static final int INCORRECT_DATA_IN_APP = 5;

    
	/**
	 * private manager instance
	 */
	private static DCSSReprogram _Instance = null;

	/**
	 * Method returns Singleton DCSSReprogram object.
	 *
	 * @return an Instance of the DCSSReprogram.
	 */
	public static DCSSReprogram getInstance() {
		if (_Instance == null) {
			_Instance = new DCSSReprogramManagerImpl();
		}
		return _Instance;
	}
	/**
	 * use case: This method is responsible for initiating the
	 *            dCSS reprogramming
	 * @throws DCSSException if startReprogramming() fails
	 *        Following exception id are applicable:
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_INVALID_STAGE}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_UNAVAILABLE_DATA}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_READ_FAILED}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_FAILED_DOWNLOAD}
	 */
	public abstract void startReprogramming() throws DCSSException;
	
	/**
	 * This method is responsible for stopping the dCSS reprogramming.
	 * @throws DCSSException if this method is called when
	 * reprogramming is not in progress
	 * @throws DCSSException if stopReprogramming fails
	 */
	public abstract void stopReprogramming() throws DCSSException;
	
	/**
	 * This method is responsible for starting the TSScan
	 * @throws DCSSException if startdCSSReprogramTest fails
	 *        Following exception id are applicable:
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_INVALID_STAGE}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_UNAVAILABLE_DATA}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_READ_FAILED}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_FAILED_DOWNLOAD}
	 *        {@link DCSSException#START_TESTSCAN_STATUS_FAILED_DCSS_INCORRECT_DATA_IN_APP}
	 */
	public abstract void startdCSSReprogramTest() throws DCSSException;
	
	
	/**
	 * This method is responsible for stopping the TSScan 
	 * @throws DCSSException if stopdCSSReprogramTest fails
	 */
	public abstract void stopdCSSReprogramTest() throws DCSSException;
	
	
	/**
	 * This method is responsible to get the present status of the dCSS reprogramming
	 * @return getReprogrammingStatus() value can be <code> DCSSReprogramStatus </code>
	 *  {@link DCSSReprogramStatusEvent#TEST_STATUS_FAILURE(int)}
	 *  {@link DCSSReprogramStatusEvent#TEST_STATUS_SUCCESS(int)}
	 *  {@link DCSSReprogramStatusEvent#REPROGRAM_FAILURE(int)}
	 *  {@link DCSSReprogramStatusEvent#REPROGRAM_IN_PROGRESS(int)}
	 *  {@link DCSSReprogramStatusEvent#REPROGRAM_SUCCESS(int)}
	 *  {@link DCSSReprogramStatusEvent#TEST_STATUS_IN_PROGRESS(int)}
	 *  
	 * @throws DCSSException if getReprogrammingStatus fails
	 */
	public abstract int getReprogrammingStatus() throws DCSSException;
	
	/**
	 * This method is responsible for setting the listener object to the Native layer.
	 * {@link DCSSReprogram#startReprogramming()} Before calling this API the listener should be registered.
	 * @param listener <code> DCSSReprogramStatusListener </code>
	 * @throws IllegalArgumentException if the NULL object is passed by the caller
	 */
	public abstract void addReprogrammingStatusListener(DCSSReprogramStatusListener listener) throws IllegalArgumentException;
	
	/**
	 * Method can be used to remove the listener listener for the
	 * dCSS reprogram status. 
	 * Should be called after the Reprogramming is completed
	 *
	 */
	public abstract void removeReprogrammingStatusListener();
	
	/**
	 * This method is responsible for setting the listener object to the Native layer.
	 * {@link DCSSReprogram#startdCSSReprogramTest()} Before calling this API the listener should be registered. 
	 * And also at bootup this listener should be registered to listen the middleware background test status.
	 * @param listener <code> DCSSReprogramStatusListener </code>
	 * @throws IllegalArgumentException if the NULL object is passed by the caller
	 * 
	 */
	public abstract void addDCSSTestStatusListener(DCSSReprogramStatusListener listener) throws IllegalArgumentException;
	
	/**
	 * Method can be used to remove the listener listener for the
	 * TS Scan status. 
	 * Should be called once after the TS Scan is completed
	 *
	 */
	public abstract void removeDCSSTestStatusListener();
	
	
}
//[FEATURE_DCSS_REPROGRAMMING_END]//