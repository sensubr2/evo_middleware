
/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/


package java.util;

class SimpleTimeZone extends TimeZone
{
	public SimpleTimeZone(int rawOffset, String ID, int dstID) {
		this.rawOffset = rawOffset;
		this.ID = ID;
		dst_rules = dstID;
		if (dst_rules == DST_US) {
			// First April Sunday - Last October Sunday (at 2:00 am)
			startMonth = Calendar.APRIL;
			endMonth = Calendar.OCTOBER;
			startTime = 120*mins;
			endTime = 60*mins;
		} else if (dst_rules == DST_WET) {
			// Last March Sunday - Last October Sunday (at 1:00 am)
			startMonth = Calendar.MARCH;
			endMonth = Calendar.OCTOBER;
			startTime = 60*mins;
			endTime = 60*mins;
		} else if (dst_rules == DST_ECT) {
			// Last March Sunday - Last October Sunday (at 2:00 am)
			startMonth = Calendar.MARCH;
			endMonth = Calendar.OCTOBER;
			startTime = 120*mins;
			endTime = 120*mins;
		} else if (dst_rules == DST_AUSTRALIA) {
			// Last October Sunday - Last March Sunday (at 2:00 am)
			startMonth = Calendar.OCTOBER;
			endMonth = Calendar.MARCH;
			startTime = 120*mins;
			endTime = 120*mins;
		} else if (dst_rules == DST_TASMANIA) {
			// First October Sunday - Last March Sunday (at 2:00 am)
			startMonth = Calendar.OCTOBER;
			endMonth = Calendar.MARCH;
			startTime = 120*mins;
			endTime = 120*mins;
		} else if (dst_rules == DST_NZL) {
			// First October Sunday - Third March Sunday (at 2:00 am)
			startMonth = Calendar.OCTOBER;
			endMonth = Calendar.MARCH;
			startTime = 120*mins;
			endTime = 120*mins;
		} else if (dst_rules == DST_ITA) {
			startMonth = Calendar.MARCH;
			endMonth = Calendar.OCTOBER;
			startTime = 120*mins;
			endTime = 120*mins;
		}
		// day is always Sunday
		// dayofweek is either first or last (1 or -1)
	}

    public int getOffset(int era, int year, int month, int day, 
        int dayOfWeek, int millis) {

		if (useDaylightTime()) {
			if (inDaylightTime(year, month, day, dayOfWeek, millis)) {
				return rawOffset + (60 * mins);
			}
		}
		return rawOffset;
	}

	public String getID() {
		return ID;
	}

    public int getRawOffset() {
		return rawOffset;
	}

    public boolean useDaylightTime() {
		if (dst_rules != DST_NONE) {
			return true;
		} else {
			return false;
		}
	}

	private int first_nth_sunday(int day, int dayOfWeek, int n) {
        int firstDayOfMonth = (dayOfWeek - day + 7) % 7 + Calendar.SUNDAY;

			// start with earliest day and move up to Sunday
		return 1 + (n-1)*7 + (Calendar.SUNDAY - firstDayOfMonth + 7) % 7;
	}

	private int last_sunday(int day, int dayOfWeek) {
        int lastDayOfMonth = (dayOfWeek - day + 31 - Calendar.SUNDAY) % 7
							+ Calendar.SUNDAY;

		// 31 works because we are only interested in March or October
		// both of which have 31 days

			// start with last day and back up to Sunday
		return 31 - (lastDayOfMonth - Calendar.SUNDAY + 7) % 7;
	}

	private boolean inDaylightTime(int year, int month, int day, 
									int dayOfWeek, int time) {

		int numDays;
		int dst_date;

		if (startMonth < endMonth) {
			/* US or Europe rules */
			if ((month < startMonth) || (month > endMonth)) {
				return false;
			}
		} else {
			/* Australian or New Zealand rules */
			if ((month < startMonth) && (month > endMonth)) {
				return false;
			}
		}

		if ((month != startMonth) && (month != endMonth)) {
			return true;
		}

		if (month == startMonth) {
			if (dst_rules == DST_US || dst_rules == DST_TASMANIA
				|| dst_rules == DST_NZL) {
				dst_date = first_nth_sunday(day, dayOfWeek, 1);
			} else {
				dst_date = last_sunday(day, dayOfWeek);
			}
			if (day < dst_date) {
				return false;
			}
			if ((day == dst_date) && (time < startTime)) {
				return false;
			}
		} else {
			if (dst_rules == DST_NZL) {
				dst_date = first_nth_sunday(day, dayOfWeek, 3);
			} else {
				dst_date = last_sunday(day, dayOfWeek);
			}
			if (day > dst_date) {
				return false;
			}
			if ((day == dst_date) && (time >= endTime)) {
				return false;
			}
		}
		return true;
	}

	private int dst_rules;
    private int rawOffset;
    private String ID;
    private int startTime, endTime;
    private int startMonth, endMonth;

	private static final int LAST = -1;
	private static final int mins = 60 * 1000;

}

