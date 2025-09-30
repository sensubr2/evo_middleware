/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
******************************************************************************
*
*  Project Name        :  FTA WORLDSAT CORE
*  Task/Module Name    :  Common Interface Date and Time
*  File Name           :  CiDt.c
*  Author              :  Didier Convenant
*  Originated          :  20 February 2004
*
*  Description         :  Get the date and time and pass it to the common interface drivers
*                       :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*     - v1.0        Initial version.
*
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Dec 13 2006 18:28:54  $
*
******************************************************************************/


/*****************************************************************************/
/* include files                                                             */
/*****************************************************************************/

#include <time.h>


#include "type.h"
#ifdef    CI_SUPPORT
#include "apitype.h"
#include "ca_core.h"
#include "ucos.h"
#include "cidt.h"
#include "hdicicam.h"

/*****************************************************************************/
/* #defines                                                                  */
/*****************************************************************************/

#define CASM_SECONDS_PER_MN         (60)
#define CASM_SECONDS_PER_HOUR       (3600)
#define MJD_01JAN1970               (40587)  /* Modified Julian Date representation */
#define SECONDS_PER_DAY             (60 * 60 * 24)
/*****************************************************************************/
/* typedefs - emunerations                                                   */
/*****************************************************************************/

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/*****************************************************************************/
/* data definitions                                                          */
/*****************************************************************************/

/*****************************************************************************/
/* function prototypes                                                       */
/*****************************************************************************/

/*****************************************************************************/
/* local macros                                                              */
/*****************************************************************************/
/*******************************************************************************
 *
 *  Function Name : CORECiDtTimeRequest
 *  Description   : Call back function from the common interface stack.
 *                    It aks the core for the date and time
 *
 *  Parameters    : ULONG *utc_time,, SHORT *local_offset
 *  Changes       : 
 *  Returns       : OK on success ERROR otherwise.
 *    
 ******************************************************************************/
HDI_STATUS CORECiDtTimeRequest(    ULONG    *utc_time, 
                                SHORT    *local_offset)
{
    HDI_STATUS status=ERROR;
    USHORT mjd_time=0;
    ULONG utc_time_temp=0;
    struct tm current_time_tm;
#ifdef CI_DT_DEBUG
    char text[100];

    sprintf((char*)text,"\nCORECiDtTimeRequest\n");
    CaOutputDebug(text);
#endif

    /* Get the time and date from the core */
    if(CORE_GetCurrentTime(&current_time_tm) == OK)
    {    

        /* Convert year month and day to Modified Julian Date */
        CasmYMDToMjd ( &mjd_time,(USHORT)current_time_tm.tm_year,(UBYTE)current_time_tm.tm_mon,
            (UBYTE)current_time_tm.tm_mday ) ;

        /* Convert Modified Julian Date to secondes */
        utc_time_temp = (mjd_time - MJD_01JAN1970);
        utc_time_temp = utc_time_temp * SECONDS_PER_DAY;
        utc_time_temp += (ULONG)	(current_time_tm.tm_sec + 
							(current_time_tm.tm_min * CASM_SECONDS_PER_MN) +
							(current_time_tm.tm_hour * CASM_SECONDS_PER_HOUR));

        /* Fill the output parameter */             
        *utc_time = utc_time_temp;

        /* Currently we do not fill the current local offset */
        *local_offset = NO_LOCAL_OFFSET;
        status=OK;
    }
    else
    {
        /* The GetTimeDate function failed */
        status=ERROR;
    }

    return status;
}
#endif    /*CI_SUPPORT*/


