#include "xtvtypes.h"

#ifdef USING_TDATE

#include "tdate.h"

#define MIN_JULIAN			((XUSHORT)40587)	/* earliest date supported by this module (January 1 1970) */
#define MAX_JULIAN			((XUSHORT)65423)	/* latest date supported by this module (December 31 2037) */
#define YEAR				(365.25*24*60*60)	/* roughly the number of seconds in a year */
#define LAST_SUPPORTED_YEAR	2038				/* problem with this year-maybe last supported year in ANSI*/

#define	_GROUP_ID_              XDEBUG_G_HARM
#define	_FILE_NAME_             "tdatestub.c"

/**********************************************************************************/
static XSTATUS	Mjd2Ymd(	XUSHORT	mjd,
							XUSHORT	*year,
							XUSHORT	*month,
							XUSHORT	*day);

static XSTATUS	Ymd2Mjd(	XUSHORT	year,
							XUSHORT	month,
							XUSHORT	day,
							XUSHORT	*mjd);

static XSTATUS	Mjd2Ansi(	XUSHORT	mjd,
							XULONG	*ansi);

static XSTATUS  Ansi2Mjd(	XULONG	ansi,
							XUSHORT *mjd,
							XLONG	*day_time);


XSTATUS XMW_TIME_GetCurrent(XTIME *time);

XSTATUS XMW_TIME_GetCurrent(XTIME *time)
{
    return TDATE_GetCurrent((XTIME*)time);
}

/*****  Get the current GMT (UTC) time  ******************************************/
XSTATUS TDATE_GetCurrent(
	XTIME		*date_time
)
{
	XSTATUS				status = X_OK;

	date_time->time = (XULONG)(30 * YEAR); /* stub for year 2003 */
	date_time->milli = 0;

	return(status);
}

/*****  Get the timezone  *******************************************************/
XSTATUS TDATE_GetTimeZone(
	XLONG *offset
)
{
	XSTATUS				status=X_OK;
	*offset=0;
	\
	return(status);
}

/*****  Add an offset to a date time  ******************************************/
XTIME TDATE_Add(
	XTIME		date_time,
	XLONG				duration
)
{
	XLONG			ret_milli;
	XULONG			ret_time;
	XTIME	ret_tdate;

	ret_milli = date_time.milli + duration % 1000;
	ret_time  = date_time.time + duration / 1000;

	ret_time += ret_milli / 1000;
	ret_milli = ret_milli % 1000;

	if (ret_milli < 0) {
		ret_milli += 1000;
		ret_time--;
	}

	ret_tdate.milli = (XUSHORT)ret_milli;
	ret_tdate.time = ret_time;

	return (ret_tdate);
}

/*****  Compute the difference between 2 date times  *************************/
XLONG TDATE_Diff(
	XTIME		date_time1,
	XTIME		date_time2
)
{
	XSHORT	ret_milli;
	XLONG	ret_secs;
	XLONG	ret_duration;

    ret_secs = (XLONG)date_time1.time - (XLONG)date_time2.time;
	ret_milli = (short)(date_time1.milli - date_time2.milli);

	if (ret_secs > 0 && ret_milli < 0) {
		ret_secs --;
		ret_milli += 1000;
	}

	if (ret_secs < 0 && ret_milli > 0) {
		ret_secs ++;
		ret_milli -= 1000;
	}

    if (ret_secs > TD_MAX_DURATION)
    {
        ret_secs = TD_MAX_DURATION;
		ret_milli = 0;
    }

    if (ret_secs < -1*TD_MAX_DURATION)
    {
        ret_secs = -1*TD_MAX_DURATION;
		ret_milli = 0;
    }

    ret_duration = ret_secs * 1000;
	ret_duration += ret_milli;

	return (ret_duration);
}

/*****  Compare times (-1)time1 < time2 (0)time1 = time2 (1)time1 > time2  ***/
int TDATE_Compare(
	XTIME		date_time1,
	XTIME		date_time2
)
{
	int retval;

	if (date_time1.time > date_time2.time) {
		retval = 1;
	} else
	if (date_time1.time < date_time2.time) {
		retval = -1;
	} else
	if (date_time1.milli > date_time2.milli) {
		retval = 1;
	} else
	if (date_time1.milli < date_time2.milli) {
		retval = -1;
	} else {
		retval = 0;
	}
	return (retval);

}

/*****  Build a time-date from Gregorian date (e.g. MM/DD/YYYY HH:MM:SS).  ***/
XSTATUS TDATE_FromGregorian(
	TDATE_GREGORIAN	*gregorian,
	XTIME		*date_time
)
{
	XUSHORT mjd;
	XSTATUS status;

	status = Ymd2Mjd(
		gregorian->year,
		gregorian->month,
		gregorian->day,
		&mjd);

	if (status==X_OK)
		status = Mjd2Ansi(mjd, &(date_time->time));

	if (status==X_OK) {
		date_time->time +=  gregorian->hours*(60*60) +
							gregorian->mins*60 +
							gregorian->secs;

		date_time->milli = gregorian->milli;
	}

	return (status);
}

/*****  Build Gregorian date (e.g. MM/DD/YYYY HH:MM:SS) from date-time  ******/
XSTATUS TDATE_ToGregorian(
	XTIME		date_time,
	TDATE_GREGORIAN	*gregorian
)
{
	XLONG   day_time;
	XUSHORT mjd;
	XUSHORT year = 0;
	XUSHORT month = 0;
	XUSHORT day = 0;
	XSTATUS status;

	status = Ansi2Mjd(date_time.time, &mjd, &day_time);

	if (status==X_OK) {
		Mjd2Ymd(mjd, &year, &month, &day);
		gregorian->year = year;
		gregorian->month = (char)month;
		gregorian->day = (char)day;
		gregorian->hours = (XUCHAR)(day_time/(60*60));
		day_time -= gregorian->hours*(60*60);
		gregorian->mins = (XUCHAR)(day_time/60);
		day_time -= gregorian->mins*60;
		gregorian->secs = (char)day_time;
		gregorian->milli = (XUSHORT)date_time.milli;
		gregorian->wkday = (XUCHAR)((mjd + 3) % 7);
	}

	return (status);
}

/*****  Build a time-date given a modified julian date value  ****************/
XSTATUS TDATE_FromMJD(
	TDATE_MODIFIED_JULIAN_DATE	*mjd,
	XTIME					*date_time 
)
{
	XSTATUS status;

	status=Mjd2Ansi(mjd->mjd, &(date_time->time));
	date_time->time += mjd->day_time;

	return (status);
}

/*****  Build a modified julian date given a time-date  **********************/
XSTATUS TDATE_ToMJD(
	XTIME					date_time, 
	TDATE_MODIFIED_JULIAN_DATE	*mjd
)
{
	XSTATUS status;

	status=Ansi2Mjd(date_time.time,&(mjd->mjd),&(mjd->day_time));

	return (status);
}




/**********************************************************************************/
static XSTATUS Ymd2Mjd(XUSHORT year, XUSHORT month, XUSHORT day, XUSHORT *mjd)
{
	XLONG   jul;

	if (!mjd)
		return (X_ERROR);

	if (year < 1970 || year > LAST_SUPPORTED_YEAR || month < 1 || month > 12 || day < 1 || day > 31) {
		*mjd = 0xFFFF;
 		return (X_ERROR);
	}

	if (month > 2) {
		month++;
	} else {
		--year;
		month+=13;
	}

	jul = (XLONG)(((XLONG)(365.25*year))+((XLONG)(30.6001*month))+day-679018.5);
	*mjd = (XUSHORT)jul;

	return (X_OK);
}

/**********************************************************************************/
static XSTATUS Mjd2Ymd(XUSHORT mjd, XUSHORT *year, XUSHORT *month, XUSHORT *day)
{
	XUSHORT	y_tag, m_tag, k;
	double	y_tag_f, m_tag_f, mjd_f;

	if (mjd < MIN_JULIAN || mjd > MAX_JULIAN)
		return (X_ERROR);

	mjd_f = mjd;
	y_tag_f = ( mjd_f - 15078.2)/365.25;
	y_tag = (XUSHORT)y_tag_f;
	m_tag_f = (mjd_f - 14956.1 - (XUSHORT)(y_tag * 365.25))/30.6001;
	m_tag = (XUSHORT)m_tag_f;
	*day = (XUSHORT)(mjd - 14956 - (XUSHORT)(y_tag * 365.25) - (XUSHORT)(m_tag * 30.6001));
	k = (XUSHORT)(((m_tag == 14)||(m_tag == 15)) ? 1 : 0);
	*year = (XUSHORT)(y_tag + k + 1900);
	*month = (XUSHORT)(m_tag - 1 - (k * 12));

	return (X_OK);
}

/**********************************************************************************/
static XSTATUS Mjd2Ansi(XUSHORT mjd, XULONG *ansi)
{
	if (!ansi)
		return (X_ERROR);

	if (mjd < MIN_JULIAN || mjd > MAX_JULIAN) {
		*ansi=0xffffffffUL;
		return (X_ERROR);
	}

	*ansi = (mjd - MIN_JULIAN)*24*60*60UL;

	return (X_OK);
}

/**********************************************************************************/
static XSTATUS Ansi2Mjd(XULONG ansi, XUSHORT *mjd, XLONG *day_time)
{
	if (!mjd)
		return (X_ERROR);

	*day_time = ansi % (24*60*60UL);
	*mjd = (XUSHORT)(ansi/(24*60*60UL) + MIN_JULIAN);
	if (*mjd < MIN_JULIAN || *mjd > MAX_JULIAN)
		return (X_ERROR);

	return (X_OK);
}


#endif /* USING_TDATE */
