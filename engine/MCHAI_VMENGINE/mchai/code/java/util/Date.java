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
*  Project Name        :  VmEngine
*  Task/Module Name    :  Date
*  File Name           :  Date.java
*  Author              :  Steve Coul
*  Originated          :  uchai
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   gibsonw  $$Date:   Oct 08 2003 16:28:04  $
*
******************************************************************************/

package java.util;

/**
 * The <code>Date</code> object represents a specific moment in time measured
 * in milliseconds since the epoch.
 */
public class Date
{
	private long msec;

	/** 
	 * Create a new object using the millisecond time during creation.
	 */
	public 
	Date() 
	{
		msec = System.currentTimeMillis();
	}

	/**
	 * Construct an object to represent the given millisecond time.
	 * @param msec	Ms value to use.
	 */
	public 
	Date(long msec) 
	{
		this.msec = msec;
	}

	/**
	 * Read the Ms value of the object as a <code>long</code>
	 */
	public 
	long getTime() 
	{
		return msec;
	}

	/**
	 * Set the Ms value of the object.
	 */
	public 
	void setTime(long time) 
	{
		msec = time;
	}

	/**
	 * Compare two <code>Date</code> objects.
	 * @return <code>true</code> if the given object, and this object both
	 * represent Date objects with <i>the same value</i>.
	 */
	public 
	boolean equals(Object o) 
	{
		return (o != null) && (o instanceof Date) && (((Date)o).msec == msec);
	}

	/**
	 * Get the hashcode for this object.
	 */
	public int hashCode() {
		return (int)(msec ^ (msec >>> 32));
	}

    /**
     * Convert the object to a string of the form: <B>dow mon dd hh:mm:ss yyyy</B>.
     * <P>Where:</P>
     * <UL>
     * <LI><B>dow</B> is the day of the week (Sun, Mon, Tue, Wed, Thu, Fri, Sat).
     * <LI><B>mon</B> is the month (Jan, Feb, Mar, Apr, May, Jun, Jul, Aug, Sep, Oct, Nov, Dec).
     * <LI><B>dd</B> is the day of the month (01 through 31), as two decimal digits.
     * <LI><B>hh</B> is the hour of the day (00 through 23), as two decimal digits.
     * <LI><B>mm</B> is the minute within the hour (00 through 59), as two decimal digits.
     * <LI><B>ss</B> is the second within the minute (00 through 59), as two decimal digits.
     * <LI><B>yyyy</B> is the year, as four decimal digits.
     * </UL>
     *
     * @return  A date string
     */
    public String toString()
    {
        CalendarDate cdate = new CalendarDate();
        return cdate.getDateString(msec);
    }
}

class CalendarDate extends Calendar
{
    public String getDateString(long msecDate)
    {
        /* NOTE: The sequence of day and month strings in these arrays must
           match the corresponding ordering of their constant values from the
           java.util.Calendar class */
        String[] daysStrs  = new String[] {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        String[] monthStrs = new String[] {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

        /* Set the date and time reflected by this object using the millisecond time provided */
        this.setTimeInMillis(msecDate);

        int dayOfWeek      = this.get(Calendar.DAY_OF_WEEK);
        int month          = this.get(Calendar.MONTH);
        int dayOfMonth     = this.get(Calendar.DAY_OF_MONTH);
        int hourOfDay      = this.get(Calendar.HOUR_OF_DAY);
        int minuteOfHour   = this.get(Calendar.MINUTE);
        int secondOfMinute = this.get(Calendar.SECOND);
        int year           = this.get(Calendar.YEAR);

        /* Construct and return the date string */
        return new String(daysStrs[dayOfWeek - Calendar.SUNDAY] + " " +
                          monthStrs[month - Calendar.JANUARY] + " " +
                          ((dayOfMonth < 10) ? "0" : "") + Integer.toString(dayOfMonth) + " " +
                          ((hourOfDay < 10) ? "0" : "") + Integer.toString(hourOfDay) + ":" +
                          ((minuteOfHour < 10) ? "0" : "") + Integer.toString(minuteOfHour) + ":" +
                          ((secondOfMinute < 10) ? "0" : "") + Integer.toString(secondOfMinute) + " " +
                          Integer.toString(year));
    }
}
