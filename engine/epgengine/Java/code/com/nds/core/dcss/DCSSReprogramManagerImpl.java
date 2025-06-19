/********************************************************************************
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
 *  Task/Module Name    :  com.nds.core.dcss									*
 *  File Name           :  DCSSManagerImpl.java		            				*
 *  Author              :  Sandesh Mainkar                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  class to deal with various DCSS Reprogram modules	*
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
package com.nds.core.dcss;

import com.nds.epg.dcss.DCSSReprogram;
import com.nds.epg.dcss.DCSSReprogramStatusEvent;
import com.nds.epg.dcss.DCSSReprogramStatusListener;

/**
*
* <code>DCSSManagerImpl</code> provides implementation for
* <code>DCSSReprogram</code> interface.
*
*/
public class DCSSReprogramManagerImpl extends DCSSReprogram{


	
	private DCSSReprogramStatusHandler dcssReprogramStatusHandler;
	
	/**
	 * implementation of native dCSS methods... 
	 * 
	 */
	
	private static native int natDCSSStartReprogramming();
	
	private static native int natDCSSStopReprogramming();
	
	private static native int natDCSSStartTSScan();
	
	private static native int natDCSSStopTSScan();
	
	private static native int natDCSSGetReprogrammingStatus();
	
	private static native void natDCSSSetReprogrammingStatusCallback(DCSSReprogramStatusHandler listener);

	private static native void natDCSSSetTSScanStatusCallback(DCSSReprogramStatusHandler listener);
	
	private class DCSSReprogramStatusHandler{
		
		/**
		 * DCSSReprogramStatusListener object listener for the dCSS status
		 */
		DCSSReprogramStatusListener statusListener;
		
		/**
		 * DCSSReprogramStatusEvent for the dcss Reprogram Status
		 */
		DCSSReprogramStatusEvent dcssReprogramStatus ;
		
		/**
		 * Callback method registered with native to get the dCSS event status.
		 */
		public void DCSSStatusEvent(int reprogrammingStatus) {
			dcssReprogramStatus = new DCSSReprogramStatusEvent(reprogrammingStatus);
			statusListener.notifyDCSSReprogramStatus(dcssReprogramStatus);
		}
		/**
		 * method to add the listener to native to get the dCSS event status.
		 */
		void addDCSSStatusListener(final DCSSReprogramStatusListener listener) {
			statusListener = listener;
			natDCSSSetReprogrammingStatusCallback(dcssReprogramStatusHandler);
		}
		/**
		 *  method to deregister with native to stop getting the dCSS event status.
		 */
		void removeDCSSStatusListener() {
			statusListener = null;
			natDCSSSetReprogrammingStatusCallback(null);
		}
		
		/**
		 * method to add the listener to native to get the TS Scan event status.
		 */
		void addTSScanStatusListener(final DCSSReprogramStatusListener listener) {
			statusListener = listener;
			natDCSSSetTSScanStatusCallback(dcssReprogramStatusHandler);
		}
		/**
		 *  method to deregister with native to stop getting the TS Scan event status.
		 */
		void removeTSScanStatusListener() {
			statusListener = null;
			natDCSSSetTSScanStatusCallback(null);
		}
		
		/**
		 * DCSSReprogramStatusHandler constructor
		 */
		public DCSSReprogramStatusHandler() {
			// TODO Auto-generated constructor stub
		}
	}
	/**
	 * default constructor 
	 * 
	 */
	public DCSSReprogramManagerImpl(){
		dcssReprogramStatusHandler = null;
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
	public void startReprogramming() throws DCSSException {
		int status = natDCSSStartReprogramming();
		if(status == JNI_ERROR){
			throw new DCSSException(DCSSException.START_REPROGRAMMING_FAILED);
		}
		if(status == INVALID_CURRENT_STAGE){
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_INVALID_STAGE);
		}
		if(status == DATA_UNAVAILABLE) {
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_UNAVAILABLE_DATA);
		}
		if(status == DATA_READ_FAILED) {
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_READ_FAILED);
		}
		if(status == FAILED_DOWNLOAD) {
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_FAILED_DOWNLOAD);
		}
	}
	
	/**
	 * This method is responsible for stopping the dCSS reprogramming.
	 * @throws DCSSException if this method is called when
	 * reprogramming is not in progress
	 * @throws DCSSException if stopReprogramming fails
	 */
	public void stopReprogramming() throws DCSSException{
		if (getReprogrammingStatus() == DCSSReprogramStatusEvent.REPROGRAM_IN_PROGRESS){
			if( natDCSSStopReprogramming() != JNI_OK){
				throw new DCSSException(DCSSException.STOP_REPROGRAMMING_FAILED);
			}
		}
		else{
			throw new DCSSException(DCSSException.ILLEGAL_STOP_REPROGRAM);
		}
	}
	
	/**
	 * This method is responsible for starting the TSScan 
	 * @throws DCSSException if startdCSSReprogramTest fails
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_INVALID_STAGE}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_UNAVAILABLE_DATA}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_READ_FAILED}
	 *        {@link DCSSException#START_REPGRAMMING_STATUS_FAILED_DOWNLOAD}
	 *        {@link DCSSException#START_TESTSCAN_STATUS_FAILED_DCSS_INCORRECT_DATA_IN_APP}
	 */
	public void startdCSSReprogramTest() throws DCSSException{
		
		int status = natDCSSStartTSScan();
		if(status == JNI_ERROR){
			throw new DCSSException(DCSSException.START_REPROGRAM_TEST_FAILED);
		}
		if(status == INVALID_CURRENT_STAGE){
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_INVALID_STAGE);
		}
		if(status == DATA_UNAVAILABLE) {
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_UNAVAILABLE_DATA);
		}
		if(status == DATA_READ_FAILED) {
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_READ_FAILED);
		}
		if(status == FAILED_DOWNLOAD) {
			throw new DCSSException(DCSSException.START_REPGRAMMING_STATUS_FAILED_DOWNLOAD);
		}
		if(status == INCORRECT_DATA_IN_APP){
			throw new DCSSException(DCSSException.START_TESTSCAN_STATUS_FAILED_DCSS_INCORRECT_DATA_IN_APP);
		}
	}
	
	/**
	 * This method is responsible for stopping the TSScan 
	 * @throws DCSSException if stopdCSSReprogramTest fails
	 */
	public void stopdCSSReprogramTest() throws DCSSException{
		if(natDCSSStartTSScan() != JNI_OK){
			throw new DCSSException(DCSSException.STOP_REPROGRAM_TEST_FAILED);
		}
	}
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
	public int getReprogrammingStatus() throws DCSSException {
		int status = natDCSSGetReprogrammingStatus();
		if (status == JNI_ERROR){
			throw new DCSSException(DCSSException.GET_REPROGRAM_STATUS_FAILED);
		}
		return status;
	}
	
	/**
	 * This method is responsible for setting the listener object to the Native layer.
	 * {@link DCSSReprogram#startReprogramming()} Before calling this API the listener should be registered.
	 * @param listener <code> DCSSReprogramStatusListener </code>
	 * @throws IllegalArgumentException if the NULL object is passed by the caller
	 */
	public void addReprogrammingStatusListener(
			DCSSReprogramStatusListener listener)
			throws IllegalArgumentException{
		
		if (listener == null){
			throw new IllegalArgumentException();
		}
		if (dcssReprogramStatusHandler == null) {
			dcssReprogramStatusHandler = new DCSSReprogramStatusHandler();
		}
		dcssReprogramStatusHandler.addDCSSStatusListener(listener);
	}
		
	/**
	 * Method can be used to remove the listener listener for the
	 * dCSS reprogram status. 
	 * Should be called after the Reprogramming is completed
	 *
	 */
	public void removeReprogrammingStatusListener() {
		
		dcssReprogramStatusHandler.removeDCSSStatusListener();
	}

	/**
	 * This method is responsible for setting the listener object to the Native layer.
	 * {@link DCSSReprogram#startdCSSReprogramTest()} Before calling this API the listener should be registered. 
	 * And also at bootup this listener should be registered to listen the middleware background test status.
	 * @param listener <code> DCSSReprogramStatusListener </code>
	 * @throws IllegalArgumentException if the NULL object is passed by the caller
	 * 
	 */
	public void addDCSSTestStatusListener(DCSSReprogramStatusListener listener) throws IllegalArgumentException {
		
		if (listener == null){
			throw new IllegalArgumentException();
		}
		if (dcssReprogramStatusHandler == null) {
			dcssReprogramStatusHandler = new DCSSReprogramStatusHandler();
		}
		dcssReprogramStatusHandler.addTSScanStatusListener(listener);
	}

	/**
	 * Method can be used to remove the listener listener for the
	 * TS Scan status. 
	 * Should be called once after the TS Scan is completed
	 *
	 */
	public void removeDCSSTestStatusListener() {
		
		dcssReprogramStatusHandler.removeTSScanStatusListener();
	}

}
//[FEATURE_DCSS_REPROGRAMMING_END]//