/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Droid
 *  Task/Module Name    :  com.nds.epg.droid
 *  File Name           :  NativeTestCaseStatusListener.java
 *  Author              :  ashwinn
 *  Originated          :
 *  Description         :
 *
 ******************************************************************************/
package com.nds.epg.droid;

/**
 * <p>
 * NativeTestCaseStatusListener interface provides call back for Droid Test Case
 * Status registrations
 * </p>
 * 
 */

public interface NativeTestCaseStatusListener {
	/**
	 * Called when the test case execution finishes. Gives the values of test
	 * case ID and test case status.
	 * 
	 * @param testcaseID
	 *            The test case ID of which execution is going on.
	 * @param testcaseStatus
	 *            Test case status as failed or passed
	 * 
	 */
	public void nativeTestCaseStatus(int testcaseID, int testcaseStatus);
}

