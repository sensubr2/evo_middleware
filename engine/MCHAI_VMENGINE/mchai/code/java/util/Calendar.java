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
*  Task/Module Name    :  Calendar
*  File Name           :  Calendar.java
*  Author              :  Steve Coul
*  Originated          :  uchai
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   sreenathr  $$Date:   Aug 03 2006 14:12:00  $
*
******************************************************************************/

package java.util;

/**
 * An abstract base class for converting between a <code>Date</code> object
 * and a set of integer fields representing year, month etc. depending on
 * the calendar rules implemented by the derived class. (NB. Date objects
 * represent a specific moment in time as a millsecond counter.)
 */

public abstract class Calendar
{
    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the year.
     * <p>The translation of "year" is calendar-specific; see subclass documentation.</p>
     */
    public static final int YEAR = 1;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the month.
     * <p>The first month of a year is represented by the constant <code>JANUARY</code>,
     * and the last month of the year is calendar specific.</p>
     * <p>The meaning of "month" is calendar-specific; see subclass documentation.</p>
     */
    public static final int MONTH = 2;

    /**
     * Synonym for DAY_OF_MONTH.
     */
    public static final int DATE = 5;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the day of the month, where the first day is 1.
     */
    public static final int DAY_OF_MONTH = 5;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the day of the week, where the value would be one of the
     * constants SUNDAY through to SATURDAY.
     */
    public static final int DAY_OF_WEEK = 7;

    /**
     * Indicates whether the <code>HOUR</code> is before or after noon.
     * It's value is one of the constants <code>AM</code> or <code>PM</code>
     */
    public static final int AM_PM = 9;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the hour in 12 hour clock (IE 1..12)
     */
    public static final int HOUR = 10;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the hour in 24 hour clock (IE 0..23)
     */
    public static final int HOUR_OF_DAY = 11;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the minute within the hour.
     */
    public static final int MINUTE = 12;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the second within the minute.
     */
    public static final int SECOND = 13;

    /**
     * Field number for the <code>get</code> and <code>set</code> methods,
     * indicating the millisecond within the second.
     */
    public static final int MILLISECOND = 14;

    /**
     * The number of field constants recognized by the <code>get</code> and
     * <code>set</code> methods.
     */
    private static final int FIELD_COUNT = 15;

    /**
     * Value for the DAY_OF_WEEK field representing Sunday.
     */
    public static final int SUNDAY = 1;

    /**
     * Value for the DAY_OF_WEEK field representing Monday.
     */
    public static final int MONDAY = 2;

    /**
     * Value for the DAY_OF_WEEK field representing Tuesday.
     */
    public static final int TUESDAY = 3;

    /**
     * Value for the DAY_OF_WEEK field representing Wednesday.
     */
    public static final int WEDNESDAY = 4;

    /**
     * Value for the DAY_OF_WEEK field representing Thursday.
     */
    public static final int THURSDAY = 5;

    /**
     * Value for the DAY_OF_WEEK field representing Friday.
     */
    public static final int FRIDAY = 6;

    /**
     * Value for the DAY_OF_WEEK field representing Saturday.
     */
    public static final int SATURDAY = 7;

    /**
     * Value for the MONTH field representing the first month of the year.
     */
    public static final int JANUARY = 0;

    /**
     * Value for the MONTH field representing the second month of the year.
     */
    public static final int FEBRUARY = 1;

    /**
     * Value for the MONTH field representing the third month of the year.
     */
    public static final int MARCH = 2;

    /**
     * Value for the MONTH field representing the fourth month of the year.
     */
    public static final int APRIL = 3;

    /**
     * Value for the MONTH field representing the fifth month of the year.
     */
    public static final int MAY = 4;

    /**
     * Value for the MONTH field representing the sixth month of the year.
     */
    public static final int JUNE = 5;

    /**
     * Value for the MONTH field representing the seventh month of the year.
     */
    public static final int JULY = 6;

    /**
     * Value for the MONTH field representing the eighth month of the year.
     */
    public static final int AUGUST = 7;

    /**
     * Value for the MONTH field representing the ninth month of the year.
     */
    public static final int SEPTEMBER = 8;

    /**
     * Value for the MONTH field representing the tenth month of the year.
     */
    public static final int OCTOBER = 9;

    /**
     * Value for the MONTH field representing the eleventh month of the year.
     */
    public static final int NOVEMBER = 10;

    /**
     * Value for the MONTH field representing the twelfth month of the year.
     */
    public static final int DECEMBER = 11;

    /**
     * Value for the AM_PM field indicating the period of the day is between midnight and noon.
     */
    public static final int AM = 0;

    /**
     * Value for the AM_PM field indicating the period of the day is between noon and midnight.
     */
    public static final int PM = 1;

    /**
     * Constructs a Calendar with the default time zone.
     */

    protected
    Calendar()
    {
        zone = TimeZone.getDefault();
        setTimeInMillis(System.currentTimeMillis());
    }

    /**
     * Constructs a Calendar with a specified time zone.
     *
     * @param zone      the time zone to use.
     */
    protected
    Calendar(TimeZone zone)
    {
        this.zone = zone;
        setTimeInMillis(System.currentTimeMillis());
    }

    /**
     * Get a <code>Date</code> object for the calendar time.
     *
     * @return      new <code>Data</code> object.
     */
    public final
    Date getTime()
    {
        return new Date(getTimeInMillis());
    }


    /**
     * Initialise the data fields for this object based on a new time value.
     *
     * @param   date        New Date object representing a millisecond time
     *                      value to derive calendar information from.
     */
    public final
    void setTime(Date date)
    {
        setTimeInMillis(date.getTime());
        computeComponents();
    }

    /**
     * Get a default calendar object with the default timezone.
     * <p>The default calendar on this platform is always <code>GregorianCalendar</code>.</p>
     * @return a new <code>GregorianCalendar</code>
     */
    public static
    Calendar getInstance()
    {
        return new GregorianCalendar(TimeZone.getDefault());
    }

    /**
     * Get a default calendar object with the given timezone.
     * <p>The default calendar on this platform is always <code>GregorianCalendar</code>.</p>
     * @param zone      time zone to use.
     * @return a new <code>GregorianCalendar</code>
     */
    public static
    Calendar getInstance(TimeZone zone)
    {
        return new GregorianCalendar(zone);
    }

    /**
     * Gets this Calendar's current time.
     * @return  UTC milliseconds time as a long.
     */
    protected
    long getTimeInMillis()
    {
        return time;
    }

    /**
     * Sets this Calendar's current time.
     * @param   millis  UTC milliseconds time as a long.
     */
    protected
    void setTimeInMillis(long millis)
    {
        time = millis;
        computeComponents();
    }

    /**
     * Get a field value specified by one of the class constants above.
     * @param   field   field constant to query (MONTH, YEAR etc).
     * @return  value of field.
     */
    public final
    int get(int field)
    {
        return fields[field];
    }

    /**
     * Set a field value.
     * @param   field   field constant to set (MONTH, YEAR etc ).
     * @param   value   value to store in field.
     * @throws IllegalArgumentException if illegal values are supplied for the field. For example,
     * set(Calendar.MONTH, Calendar.FEBRUARY) will result in an illegal argument exception,
     * if current value for Calendar is 31-03-XXXX, as 31st february is an illegal date.
     * Similarly for other fields.
     */
	public final
    void set(int field, int value)
    {
        boolean isExceptionFlagSet = false;
        switch (field)
        {
			case DAY_OF_WEEK:
				isExceptionFlagSet = true;
				break;

			case YEAR:
				if (value <= 0)
				{
					isExceptionFlagSet = true;
				}
				break;

			case MONTH:
				if ((value < Calendar.JANUARY) || (value > Calendar.DECEMBER))
				{
					isExceptionFlagSet = true;
				}
				else
				{
					switch(value)
					{
						case Calendar.APRIL:
						case Calendar.JUNE:
						case Calendar.SEPTEMBER:
						case Calendar.NOVEMBER:
							if (fields[DATE] == 31)
							{
								isExceptionFlagSet = true;
							}
							break;
						case Calendar.FEBRUARY:
							switch(fields[DATE])
							{
								/*irrespective of leap year if the date is not valid*/
								case 30:
								case 31:
									isExceptionFlagSet = true;
									break;

								case 29:
									if ( (fields[YEAR] % 4 != 0) || ((fields[YEAR] % 100 == 0) && (fields[YEAR] % 400 != 0)) )
									{
										isExceptionFlagSet = true;
									}
									break;
								default:
									/* error?? */
									break;
							}
							break;
							default:
								/* Do Nothing */
								break;
					}
				}
				break;

			case DATE:
				if ( (value < 1) || (value > 31) )
				{
					isExceptionFlagSet = true;
				}
				break;

			case HOUR:
				if ((value < 0) || (value >= 12))
				{
					isExceptionFlagSet = true;
				}
				break;
			case HOUR_OF_DAY:
				if ((value < 0) || (value >= 24))
				{
					isExceptionFlagSet = true;
				}
				break;
			case AM_PM:
				if ((value != AM) && (value != PM))
				{
					isExceptionFlagSet = true;
				}
				break;
			case MINUTE:
				if ((value < 0) || (value >= 60))
				{
					isExceptionFlagSet = true;
				}
				break;
			case SECOND:
				if ((value < 0) || (value >= 60))
				{
					isExceptionFlagSet = true;
				}
				break;
			case MILLISECOND:
				if ((value < 0) || (value >= 1000))
				{
					isExceptionFlagSet = true;
				}
				break;
			default:
					/* Do Nothing */
					break;
      }
	if (isExceptionFlagSet == true)
		{
			throw new IllegalArgumentException();
        }
	else
	{
		fields[field] = value;
		time = UTC(fields[YEAR] - 1900, fields[MONTH], fields[DATE],
                   fields[HOUR_OF_DAY], fields[MINUTE], fields[SECOND])
                    + fields[MILLISECOND];
		fields[DAY_OF_WEEK] = dayOfWeek(fields[YEAR], fields[MONTH],
                                    fields[DATE]);
		time -= zone.getOffset(1, fields[YEAR], fields[MONTH],
                    fields[DATE], fields[DAY_OF_WEEK],
                        (int)(fields[HOUR_OF_DAY] * MSEC_PER_HOUR));
	}
    }
    /**
     * Check that the given object and <code>this</code> are both calendars
     * of the same subclass.
     *
     * @param   obj     Object to test.
     * @return  <code>true</code> if both non-null objects represent a calendar
     * of the same class.
     */
	public
	boolean equals(Object obj)
    {
		if (obj instanceof Calendar)
        {
			Calendar c = (Calendar)obj;
            if ((c.time == time) && (c.zone.getID().equals(zone.getID())))
            {
                return true;
            }
        }
        return false;
    }

    /**
     * Compare two calendar objects.
     *
     * @return  <code>true</code> if both calendar objects are based on the
     *          same subclass, and <code>this</code> represents a time earlier
     *          than the <code>when</code> objects time.
     */
    public boolean
	before(Object when)
    {
        if (when instanceof Calendar)
        {
            Calendar c = (Calendar)when;
            return getTimeInMillis() < c.getTimeInMillis();
        }
        return false;
    }

    /**
     * Compare two calendar objects.
     *
     * @return  <code>true</code> if both calendar objects are based on the
     *          same subclass, and <code>this</code> represents a time later
     *          than the <code>when</code> objects time.
     */
    public
    boolean after(Object when)
    {
        if (when instanceof Calendar)
        {
            Calendar c = (Calendar)when;
            return getTimeInMillis() > c.getTimeInMillis();
        }
        return false;
    }

    /**
     * Change the timezone of a calendar object, recomputing field values.
     *
     * @param   value       timezone to use
     */
    public
    void setTimeZone(TimeZone value)
    {
        zone = value;
        computeComponents();
    }

    /**
     * Get the timezone associated with this object.
     * @return  a <code>TimeZone</code> object.
     */
    public
    TimeZone getTimeZone()
    {
        return zone;
    }

    private TimeZone zone;
    private int[] fields = new int[FIELD_COUNT];

    /*
     *  the rest are private
     */

    // ===== static finals =====

    private static final int daysInYears = (1 * 365);
    private static final int daysIn4Years = (4 * daysInYears) + (4 / 4);
    private static final int daysIn100Years = (25 * daysIn4Years) - (100 / 100);
    private static final int daysIn400Years = (4 * daysIn100Years) + (400 / 400);
    private static final int DAYS[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    private static final int PRIORDAYS[] = {
        0,
        31,
        31 + 28,
        31 + 28 + 31,
        31 + 28 + 31 + 30,
        31 + 28 + 31 + 30 + 31,
        31 + 28 + 31 + 30 + 31 + 30,
        31 + 28 + 31 + 30 + 31 + 30 + 31,
        31 + 28 + 31 + 30 + 31 + 30 + 31 + 31,
        31 + 28 + 31 + 30 + 31 + 30 + 31 + 31 + 30,
        31 + 28 + 31 + 30 + 31 + 30 + 31 + 31 + 30 + 31,
        31 + 28 + 31 + 30 + 31 + 30 + 31 + 31 + 30 + 31 + 30};

    private static final long MSEC_PER_MIN  = 1000 * 60;
    private static final long MSEC_PER_HOUR = MSEC_PER_MIN * 60;
    private static final long MSEC_PER_DAY  = MSEC_PER_HOUR * 24;
    private static final long DAYS_TILL_1970 = 719163;
    private static final long MSEC_TILL_1970 = DAYS_TILL_1970 * MSEC_PER_DAY;
    private static final long GREGORIAN_CUTOFF = 577736 * MSEC_PER_DAY;
    private static final int GREGORIAN_CUTOFF_YEAR = 1582;

    static final int epoch = 1;

    // ===== instance fields =====

    transient private long time;          // GMT time where (Jan 1, 0001) is 1
    transient private int year;           // local time components
    transient private int month;
    transient private int date;
    transient private int hrs;
    transient private int min;
    transient private int sec;
    transient private int msec;

    // ===== methods =====
    // returns true if year is a leap year
    static boolean isLeapYear(int year)
	{
		boolean retval = false;
        if (year % 4 != 0)
		// leap years occur every 4 years but not on centuries unless its a 400 year century.
        {
            retval = false;
        }
		else if ( (year >= GREGORIAN_CUTOFF_YEAR) && ((year % 100 != 0) || (year % 400 == 0)) )
		// if this year is in the Gregorian Calendar then check additional rules
		{
			retval = true;
        }
		return (retval);
	}
    /*
     *  Returns number of milli seconds since 1-1-70 (GMT time)
     */
    private static long UTC(int year, int month, int date, int hrs, int min, int sec)
	{
        // convert year, month and date to a day offset relative the Jan 1, 0001
        long f = daysSince(year + 1900, month, date);
        // change offset to Jan 1, 1970
        f -= DAYS_TILL_1970;
        // add the hrs, min, sec & msec components
        f = f * 24 + hrs;
        f = f * 60 + min;
        f = f * 60 + sec;
        f = f * 1000;
        // return this value
        return f;
    }

    private int dayOfWeek(int year, int month, int day)
    {
        int cent;
        int temp;
        int mm = month + 1;
        if (mm < 3) {
            mm += 12;
            --year;
        }
        cent = year / 100;				/* 19th, 20th, or 21th etc century */
        year %= 100;					/* Tens of years (00->99) */
        temp = day;
        temp += (((mm + 1) * 26) / 10);	/* Advance to the start of the month */
        temp += year;					/* [K] Add in the year */
        temp += (year / 4);				/* [K/4] Correct for leap years */

		/* Because of the "% 7" term, -(2*J), and +(5*J) */
        /* give the same answer: */
        temp += (cent * 5);				/* [J*5] Correct for centuries */

        temp += (cent / 4);				/* [J/4] Give extra day ever 400 years */

        temp %= 7;						/* 7 days in a week */

        if (temp == 0)
		{
            /* Wrap Saturday to be the last day of week */
            temp = 7;
        }
        return temp;
    }

    private void computeComponents()
	{
  		long t = time + MSEC_TILL_1970 + zone.getRawOffset();
		time = t-MSEC_TILL_1970; /* remembering the offset+time-EPOCH, so that offset does not get lost when queried from getTime()  -CQ568473*/
        fields[DAY_OF_WEEK] = (int)((t / MSEC_PER_DAY) % 7) + 1;
        fields[MILLISECOND] = (int)(t % 1000);
        t /= 1000;
        fields[SECOND] = (int)(t % 60);
        t /= 60;
        fields[MINUTE] = (int)(t % 60);
        t /= 60;
        int hrs = (int)(t % 24);
        t /= 24;

        // figure out what year this is

        // start with the number of days since the beginning of this calender
        int d = (int)(t - epoch);

        // compute the number of 4 century leap years since the beginning
        int n400 = d / daysIn400Years;

        // compute the number of days since the last 4 century leap year
        d = d % daysIn400Years;

        // compute the number of century non-leap years since the last 4 century leap year
        int n100 = d / daysIn100Years;

        // compute the number of days since the last century year
        d = d % daysIn100Years;

        // compute the number of leap years since the last century leap
        int n4 = d / daysIn4Years;

        // compute the number of days since the last leap year
        d = d % daysIn4Years;

        // compute the number of years since the last leap year
        int n1 = d / daysInYears;

        // compute the number of days since the last year
        d = d % daysInYears + 1;

        // add all the years together
        int year = (n400 * 400 + n100 * 100 + n4 * 4 + n1);

        // adjust if this year is a leap year
        if (!((n100 == 4) || (n1 == 4))) {
            ++year;
        }

        // determine which month we are in by subtracting off the days of each month
        t = t - daysSince(year, JANUARY, 1) + 1;
        int month = JANUARY;
        do {
            // get the number of days for the next month
            d = DAYS[month];
            if ((month == FEBRUARY) && isLeapYear(year)) {
                // adjust for leap year
                ++d;
            }

            // if the number of days for the next month is greater the this day
            // then I'm done looking for the month
            if (d >= t)
			{
                break;
            }
            month++;
            // else deduct the number of days of the month
            t -= d;
        } while (true);

        // the remainder is the day of the month
        int date = (int)t;

        // if we are in Daylight Savings Time then increment the hour by 1 with carry
        if (zone.getRawOffset() != zone.getOffset(1, year, month, date,
            fields[DAY_OF_WEEK], (int)(hrs * MSEC_PER_HOUR)))
			{
            // offsets don't match - we must be in daylight savings time
			time += 3600000; /* Add one hour daylight saving to milliseconds time also */
			if (++hrs == 24)
			{
                hrs = 0;
                if (++date > DAYS[month])
				{
                    date = 1;
                    ++month;
                }
                if (++fields[DAY_OF_WEEK] > 8)
				{
                    fields[DAY_OF_WEEK] = 1;
                }
            }
			}

        fields[YEAR] = year;
        fields[MONTH] = month;
        fields[DATE] = date;
        fields[HOUR_OF_DAY] = hrs;
        if (hrs < 12)
		{
            fields[HOUR] = hrs;
            fields[AM_PM] = AM;
        }
		else
		{
            fields[HOUR] = hrs - 12;
            fields[AM_PM] = PM;
        }
    }

    /*
     *  convert year, month, date to number of days since Dec 31, 0000
     */
    private static int daysSince(int year, int month, int date)
    {
        // make sure the month is in range
        while (month >= 12)
		{
            month -= 12;
            ++year;
        }
        while (month < 0)
		{
            month += 12;
            --year;
        }

        int f = epoch - 1;                          // start with the beginning of our calender
        f += (year - 1) * daysInYears;              // add days not counting leap years
        f += (year - 1) / 4;                        // add 1 day for each leap lear
        // if this year is in the Gregorian Calendar then check additional rules
        if (year >= GREGORIAN_CUTOFF_YEAR)
		{
            f -= (year - 1) / 100;                  // but don't count centuries
            f += (year - 1) / 400;                  // unless it's a 400 year century
        }
        /*
        else
		{
            f += (GREGORIAN_CUTOFF_YEAR - year) / 100;
            f -= (GREGORIAN_CUTOFF_YEAR - year) / 400;
        }
        */
        f += PRIORDAYS[month];                      // account for the days in prior months
        if ((month > FEBRUARY) && isLeapYear(year)) // account for this year being a leap year
		{
            ++f;
        }
        f += date;                                  // add the days in this month
        return f;                                   // and were done
    }
}

