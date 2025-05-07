/******************************************************************************
*  Copyright (c) 1996  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*  Project Name        : XTV
*  Task/Module Name    : CRID Resolver
*  File Name           : crtimes.c
*  Author              : Marjorie Jones
*  Originated          : 26/04/04
*
*  Description         : Time conversion routines needed by the CRID resolver
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   pramodm  $$Date:   Nov 10 2005 17:44:30  $
*
******************************************************************************/
/* Ansi Includes */
#include <time.h>           /* Needed for gdb.h */

#include "type.h"           /* General types */
#include "ucos.h"           /* needed for rtc.h */

/* API includes */
#include "apitype.h"
#include "apirtc.h"

/* Intermodule includes */
#include "rtc.h"
#include "crtimes.h"

#define LOCAL_TIME_FOR_EXPIRATION (86399)             /*This is additional time added for expiry calculated as (24 hrs - 1sec) in secs*/

/******************************************************************************
 *
 * Function Name : GetTimeStampNow
 *
 * Description: This function returns the current time as a value of type 
 *              TIME_STAMP
 *                                                                     
 * Arguments  : none
 *                                                                     
 * Modifies   : none                                                   
 *                                                                     
 * Returns    : supplied time as an NDS_TIME            
 *                                                                     
 *
 *****************************************************************************/

TIME_STAMP GetTimeStampNow (void)     
{
    NDS_TIME            nds_time_now;
  
    if (GetUtcNdsCurrentTime (&nds_time_now) == OK)
    {
        return ConvertNdsTimeToTimeStamp (&nds_time_now);
    }
    else
    {
        /* Now is cancelled */
        return 0;
    }
}


/*******************************************************************************
 *
 *  Function Name : ConvertExpiryDateToXTime
 *  Description   :    Converts from MJD format to XTIME format
 *
 *  Parameters    : IN - upid_exp_date
 *  Changes       :  None
 *  Returns       :   ULONG (time in XTIME format)
 *    
 ******************************************************************************/
ULONG ConvertExpiryDateToXTime(USHORT exp_date)
{
	NDS_TIME nds_time;

	nds_time.mjd = exp_date;
	nds_time.mutc = LOCAL_TIME_FOR_EXPIRATION;
	return(ConvertNdsTimeToTimeStamp(&nds_time));
}
	

