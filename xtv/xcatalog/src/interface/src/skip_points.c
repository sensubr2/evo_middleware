/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog Skip Points module
							Implementation of catalog skip points functions.

  ===========================================================================
  VSS file:    $Workfile: skip_points.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 16/09/07 12:14 $    $Modtime: 16/09/07 12:14 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "xutils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNum(XCATHANDLE cat_handle,
                                 XPROGHANDLE prog_handle,
                                 XULONG *num)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetNum)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)", cat_handle, prog_handle);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Num(cat_handle, prog_handle, (XLONG *)num);

        XDEBUG_HIGH_REPORT_3(0u,"%x,%d num%d\n", cat_handle, prog_handle, *num);
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XULONG*:%d)", stat, *num);
    
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGet(XCATHANDLE cat_handle,
                              XPROGHANDLE prog_handle,
                              XULONG item_index,
                              XDURATION *duration)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGet)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XULONG:%d)", cat_handle, prog_handle, item_index);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Get(cat_handle, prog_handle, item_index, duration);
        XDEBUG_HIGH_REPORT_4(0u,"%x,%d index:%d,duration:%d\n", cat_handle,
			prog_handle, item_index, *duration);
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XDURATION*:%d)", stat, *duration);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointRemove(XCATHANDLE cat_handle,
                                 XPROGHANDLE prog_handle,
                                 XULONG item_index)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointRemove)

#ifdef PSC_DEBUG_ON
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /*FOR QC*/
#endif
    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XULONG:%d)", cat_handle, prog_handle, item_index);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Remove(cat_handle, prog_handle, item_index);
        XDEBUG_HIGH_REPORT_3(0u,":%x,%d index:%d\n", cat_handle, prog_handle, item_index);
    }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    if (stat == X_OK)     /*FOR QC*/
        XCATALOG_GetProgramId (cat_handle,
			prog_handle, &prog_id);
#endif

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_HIGH_REPORT_2(0u,"QC:Skip Point removed from event:chandle:%x,pid:%xstatus:0x%x\n",
		cat_handle, stat);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointAdd (XCATHANDLE cat_handle _in_ ,
                               XPROGHANDLE prog_handle _in_ ,
                               XDURATION current)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointAdd)

#ifdef PSC_DEBUG_ON
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /*FOR QC*/
#endif
    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XDURATION:%d)", cat_handle, prog_handle, current);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Add (cat_handle, prog_handle, current);
        XDEBUG_HIGH_REPORT_3(0u,"%x,%d duration:%d\n", cat_handle, prog_handle, current);
    }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    /*FOR QC*/
    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle,
			prog_handle, &prog_id);
#endif

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_HIGH_REPORT_2(0u,"QC:Skip Point added to event:chandle:%x,pid:%xstatus:0x%x",
		cat_handle, stat);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNext(XCATHANDLE cat_handle _in_ ,
                                  XPROGHANDLE prog_handle _in_ ,
                                  XDURATION current _in_ ,
                                  XDURATION *offset _out_ ,
                                  XLONG *point_index _out_ )
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetNext)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XDURATION:%d)", cat_handle, prog_handle, current);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Get_Next (cat_handle, prog_handle, current,
			(XULONG *)offset, point_index);
        XDEBUG_HIGH_REPORT_4(0u,"%x,%d current:%d,next:%d\n",
			cat_handle, prog_handle, current, *offset);
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_3(0u, "(XSTATUS:%d, XDURATION*:%d, XLONG*:%d)", stat, *offset, *point_index);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetPrevious(XCATHANDLE cat_handle _in_ ,
                                     XPROGHANDLE prog_handle _in_ ,
                                     XDURATION current,
                                     XDURATION *offset _out_,
                                     XLONG *point_index _out_ )
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetPrevious)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XDURATION:%d)", cat_handle, prog_handle, current);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Skip_Point_Get_Previous (cat_handle, prog_handle,
			current, (XULONG *)offset, point_index);
        XDEBUG_HIGH_REPORT_4(0u,"%x,%d current:%d,prev:%d\n", cat_handle,
			prog_handle, current, *offset);
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_3(0u, "(XSTATUS:%d, XDURATION*:%d, XLONG*:%d)", stat, *offset, *point_index);

    return CATALOG_DEBUG_RETURN (stat);
}

/* EOF */

