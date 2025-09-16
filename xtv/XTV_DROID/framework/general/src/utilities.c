/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   

  
  ===========================================================================
   File name: xapp_util.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "utilities.h"
#include "xapp.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MIN_JULIAN ((XUSHORT)40587) /* earliest date supported by this module (January 1 1970) */
#define MAX_JULIAN ((XUSHORT)65423) /* latest date supported by this module (December 31 2037) */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/
static XSTATUS Utilities_Ansi2Mjd(_in_  XULONG  ansi,
                        _out_ XUSHORT *pMjd,
                        _out_ XLONG   *pDay_time);

static XSTATUS Utilities_Mjd2Ymd(XUSHORT mjd,
								 XUSHORT *year,
								 XUSHORT *month, XUSHORT *day);

/*****************************************************************************/
/* General definitions section */


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/

/* util */

/*---------------------------------------------------------------------------*/
XSTATUS XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts)
/*!<
  \Description: Add a two bytes to an unsigned short.
  \Parameters: 
      \- val : The unsigned short (output parameter). 
      \- bts : The two bytes (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{


	XSTATUS status = XSTATUS_OK;


    *val = (XUSHORT)((bts[0]<<8) + bts[1]);

    return (status);
}


/*---------------------------------------------------------------------------*/
XSTATUS XFourBytesToUlong(_out_	XULONG	*val, _in_	const XUCHAR *bts)
/*!<
  \Description: Add a four bytes to an unsigned long.
  \Parameters: 
      \- val : The unsigned long (output parameter). 
      \- bts : The four bytes (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{


	XSTATUS status = XSTATUS_OK;


    *val = (XULONG)(((XULONG)bts[0]<<24) +
					((XULONG)bts[1]<<16) +
					((XULONG)bts[2]<<8 ) +
					(XULONG)bts[3]);

    return (status);
}


/*---------------------------------------------------------------------------*/
XSTATUS XUshortToTwoBytes(_out_	XUCHAR	*bts, _in_	XUSHORT val)
/*!<
  \Description: Separate an unsigned short to two bytes
  \Parameters: 
      \- bts : The two bytes (output parameter).
      \- val : The unsigned short (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{


	XSTATUS status = XSTATUS_OK;


	bts[0] = (val & 0xFF00) >> 8;
	bts[1] = (val & 0x00FF);

    return (status);
}


/*---------------------------------------------------------------------------*/
XSTATUS XUlongToFourBytes(_out_	XUCHAR	*bts, _in_	XULONG	val)
/*!<
  \Description: Separate an unsigned long to four bytes.
  \Parameters: 
      \- bts : The four bytes (output parameter).
      \- val : The unsigned long (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{


	XSTATUS status = XSTATUS_OK;


	bts[0] = (XUCHAR) ((val & 0xFF000000) >> 24);
	bts[1] = (XUCHAR) ((val & 0x00FF0000) >> 16);
    bts[2] = (XUCHAR) ((val & 0x0000FF00) >> 8);
    bts[3] = (XUCHAR)  (val & 0x000000FF) ;

    return (status);
}
//=============================================================================
//=============================================================================

XSTATUS XAPP_Utilities_TDATE_ToGregorian(TDATE_TIME date_time,TDATE_GREGORIAN	*gregorian)
{
	XLONG   day_time;
	XUSHORT mjd;
	XUSHORT year;
	XUSHORT month;
	XUSHORT day;
	XSTATUS status;

	status = Utilities_Ansi2Mjd(date_time.time, &mjd, &day_time);

	if (status==X_OK) {
		Utilities_Mjd2Ymd(mjd, &year, &month, &day);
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

/*---------------------------------------------------------------------------*/
static XSTATUS Utilities_Ansi2Mjd(_in_  XULONG  ansi,
                        _out_ XUSHORT *pMjd,
                        _out_ XLONG   *pDay_time)
/*!<
  \Description:
  \Parameters:
      \- ansi :
      \- pMjd :
      \- pDay_time :
  \Returns:
\*---------------------------------------------------------------------------*/
{


	if (!pMjd)
        return (X_ERROR);

    *pDay_time = ansi % (24 * 60 * 60UL);
    *pMjd = (XUSHORT)(ansi / (24 * 60 * 60UL) + MIN_JULIAN);
    if (*pMjd < MIN_JULIAN || *pMjd > MAX_JULIAN)
        return (X_ERROR);

    return (X_OK);
}
static XSTATUS Utilities_Mjd2Ymd(XUSHORT mjd, XUSHORT *year, XUSHORT *month, XUSHORT *day)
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
/*---------------------------------------------------------------------------*/
XTIME XAPP_Utilities_TDATE_Add( _in_ XTIME date_time,_in_ XLONG  duration )
/*!<
  \Description:
  \Parameters:
      \- ansi :
      \- pMjd :
      \- pDay_time :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XLONG       ret_milli;
    XULONG      ret_time;
    XTIME  ret_tdate;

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


//JU@NDS Solution of Snigdha for MOR: should be called only via script running because includes XAPP_REPORT prints
XLONG Map_Speeds(_in_ XLONG speed)
{

XLONG local_speed=0;

#if defined(XTVSER_CONFIG_PROJECT_MOR)
				
//JU@NDS I use XAPP_WARNING level for getting this print in xml
					switch (speed)
					{
						case 6000:
							local_speed = 4000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR Speed: %d" ,local_speed);
							break;
							
						case 12000:
							local_speed= 8000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR Speed: %d" ,local_speed);
							break;
						
						case -6000:
							local_speed = -4000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR Speed: %d" ,local_speed);
							break;
						
						case -12000:
							local_speed= -8000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR Speed: %d" ,local_speed);
							break;
						
						case -2000:
							local_speed= -4000;
							//XAPP_Debug (XAPP_WARNING, "MOR Speed: %d" ,local_speed);
							break;
						
						case 30000:
							#if defined(PROJECT_ASTRO)
							local_speed= 32000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR ASTRO Speed: %d" ,local_speed);
							#else
							local_speed = speed ;
							#endif
							break;

						case 32000:
							#if ! defined(PROJECT_ASTRO)
							local_speed= 30000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR NOT ASTRO Speed: %d" ,local_speed);
							#else
							local_speed = speed ;
							#endif
							break;

						case -30000:
							#if defined(PROJECT_ASTRO)
							local_speed= -32000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR ASTRO Speed: %d" ,local_speed);
							#else
							local_speed = speed ;							
							#endif
							break;

						case -32000:
							#if ! defined(PROJECT_ASTRO)
							local_speed= -30000;
							//XAPP_Debug (XAPP_WARNING, "Mapping to MOR NOT ASTRO Speed: %d" ,local_speed);
							#else
							local_speed = speed ;							
							#endif
							break;

						default:
							local_speed = speed ;
							break;
					}
		return local_speed;			
#else

//TODO: We can also to map the MOR speed to OTV speed here.So a script with MOR speed can be run on OTV as well 
/*JU@NDS if it will be implemented should be removed define in xapp_play.c in calling of this function */
#endif
}
