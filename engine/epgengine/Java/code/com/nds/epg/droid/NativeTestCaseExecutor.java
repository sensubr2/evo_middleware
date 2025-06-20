/******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             					                                                                                								    *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       				   
 * without whose prior written permission its contents must not be published,  				   
 * adapted or reproduced in any form or disclosed or issued to any third party.			    
 *******************************************************************************
 *                                                                             								   
 *  Project Name        	:  EPGEngine                                            						   
 *  Task/Module Name   		:  com.nds.core.epg			                        				   
 *  File Name           	:  NativeTestExecutor.java                                    				   
 *  Author             		:  ashwinn                                        							   
 *  Originated          	:                                              								   
 *  Description         	:                                                      							   
 *                                                                           									   
 *****************************************************************************/

package com.nds.epg.droid;

import java.util.Vector;


/**
 * The <code>NativeTestExecutor</code> is a class that is the central point for
 * controlling execution of all test cases of Native.
 **/

public class NativeTestCaseExecutor {

	/**
	 * Native Test Case Status Handler
	 */
	private NativeTestCaseStatusHandler nativeTestCaseStatusHandler = null;

	/**
	 * This private internal class handles the Test case status callbacks
	 * 
	 */
	private class NativeTestCaseStatusHandler {

		/*
		 * Vector that maintains the notifications for Test case status
		 * callbacks
		 */
		private Vector nativeTestCaseStatusListener = null;

		/*
		 * Call back method for the native layer. Called when Test case status
		 * callback event is received
		 */
		public void nativeTestCaseStatusHandlerEvent(int testcaseID,
				int testcaseStatus) {

			if (nativeTestCaseStatusListener != null) {
				for (int i = 0; i < nativeTestCaseStatusListener.size(); i++) {
					((NativeTestCaseStatusListener) nativeTestCaseStatusListener
							.elementAt(i)).nativeTestCaseStatus(testcaseID,
							testcaseStatus);
				}
			}
		}

		public NativeTestCaseStatusHandler() {
			nativeTestCaseStatusListener = new Vector(0, 1);
		}

		public void registerNativeTestCaseStatusListener(
				NativeTestCaseStatusListener listener) {

			if (nativeTestCaseStatusListener.size() == 0) {
				natSetNativeTestCaseStatusCallback(this);
			}

			if (nativeTestCaseStatusListener.contains(listener) == false) {
				nativeTestCaseStatusListener.addElement(listener);
			}
		}

		public void deRegisterNativeTestCaseStatusListener(
				NativeTestCaseStatusListener listener) {
			if (nativeTestCaseStatusListener.size() > 0) {
				nativeTestCaseStatusListener.removeElement(listener);
				if (nativeTestCaseStatusListener.size() == 0) {
					natSetNativeTestCaseStatusCallback(null);
				}
			}

		}
	}

	/**
	 * Constructor
	 **/
	public NativeTestCaseExecutor() {

		nativeTestCaseStatusHandler = new NativeTestCaseStatusHandler();

	}

	/**
	 * Executes the test case, having id "testcaseId".
	 */

	public int executeNativeTestCase(int testcaseId) {

		return executeNativeTestCase(testcaseId, null);

	}
	
	public int executeNativeTestCase(int testcaseId, Vector vector) {

	Object nativeParam[] = null;
	int size = 0;

	if(vector != null){
		size = vector.size();
		nativeParam = new Object[size];
		for( int i=0; i < size; i++){
			nativeParam[i] = vector.elementAt(i);
		}		
	}	
		return natExecuteNativeTestCase(testcaseId, nativeParam, size);

	}

	/**
	 * Stops the test case execution, having id "testcaseId".
	 */

	public void stopNativeTestCase(int testcaseId) {

		natStopNativeTestCase(testcaseId);

	}

	/**
	 * To Register Native Test Case Status Listener
	 **/
	public void registerNativeTestCaseStatusListener(
			NativeTestCaseStatusListener listener) {

		nativeTestCaseStatusHandler
				.registerNativeTestCaseStatusListener(listener);

	}

	/**
	 * To De-Register the registered Native Test Case Status Listener
	 **/
	public void deRegisterNativeTestCaseStatusListener(
			NativeTestCaseStatusListener listener) {

		nativeTestCaseStatusHandler
				.deRegisterNativeTestCaseStatusListener(listener);

	}

	/* Native methods */

	private static native int natExecuteNativeTestCase(int testcaseId, Object[] objectArray, int vectorSize);

	private static native void natStopNativeTestCase(int testcaseId);

	private static native void natSetNativeTestCaseStatusCallback(
			NativeTestCaseStatusHandler handler);
}



