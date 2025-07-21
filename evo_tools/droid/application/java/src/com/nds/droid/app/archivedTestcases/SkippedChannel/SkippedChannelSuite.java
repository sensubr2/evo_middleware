/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  SkippedChannel
 *  File Name               :  SkippedChannelSuite.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class SkippedChannelSuite extends Suite {
	
	/********************CONSTANTS FOR SKIPPED TESTCASES************************************/
	/*
	 *constant for zero value 
	 */
	public static final int ZERO_VALUE_MASK = 0;
	
	/*
	 *constant for ONE value 
	 */
	public static final int ONE_VALUE_MASK = 1;
	
	/*
	 *constant for two value 
	 */
	public static final int TWO_VALUE_MASK = 2;
	
	/*
	 *constant for thousand value 
	 */
	public static final int THOUSAND_VALUE_MASK = 1000;
	
	/*
	 *constant for zero index number 
	 */
	public static final int ZERO_INDEX_MASK = 0;
	
	/*
	 *constant for ONE index number 
	 */
	public static final int ONE_INDEX_MASK = 1;
	
	/*
	 *constant for zero wait time 
	 */
	public static final int ZERO_WAIT_TIME = 0;
	
	/*
	 *constant for test case stall wait time 
	 */
	public static final int STALL_WAIT_TIME = 1 * 60 * 1000;
	
	/*
	 *constant for block mask
	 */
	public static final int BLOCK_MASK = 1;
	
	/*
	 *constant for fav mask 
	 */
	public static final int FAV_MASK = 2;
	
	/*
	 *constant for reminder
	 */
	public static final int REMINDER_MASK = 1;
	
	/*
	 *constant for auto tune reminder
	 */
	public static final int AUTO_TUNE_MASK = 2;
	/*******************************************************************************************/
	
	public void init(TestCaseParam param) {
		TestLog.debug("SkippedChannelSuite init() starts");
		
		/*
		 * waiting for getting prepared service list and EIT, before starting any testcase
		 * */
		stall(STALL_WAIT_TIME);
		
		TestLog.debug("SkippedChannelSuite init() ends");	
	}

	public void unInit() {
		TestLog.debug("SkippedChannelSuite unInit() starts");
		
		TestLog.debug("SkippedChannelSuite unInit() ends");	
	}
}
