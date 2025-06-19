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
*  Task/Module Name    :  TimeZone
*  File Name           :  TimeZone.java
*  Author              :  Steve Coul
*  Originated          :  uchai
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   sreejitr  $$Date:   May 23 2011 14:10:00  $
*
******************************************************************************/


package java.util;

/**
 * TimeZone objects represent time zone offset and daylight savings.
 */
public abstract class TimeZone
{
	/**
	 * Null constructor.
	 */
	public TimeZone()
	{
	}

	/**
	 * Calculate the offset to add to a UTC time value for a given date.
	 * @param era		date era.
	 * @param year		date year.
	 * @param month		date month.
	 * @param day		date day.
	 * @param dayOfWeek	date day of week.
	 * @param milliseconds	date milliseconds.
	 * @return UTC value offset.
	 */
    public abstract int getOffset(int era, int year, int month, int day, int dayOfWeek, int milliseconds);

	/**
	 * Get timezone UTC offset ignoring DST.
	 */
    public abstract int getRawOffset();

	/**
	 * Query if this timezone uses DST.
	 * @return <code>true</code> if DST applies to this time zone.
	 */
    public abstract boolean useDaylightTime();

	/**
	 * Get ID of this time zone.
	 * @return String.
	 */
    public
	String getID()
	{
		return "GMT";
	}

	/* The following are defined later for readability */
	/* tzID: String array of supported IDs */
	/* tzOffset: integer array of raw offset in minutes */
	/* tzType: char array of daylight saving types */
	/* maxIDs: number of supported timezones */


	/* The default TimeZone (initially null) */
	private static TimeZone defaultTz;

	/**
	 * Construct and return a <code>TimeZone</code> object for the
	 * given ID.  An ID of "LocalTime" gives the local time zone.
	 * @param ID		ID String for time zone to lookup.
	 * @return	new time zone object. If the ID isn't known, a timezone for GMT is returned.
	 */
    public static TimeZone getTimeZone(String ID)
    {
		int i;
		int rawOffset;

		for (i=0; i<maxIDs; i++) {
			if (ID.equals (tzID [i])) {
				if (tzOffset[i] == LOCALTIME)
				{
					/* this gets whatever timezone offset is described in TOT */
					rawOffset = getTimezoneN() / 60;  /* offset in minutes */
					rawOffset = -rawOffset;		/* invert it */
				}
				else
				{
					rawOffset = tzOffset[i];
				}

				return new SimpleTimeZone (mins * rawOffset, ID, tzType[i]);
			}
		}

		/* TODO: should we return null? */
		return new SimpleTimeZone(0, "GMT", DST_NONE);
    }

	/**
	 * Return a time zone object for the GMT time zone.
	 */
    public static TimeZone getDefault()
    {
		boolean daylight;
		int offset, i;

		if (defaultTz == null) {
			defaultTz = new SimpleTimeZone (0, "GMT", DST_NONE);
		}

		return defaultTz;
    }

	/**
	 * Get a list of known time zone's by their ID strings.
	 * @return	array of available timezone strings.
	 */
    public static
	String[] getAvailableIDs()
    {
		String available_ids[] = new String [maxIDs];

		System.arraycopy (tzID, 0, available_ids, 0, maxIDs);
        return available_ids;
    }

	/* ID to indicate what type of daylight savings time rules */
	/* are in effect for this time zone */
	static final int DST_NONE = 0;
	static final int DST_US = 1;
	static final int DST_WET = 2;
	static final int DST_ECT = 3;
	static final int DST_AUSTRALIA = 4;
	static final int DST_TASMANIA = 5;
	static final int DST_NZL = 6;
	static final int DST_ITA = 7;

	static final short LOCALTIME = (short)0xBEEF;		/* ..any value bigger than 24*60 */
	private static final int mins = 60 * 1000;

    private static native boolean getDaylightN();
    private static native int getTimezoneN();


	/* CLDC supports only a few timezones */

	private static final String [] tzID = {
		"GMT",
		"EST",
		"CST",
		"MST",
		"PST",
		"Europe/London",
		"LocalTime",
		"Italy/Spain"
	};

	private static final short [] tzOffset = {
		0,		/* GMT */
		-300,	/* EST */
		-360,	/* CST */
		-420,	/* MST */
		-480,	/* PST */
		0,		/* Europe/London */
		LOCALTIME, /* Special LocalTime */
		60,		/* Italy/Spain */
	};

	private static final char [] tzType = {
		DST_NONE,	/* GMT */
		DST_US,		/* EST */
		DST_US,		/* EST */
		DST_US,		/* MST */
		DST_US,		/* PST */
		DST_WET,	/* Europe/London */
		DST_NONE,	/* Special LocalTime */
		DST_ITA, 	/* Italy/Spain */
	};



	private static final int maxIDs = tzID.length;
}

/*

During the period commencing at 2 o'clock antemeridian on the first Sunday of
April of each year and ending at 2 o'clock antemeridian on the last Sunday of
October of each year, the standard time of each zone established by sections
261 to 264 of this title, as modified by section 265 of this title, shall be
advanced one hour and such time as so advanced shall for the purposes of such
sections 261 to 264, as so modified, be the standard time of such zone during
such period; however, (1) any State that lies entirely within one time zone may
by law exempt itself from the provisions of this subsection providing for the
advancement of time, but only if that law provides that the entire State
(including all political subdivisions thereof) shall observe the standard time
otherwise applicable during that period, and (2) any State with parts thereof
in more than one time zone may by law exempt either the entire State as
provided in (1) or may exempt the entire area of the State lying within any
time zone.

Finland: +2 hours (Local summer +3 hours)
France: +1 hours (Local summer +2 hours)
Germany: +1 hours (Local summer +2 hours)
United Kingdom: 0 hours (Local summer +1 hours)
USA Central: -6 hours (Local summer -5 hours)
USA Eastern: -5 hours (Local summer -4 hours)
USA Mountain: -7 hours (Local summer -6 hours)
USA Arizona: -7 hours
USA Indiana East: -5 hours
USA Pacific: -8 hours (Local summer -7 hours)
USA Alaska: -9 hours (Local summer -8 hours)
USA Aleutian: -10 hours
USA Hawaii: -10 hours
*/
