/*****************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  RecordAndRemind
 *  File Name               :  RecordAndRemindSuite.java
 *  Author                  :  Asif Kamal
 *
 ****************************************************************************/

package com.nds.droid.app.testcases.RecordAndRemind;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class RecordAndRemindSuite extends Suite {

	/******************** CONSTANTS FOR RecordAndRemind TESTCASES ************************************/

	/*
	 * constant for value zero
	 */
	public static final int ZERO_VALUE_MASK = 0;

	/*
	 * constant for value ONE
	 */
	public static final int ONE_VALUE_MASK = 1;

	/*
	 * constant for value two
	 */
	public static final int TWO_VALUE_MASK = 2;

	/*
	 * constant for value thousand
	 */
	public static final int THOUSAND_VALUE_MASK = 1000;

	/*
	 * constant for zero index number
	 */
	public static final int ZERO_INDEX_MASK = 0;

	/*
	 * constant for 1st index number
	 */
	public static final int ONE_INDEX_MASK = 1;
	
	/*
	 * constant for 2nd index number
	 */
	public static final int TWO_INDEX_MASK = 2;
	
	/*
	 * constant for 3rd index number
	 */
	public static final int THREE_INDEX_MASK = 3;
	
	/*
	 * constant for 4th index number
	 */
	public static final int FOUR_INDEX_MASK = 4;

	/*
	 * constant for zero wait time
	 */
	public static final int ZERO_WAIT_TIME = 0;

	/*
	 * constant for test case stall wait time
	 */
	public static final int STALL_WAIT_TIME = 60 * 1000;

	/*
	 * constant for RECORD
	 */
	public static final int RECORD_MASK = 1;

	/*
	 * constant for REMIND
	 */
	public static final int REMIND_MASK = 2;

	/***********************************************************************************************/

	public void init(TestCaseParam param) {
		TestLog.info("RecordAndRemindSuite init start");
		/*
		 * waiting to acquire SI and EIT 
		 * */
		stall(STALL_WAIT_TIME);

		TestLog.info("RecordAndRemindSuite init end");
	}

	public void unInit() {
		TestLog.info("RecordAndRemindSuite unInit start");

		TestLog.info("RecordAndRemindSuite unInit end");
	}

	public static void printException(Exception e) {

		if (e instanceof BookingException) {
			BookingException e1 = (BookingException) e;
			TestLog.info("RecordAndRemindSuite Booing exception " + e1.getMessageId());
		} else if (e instanceof ConflictException) {
			ConflictException e1 = (ConflictException) e;
			TestLog.info("RecordAndRemindSuite ConflictException  " + e1.getMessageId());
		} else if (e instanceof StreamException) {
			StreamException e1 = (StreamException) e;
			TestLog.info("RecordAndRemindSuite StreamException  " + e1.getMessageId());
		} else if (e instanceof InvalidParameterException) {
			InvalidParameterException e1 = (InvalidParameterException) e;
			TestLog.info("RecordAndRemindSuite InvalidParameterException  " + e1.getMessageId());
		} else if (e instanceof InvalidServiceException) {
			InvalidServiceException e1 = (InvalidServiceException) e;
			TestLog.info("RecordAndRemindSuite InvalidServiceException  " + e1.getMessageId());
		} else if (e instanceof InvalidLocatorException) {
			InvalidLocatorException e1 = (InvalidLocatorException) e;
			TestLog.info("RecordAndRemindSuite InvalidLocatorException  " + e1.getMessageId());
		} else if (e instanceof InvalidEventFilterException) {
			InvalidEventFilterException e1 = (InvalidEventFilterException) e;
			TestLog.info("RecordAndRemindSuite InvalidEventFilterException  " + e1.getMessageId());
		} else if (e instanceof ObjectNotCreatedException) {
			ObjectNotCreatedException e1 = (ObjectNotCreatedException) e;
			TestLog.info("RecordAndRemindSuite ObjectNotCreatedException  " + e1.getMessage());
		} else if (e instanceof VideoGuardException) {
			VideoGuardException e1 = (VideoGuardException) e;
			TestLog.info("RecordAndRemindSuite VideoGuardException  " + e1.getExceptionId());
		} else if (e instanceof PersistentStoreException) {
			PersistentStoreException e1 = (PersistentStoreException) e;
			TestLog.info("RecordAndRemindSuite PersistentStoreException  " + e1.getExceptionID());
		} else if (e instanceof NullPointerException) {
			NullPointerException e1 = (NullPointerException) e;
			TestLog.info("RecordAndRemindSuite NullPointerException  " + e1.getMessage());
		}
	}
}
