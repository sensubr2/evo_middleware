/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.appbase								*
 *  File Name           :  EPGTimeImpl.java		                              	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with epg time utiliy function   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ramarajb  $$Date:   May 11 2006 19:13:54  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.appbase;

import java.util.Date;
import java.util.GregorianCalendar;
import java.util.TimeZone;

public class EPGTimeImpl {

	private static EPGTimeImpl _Instance = null;

	public static EPGTimeImpl getInstance() {
		if (_Instance == null) {
			_Instance = new EPGTimeImpl();
		}

		return _Instance;
	}

	public int getSecond(final int timeInSec) {
		return natGetSecond(timeInSec);
	}

	public int getMinute(final int timeInSec) {
		return natGetMinute(timeInSec);
	}

	public int getHour(final int timeInSec) {
		return natGetHour(timeInSec);
	}

	public int getMonth(final int timeInSec) {
		return natGetMonth(timeInSec);
	}

	public int getYear(final int timeInSec) {
		return natGetYear(timeInSec);
	}

	public int getDayOfWeek(final int timeInSec) {
		return natGetDayOfWeek(timeInSec);
	}

	public int getDayOfMonth(final int timeInSec) {
		return natGetDayOfMonth(timeInSec);
	}

	public int getDayOfYear(final int timeInSec) {
		return natGetDayOfYear(timeInSec);
	}

	public int getUTCCurrentTime() {
		return natGetUTCCurrentTime();
	}

	public int getLocalCurrentTime() {
		return natGetLocalCurrentTime();
	}

	public int convertUTCTimeToLocalTime(final int utcTimeInSec) {
		return natConvertUTCTimeToLocalTime(utcTimeInSec);
	}

	public int convertLocalTimeToUTCTime(final int localTimeInSec) {
		return natConvertLocalTimeToUTCTime(localTimeInSec);
	}

	public boolean isLocalTimeValid(final int localTimeInSec) {
		return natIsLocalTimeValid(localTimeInSec);
	}

	public GregorianCalendar getGregorianCalendar(final int utcTimeInSec,
			final TimeZone timeZone) {
		GregorianCalendar gregCal = null;
		if (utcTimeInSec > 0) {
			final long millTime = (long) utcTimeInSec;
			gregCal = new GregorianCalendar(timeZone);
			final Date date = new Date(millTime * 1000);
			gregCal.setTime(date);
		}
		return gregCal;
	}

	public long getOSTicks() {
		long ticks = 0;
		ticks = natGetOSTicks();

		return ticks;
	}

	/**
	 * 
	 * @return
	 */
	 private static native int natGetUTCCurrentTime();

	/**
	 * 
	 * @return
	 */
	 private static native int natGetLocalCurrentTime();

	/**
	 * 
	 * @param utcTimeInSec
	 * @return
	 */
	 private static native int natConvertUTCTimeToLocalTime(
			int utcTimeInSec);

	/**
	 * 
	 * @param localTimeInSec
	 * @return
	 */
	 private static native int natConvertLocalTimeToUTCTime(
			int localTimeInSec);
	

	 private static native boolean natIsLocalTimeValid(
			int localTimeInSec);
	
	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetSecond(int timeInSec);

	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetMinute(int timeInSec);

	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetHour(int timeInSec);

	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetMonth(int timeInSec);

	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetYear(int timeInSec);

	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetDayOfWeek(int timeInSec);

	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetDayOfMonth(int timeInSec);

	/**
	 * 
	 * @param timeInSec
	 * @return
	 */
	 private static native int natGetDayOfYear(int timeInSec);

	/**
	 * 
	 * @return
	 */
	 private static native long natGetOSTicks();
}
