/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg
 *  File Name           :  EPGTime.java
 *  Author              :  Mike Ertl
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   preethin  $$Date:   Apr 25 2007 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

import java.util.GregorianCalendar;
import java.util.TimeZone;

import com.nds.core.epg.appbase.EPGTimeImpl;

/**
 * This class implements the EPG Time functions based on MJD but using seconds
 * since 1970 which fits into 32 bits. This definition of time is used
 * throughout the EPG Engine.
 */
public abstract class EPGTime {

	private static EPGTimeImpl _Instance = EPGTimeImpl.getInstance();

	/**
	 * Returns the seconds( Values 0 to 59 ). This is a faster way of extracting
	 * the information than converting into gregorian calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970). It can be the
	 *            local or GMT.
	 * @return seconds value in the range of ( 0 to 59 )
	 *         Example: If input is 615, then it returns 15 seconds
	 */
	public static int getSecond(int timeInSec) {
		return _Instance.getSecond(timeInSec);
	}

	/**
	 * Returns the minute( Values 0 to 59 ). This is a faster way of extracting
	 * the information than converting into gregorian calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970). It can be the
	 *            local or GMT.
	 * @return returns the current minute value after the hours calculation 
	 *           in the range of (0 to 59)
	 */
	public static int getMinute(int timeInSec) {
		return _Instance.getMinute(timeInSec);
	}

	/**
	 * Returns the hour of the day ( Values 0 to 23 ). This is a faster way of
	 * extracting the information than converting into gregorian calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970).It can be the local
	 *            or GMT.
	 * @return hour of the day in the range of ( 0 to 23)
	 */
	public static int getHour(int timeInSec) {
		return _Instance.getHour(timeInSec);
	}

	/**
	 * Returns the month (Values 1 to 12 ). This is a faster way of extracting
	 * the information than converting into gregorian calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970). It can be the
	 *            local or GMT.
	 * @return month of the year in the range of ( 1 to 12)
	 */
	public static int getMonth(int timeInSec) {
		return _Instance.getMonth(timeInSec);
	}

	/**
	 * Returns the year . This is a faster way of extracting
	 * the information than converting into gregorian calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970).It can be the local
	 *            or GMT.
	 * @return returns the year value
	 */
	public static int getYear(int timeInSec) {
		return _Instance.getYear(timeInSec);
	}

	/**
	 * Returns the day of week where Sun=1, Saturday = 7 as per greorian
	 * constants.. This is faster then than converting into gregorian calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970).It can be the local
	 *            or GMT.
	 * @return day of week in the range of 1 to 7
	 */
	public static int getDayOfWeek(int timeInSec) {
		return _Instance.getDayOfWeek(timeInSec);
	}

	/**
	 * Returns the day of month ( Values 1 to 31 ). This is a faster way of
	 * extracting the information than converting into gregorian calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970).It can be the local
	 *            or GMT.
	 * @return day of month in the range of 1 to 31
	 */
	public static int getDayOfMonth(int timeInSec) {
		return _Instance.getDayOfMonth(timeInSec);
	}

	/**
	 * Returns the day of the year( Values 1 to 365 or 366). This is a faster
	 * way of extracting the information than converting into gregorian
	 * calendar.
	 * 
	 * @param timeInSec
	 *            number of seconds from UTC time base(1970).It can be the local
	 *            or GMT.
	 * @return day of the year in the range of 1 to 365 or 366
	 */
	public static int getDayOfYear(int timeInSec) {
		return _Instance.getDayOfYear(timeInSec);
	}

	/**
	 * Returns the current time corresponding to the GMT
	 * 
	 * @return the time in seconds from 1970.
	 */
	public static int getUTCCurrentTime() {
		return _Instance.getUTCCurrentTime();
	}

	/**
	 * Returns the current local time that is including the
	 * GMT offset value
	 * 
	 * @return the local time in seconds from 1970.
	 */
	public static int getLocalCurrentTime() {
		return _Instance.getLocalCurrentTime();
	}

	/**
	 * Converts the UTC time to local time. The GMT offset is
	 * added to the UTC time to get the local time.
	 * 
	 * @param utcTimeInSec UTC time in seconds
	 * @return the local time in seconds
	 */
	public static int convertUTCTimeToLocalTime(int utcTimeInSec) {
		return _Instance.convertUTCTimeToLocalTime(utcTimeInSec);
	}
	
	/**
	* Method is used to check if the local time is valid or not. The user
	* mentioned time can be invalid sometimes due to future DST.
	* @param localTime - the local time in seconds.
	* Returns true/false - true if the local time is valid and false the local
	* time is invalid
	*/
	public static boolean isLocalTimeValid(final int localTimeInSec){
		return _Instance.isLocalTimeValid(localTimeInSec);

    }
	/**
	 * Converts the local time to  utc time. The offset is applied to  
	 * get the UTC time.
	 * @param localTimeInSec local time in seconds
	 * @return the UTC time in seconds.
	 */
	public static int convertLocalTimeToUTCTime(int localTimeInSec) {
		return _Instance.convertLocalTimeToUTCTime(localTimeInSec);
	}

	/**
	 * Converts an EPGTime format int into the an instance of GregorianCalendar
	 * as used by the rest of the NDS VMEngine. It takes the GMT time and the 
	 * timezone as input to generate the gregorian calendar instance. 
	 * Once time is in GregorianCalendar format the standard java methods exist to extract
	 * hours, minutes, day of week etc. In this format the local time offsets
	 * have been applied according to the time zone so it is ready for display.
	 * <p>
	 * Note : method only accepts UTC GMT time.
	 * </p>
	 * 
	 * @param gmtTimeInSec
	 *            time in UTC GMT format (32 bits representing UTC time in
	 *            seconds since 1970)
	 * @param timeZone Time Zone corresponding to which the gregoriancalendar
	 *         has to be obtained            
	 * @return GregorianCalendar local time format of time for display.
	 */
	public static GregorianCalendar getGregorianCalendar(int gmtTimeInSec,
			TimeZone timeZone) {
		return _Instance.getGregorianCalendar(gmtTimeInSec, timeZone);
	}

	/**
	 * Get the current OS ticks. One tick is equilvalent to 10ms.
	 * 
	 * @return long - current OS ticks.
	 */

	public static long getOSTicks() {
		return _Instance.getOSTicks();
	}
}
