/* File: ststopg.c */
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  ststopg.c The page segment is copied to the segment
*                      :  storage buffer.  Page header data is extracted from
*                      :  the segment using the page header parsing function. 
*                      :  For each region within the segment, the region data
*                      :  is extracted using the region-in-page parsing
*                      :  function and then written to an instance of PG ADT.
*                      :
*
* Changes:-
* 
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |14/03/96|K Weatherhead SSL|OBS7515 commented in sttimers() call.
* |15/03/96|K Weatherhead SSL|OBS7518 clear gl_changed_obs[].
* |19/03/96|K Weatherhead SSL|OBS7530 new STSetTimers return code.
* |25/03/96|K Weatherhead SSL|OBS7528 exit earlier (with error) if ADTs fail.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   HAYESA  $$Date:   20 Jul 1999 14:06:36  $
*
****************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h" 
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "subevent.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtob.h"
#include "stadtcl.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"
#include "sttimers.h"

#ifdef TRACE_OUTPUT
extern FILE * test_results_file_handle;
#endif


/****************************************************************************
 *
 * Function Name: StorePageData - Retrieval and storage of page data 
 *
 * Description: The page segment is copied to the segment storage buffer. 
 *              Page header data is extracted from the segment using the page
 *              header parsing function. 
 *              For each region within the segment, the region data is
 *              extracted using the region-in-page parsing function and then
 *              written to an instance of PG ADT.
 *
 * inputs: pointer to segment
 *         segment length
 *
 * outputs: function status
 *
 * data stores used: instances of PG ADT
 *                   segment storage buffer.
 *
 * Returns: OK or the return from STSetTimers.
 *
 ***************************************************************************/

STATUS StorePageData(PTS_VALUE PTStimeout)
{
    STATUS    status;
    PG_HEADER pg_header;
    PG_REGION pg_region;
    USHORT pg_rg_index = 0;
    USHORT saved_rg_index = 0;
    HNDRG rg_hnd = 0;

    #ifdef TRACE_OUTPUT
    fprintf(test_results_file_handle,"StorePageData\n");
    #endif

    /* decode and store the Page Header */
    status = ParsePageHeader(&pg_header);

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StorePageData", "status: 0x%x", status));

    if( status == EST_NOT_NEW_PAGE ) 
    {
       /* We can still update the timeout timer */
       STSetPageTimeoutTimer(pg_header.page_time_out);
    }

    if ( status == OK )
    {
        /* set timers regardless of status so that the page will timeout */
        status = STSetTimers(PTStimeout);

        if(status != PTS_ALREADY_EXPIRED)
        {
#ifdef OLD_SEGMENTS
            if ( pg_header.page_erase_flag == TRUE )
#else
            if ( pg_header.page_state == PGS_ACQUISITION ) 
            {
                /* ParsePageHeader has already confirmed that we */
                /* need to set our whole region set with this */
                pg_header.page_state = PGS_MODE_CHANGE;
            }
            /* if page state flag set to mode change */
            /* then clear memory and regions */
            if ( pg_header.page_state == PGS_MODE_CHANGE )
#endif
            {
                /*********************************************************/
                /* get the area_tag for all regions currently on display */
                /* and place them in the obsolete region list            */
                /*********************************************************/

                PGSetObsoleteRegions();





                /******************************************************/
                /* clear out all ADT's                                */
                /******************************************************/

                /* remove the page ADT. */
                PGDestroyAll();  

                /* initialise the global page pointer */

                /* remove the region ADT. */
                RGDestroyAll();

                /* initialise the global region pointers */

                /* remove the clut ADT. */
                status = CLDestroyAll();

                /* initialise the global CLUT pointers */

                /**********************************************/
                /* now create the page entry for the new page */
                /**********************************************/

                status = PGCreatePage(&pg_header);

                if ( status == OK )
                {
                    /* decode and store the page-region data */
                    while ((status = ParsePageRegion(&pg_region)) == OK)
                    {
#ifdef OLD_SEGMENTS
                        PGAddRegion(&pg_region, pg_header.page_erase_flag,&pg_rg_index);
#else
                        PGAddRegion(&pg_region, pg_header.page_state,&pg_rg_index);
#endif
                    }
                }
            }
            else /* page in normal mode */
            {
                /* is this an update to an existing page or a new page */
                if (PGPageExists() == TRUE)
                {
                    status = PGSetHeader(&pg_header);
                }
                else
                {
                    /* If we receive page update as first page on service change
					   we should ignore those pages */
                    status = EST_PG_NOT_CREATED;
                }

                if ( status == OK )
                {
                    PGSaveDisplayedRGs();

                    /* decode and store the page-region data */
                    while((status = ParsePageRegion(&pg_region))== OK)
                    {
#ifdef OLD_SEGMENTS
                        status = PGAddRegion(&pg_region, pg_header.page_erase_flag,&pg_rg_index);
#else
                        status = PGAddRegion(&pg_region,pg_header.page_state,&pg_rg_index);
#endif
                        if(status == OK)
                        {
                            status = PGSetRegionAreaTag(pg_region.region_id,pg_rg_index,&saved_rg_index);
                            if(status == OK)
                            {
                                PGRemoveRGFromSavedRGList(saved_rg_index);
                            }

                            /*Updating the region index in the pg_region while storing page segment,
                              as the RCS for these regions may not be transmitted in the page coming
                              in normal mode*/
                            status = RGGetRegionHandle(pg_region.region_id,&rg_hnd);
                            if (status == OK)
                            {
                                PGSetRegionHandle(pg_region.region_id,rg_hnd);
                            }
                        }
                    }
                }
                /* Clear number of object segments for page */
                OBClearList();
            }
        } /* End of "status != PTS_ALREADY_EXPIRED" */
    }
    return status;
}
 
/* *********************************************************************** */
