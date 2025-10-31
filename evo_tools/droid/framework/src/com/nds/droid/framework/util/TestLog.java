/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.util.TestLog
 *  File Name           :  TestLog.java
 *  Author              :  basavantak & prashanthnh
 *
 *****************************************************************************
 */
package com.nds.droid.framework.util;

import java.util.Enumeration;
import java.util.Vector;

import com.nds.epg.droid.LogMessenger;
import com.nds.droid.framework.testapp.DroidConfiguration;

/**
 * This is a utility class to print out the debug and test logs in the NDS
 * logging standard.
 * 
 */
public class TestLog {

	private static Logger logger = null;

	private static Vector resultLogs = null;

	private static final String NDS_ID = "NDS: [";

	private static final String UNIT_ID = "] |-THR ";

	private static final String SEVERITY = "|!";

	private static final String SC_ID = " |<";

	private static final String DEBUG = "A:";

	private static final String LOG = "L:";

	private static final String MESSG_TXT = "|> ";

	private static int defaultDebugSeverity = 9;

	private static int defaultLogSeverity = 1;

	private static boolean isInitialized = false;

	/** Enable/Disable debugs */
	public static boolean debugOn = false;

	/** Enable/Disable Framework log messages */
	public static boolean fwLogOn = false;

	/** Enable/Disable log */
	public static boolean logOn = false;

	/** Enable/Disable intermediate log messages */
	public static boolean interimLogOn = false;

	private static int cacheSize = 0;

	public static boolean isInitialized() {
		TestLog.fwLog("Entering TestLog: isInitialized");
		return isInitialized;
	}

	public static void setLogger(Logger logger) {
		TestLog.logger = logger;
	}

	public static void initTestLog() {

		if (!isInitialized()) {
			/*
			 * TO DO : cacheSize is hardcoded, has to be taken from
			 * Droidconfiguration and DroidConfiguration to be made as singleton
			 * class
			 */
			cacheSize = 60 * 1024;
			isInitialized = true;
		}

		TestLog.fwLog("Entering TestLog: initTestLog");
		try {
			resultLogs = new Vector();
			// logger.flush();
		} catch (Exception e) {
			logger.log(" ERR: Exception from FFSManager constructor: "
					+ e.getMessage());
		}
	}

	/**
	 * Prints out the debug message
	 * 
	 * @param severity
	 *            - severity of the debug message. (Can be used to apply filters
	 *            on the log)
	 * @param mssg
	 *            - debug message
	 */
	/*
	 * It might be usefull in future, don't delete public static void debug(int
	 * severity, String mssg) { TestLog.fwLog("Entering TestLog: debug");
	 * System.out.println("debug:" + debugOn); if (!debugOn) return;
	 * printOut(severity, DEBUG, mssg); }
	 */

	/**
	 * Prints out the debug message. This logs with the default severity ie., 9
	 * 
	 * @param mssg
	 *            - debug message
	 *
	 *	debug and info will work same
	 *
	 */
	public static void debug(String s) {
		info(s);
	}

	public static void info(String log) {
		String tempString = null;
		LogString logString = null;

		if (!debugOn) {
			return;
		}

		if (log.length() > 0) {
			tempString = "<D d=\'INFO: " + log + "\'/>";
		
			logString = new LogString(tempString, LogString.INFOLOG);
			if (logString != null) {
				try {
					if (interimLogOn) {
						if (logger != null) {
							logger.log(logString.getLogString());
						} else {
							TestLog.fwLog("Logger is null, cannot log interim message.");
						}
					} else {
						resultLogs.addElement(logString);
					}
				} catch (Exception e) {
					TestLog.fwLog("Got exception");
					e.printStackTrace();
				}
			}
			tempString = null;
		}
	}

	/*
	 * If bFlushToTerminal is true print all the testcase logs(debug and info
	 * logs) and engine logs to terminal. If bFlushToTerminal is false print
	 * only information logs from testcase.
	 */
	public static void flushDebug(boolean bFlushToTerminal) {
		TestLog.fwLog("Entering TestLog: flushDebug");
		Enumeration enumaration;
		LogString logString;

		if (!debugOn) {
			return;
		}

		enumaration = resultLogs.elements();

		while (enumaration.hasMoreElements()) {
			logString = (LogString) enumaration.nextElement();
			if (bFlushToTerminal) {
				logger.log(logString.getLogString());
			} else if (logString.getLogType() == LogString.INFOLOG) {
				logger.log(logString.getLogString());
			}
		}
		if (bFlushToTerminal) {
			logger.flush();
		}
		resultLogs.removeAllElements();
	}

	/**
	 * Prints out the test log. This logs with the default test log severity
	 * ie., 1
	 * 
	 * @param log
	 *            - test log
	 */
	/*
	 * Might usefull in the future public static void logTestOutput(String log)
	 * { if (!logOn) return; printOut(defaultLogSeverity, LOG, log); }
	 */

	/**
	 * Prints out the frame work logs.
	 * 
	 * @param log
	 *            - test log
	 */
	public static void fwLog(String s) {
		if (!fwLogOn) {
			return;
		}
		logger.log("#^TestApp^# " + s);
	}

	public static void logResult(String s) {
		logger.log(s);
	}

	/*
	 * Prints out the log data in the NDS standard format @param severity -
	 * severity of the log. Can be used to filter out logs @param type - whether
	 * debug or test log. Can be used to filter out logs @param mssg - the
	 * debug/ test log message
	 */
	/*
	 * This method will be used in the future, please don't delete private
	 * static void printOut(int severity, String type, String mssg) {
	 * StringBuffer out = new StringBuffer(); out.append(NDS_ID);
	 * out.append("00000");// timestamp out.append(UNIT_ID);
	 * out.append(SEVERITY); out.append(severity); // severity
	 * out.append(SC_ID); out.append(type); out.append(MESSG_TXT);
	 * out.append(mssg); out.append(";"); System.out.println(out.toString()); }
	 */

	public static boolean isDebugOn() {
		return debugOn;
	}

	public static boolean isFWLogOn() {
		return fwLogOn;
	}

	public static void setFWLogOn(boolean fwLogOn) {
		TestLog.fwLogOn = fwLogOn;
	}

	public static void setDebugOn(boolean debugOn) {
		TestLog.fwLog("Entering TestLog: setDebugOn");
		TestLog.debugOn = debugOn;
		if (debugOn) {
			initTestLog();
		}
	}

    public static void setInterimLog(boolean interimLogOn) {
        TestLog.interimLogOn = interimLogOn;
    }
}

