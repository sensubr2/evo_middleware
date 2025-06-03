/*
 * Copyright (c) NDS INDIA Pvt Ltd. All rights Reserved.
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS India.
 */

package com.nds.droid.framework.util;

import java.util.Calendar;
import java.util.GregorianCalendar;
import java.util.TimeZone;
import java.util.Timer;
import java.util.TimerTask;

//import com.nds.epg.appbase.EPGTime;

/**
 * Constants - all constatns and utility static methods
 * 
 * @author marimuthup
 * 
 */
public final class Constants {

    public static final String PARAM_DATA_TYPE_BOOLEAN = "boolean";

    public static final String PARAM_DATA_TYPE_BYTE = "byte";

    public static final String PARAM_DATA_TYPE_CHAR = "char";

    public static final String PARAM_DATA_TYPE_SHORT = "short";

    public static final String PARAM_DATA_TYPE_INT = "int";

    public static final String PARAM_DATA_TYPE_LONG = "long";

    public static final String PARAM_DATA_TYPE_STRING = "string";

    public static final String PARAM_DATA_TYPE_OTHER_OBJECT = "object";

    public static final int ONE_MINUTE = 1000 * 60;

    public static final int TEST_CASE_TYPE_UNIT_TEST = 0;

    public static final int TEST_CASE_TYPE_SCENARIO_TEST = 1;

    public static final int RETURN_TYPE_BOOLEAN = 0;

    public static final int RETURN_TYPE_BYTE = 1;

    public static final int RETURN_TYPE_CHAR = 2;

    public static final int RETURN_TYPE_SHORT = 3;

    public static final int RETURN_TYPE_INT = 4;

    public static final int RETURN_TYPE_LONG = 5;

    public static final int RETURN_TYPE_FLOAT = 6; // Not Supported

    public static final int RETURN_TYPE_DOUBLE = 7; // Not Supported

    public static final int RETURN_TYPE_STRING = 8;

    public static final int RETURN_TYPE_OBJECT = 9;

    public static boolean isStarted = false;

    /**
     * Constants :: checkResult static utility method to check ACTUAL and
     * EXPECTED results
     * 
     * @param testCaseID
     *            - String
     * @param actualValueAsString
     *            - String representation of actual value
     * @param expectedResultAsString
     *            - String of expected value; as given in the xml
     * @param resultDataType
     *            - an int constant that represents the data type of the return
     *            value
     */

    public static void checkResult(String testCaseID,
	    String actualValueAsString, String expectedResultAsString,
	    int resultDataType) {
	// TODO Auto-generated method stub

	switch (resultDataType) {
	case Constants.RETURN_TYPE_BOOLEAN:
	    break;

	case Constants.RETURN_TYPE_BYTE:
	    break;

	case Constants.RETURN_TYPE_SHORT:
	    break;

	case Constants.RETURN_TYPE_CHAR:
	    break;

	case Constants.RETURN_TYPE_INT:

	    int expectedInt = 0;
	    try {
		expectedInt = Integer.valueOf(expectedResultAsString)
			.intValue();

		TestLog.fwLog("Actual Result   : " + actualValueAsString);
		TestLog.fwLog("Expected Result : " + expectedResultAsString);

		if (Integer.valueOf(actualValueAsString).intValue() == expectedInt) {
		    TestLog.fwLog("TestID [" + testCaseID + "] Test Success.");
		} else {
		    TestLog.fwLog("TestID [" + testCaseID + "] Test Failed.");
		}

	    } catch (NumberFormatException e) {
		// TODO Auto-generated catch block
		e.printStackTrace();
	    }

	    break;

	case Constants.RETURN_TYPE_LONG:
	    break;

	case Constants.RETURN_TYPE_FLOAT:
	    break;

	case Constants.RETURN_TYPE_DOUBLE:
	    break;

	case Constants.RETURN_TYPE_STRING:
	    break;

	case Constants.RETURN_TYPE_OBJECT:
	    break;

	default:
	    break;
	}
    }

    public static int findDataType(String paramTypeAsString) {
	// TODO Auto-generated method stub
	int returnValue = 0;

	if (paramTypeAsString.equals("boolean")) {
	    returnValue = Constants.RETURN_TYPE_BOOLEAN;
	} else if (paramTypeAsString.equals("byte")) {
	    returnValue = Constants.RETURN_TYPE_BYTE;
	} else if (paramTypeAsString.equals("char")) {
	    returnValue = Constants.RETURN_TYPE_CHAR;
	} else if (paramTypeAsString.equals("double")) {
	    returnValue = Constants.RETURN_TYPE_DOUBLE;
	} else if (paramTypeAsString.equals("float")) {
	    returnValue = Constants.RETURN_TYPE_FLOAT;
	} else if (paramTypeAsString.equals("int")) {
	    returnValue = Constants.RETURN_TYPE_INT;
	} else if (paramTypeAsString.equals("long")) {
	    returnValue = Constants.RETURN_TYPE_LONG;
	} else if (paramTypeAsString.equals("object")) {
	    returnValue = Constants.RETURN_TYPE_OBJECT;
	} else if (paramTypeAsString.equals("short")) {
	    returnValue = Constants.RETURN_TYPE_SHORT;
	} else if (paramTypeAsString.equals("string")) {
	    returnValue = Constants.RETURN_TYPE_STRING;
	}

	return returnValue;
    }

    public static void sleep(TimerTask timerTask, int sleep) {
	Timer timer = new Timer();
	timer.schedule(timerTask, sleep);
    }

 /*   public static String getSystemTime() {
	Calendar c = new GregorianCalendar(TimeZone.getDefault());
	int epgTime = EPGTime.getLocalCurrentTime();
	int hours = EPGTime.getHour(epgTime);
	int minutes = EPGTime.getMinute(epgTime);
	int secs = c.get(Calendar.SECOND);
	int month = EPGTime.getMonth(epgTime);
	int day = EPGTime.getDayOfMonth(epgTime);
	int year = c.get(Calendar.YEAR);

	return "" + hours + ":" + minutes + ":" + secs + ":" + " " + month
		+ ":" + day + ":" + year;
    }

    public static String getFormatedSystemTime(int epgTime) {

	int hours = EPGTime.getHour(epgTime);
	int minutes = EPGTime.getMinute(epgTime);
	int secs = EPGTime.getMinute(epgTime);
	int month = EPGTime.getMonth(epgTime);
	int day = EPGTime.getDayOfMonth(epgTime);
	int year = EPGTime.getYear(epgTime);

	return "" + hours + ":" + minutes + ":" + secs + ":" + " Date " + month
		+ ":" + day + ":" + year;
    }*/

    public static String duration_In_HHMMSS_Format(int duration) {

	String hh = "" + duration / (1000 * 60 * 60);

	duration = duration % (1000 * 60 * 60);

	String mm = "" + duration / (1000 * 60);

	duration = duration % (1000 * 60);

	String ss = "" + duration;

	if (hh.length() < 2) {
	    hh = "0" + hh;
	}
	if (mm.length() < 2) {
	    mm = "0" + mm;
	}
	if (ss.length() < 2) {
	    ss = "0" + ss;
	}

	return "" + hh + ":" + mm + ":" + ss;
    }

    public static int getMilliseconds(int minutes) {

	return minutes * 60 * 10;
    }
}
