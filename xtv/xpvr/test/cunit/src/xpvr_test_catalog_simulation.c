/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xdebug_ng.h" 
#include <stdlib.h>

//#include "catalog_common.h"
//#include "Ctlg_debug.h"
#include "sqlite3.h"
//#include "xporting.h"
#include "sqlite_xcatalog_sim_test_support.h"



/* project include files */
#include "xdebug_ng.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XCATHANDLE pvr_cat_handle = XCATHANDLE_ILLEGAL;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void PVR_TESTS_CAT_SetHandle( XCATHANDLE cat_handle _in_)
{
	pvr_cat_handle = cat_handle ;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle _out_)
{
	*cat_handle = pvr_cat_handle;
	return XSTATUS_OK;
}

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT	
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetTranscodeHandle (XCATHANDLE *cat_handle _out_)
{
	*cat_handle = pvr_cat_handle;
	return XSTATUS_OK;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_OpenInternal ( XCATHANDLE *cat_handle _out_,
									  	filterFUNC filter _in_,
									  	sortFUNC sort _in_,
										const XUCHAR *cat_name _in_)
{
	*cat_handle = pvr_cat_handle ;
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecording(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{
	XDEBUG_DEFINE_FUNC(EVENT_IsRecording)

    XEVENT_STATUS event_status;	/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_RECORDING:
            ret = XTRUE;
            break;
        case E_XEVENT_STAT_PARTIAL_RECORDING:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecorded(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{
	XDEBUG_DEFINE_FUNC(EVENT_IsRecorded)

    XEVENT_STATUS event_status;	/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_RECORDED:
            ret = XTRUE;
            break;
        case E_XEVENT_STAT_PARTIAL_RECORDED:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);


    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InRecordedState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{
	XDEBUG_DEFINE_FUNC(EVENT_InRecordedState)

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_REC_RECORDED) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}


/*===========================================================================*/
PUBFUNC XBOOL EVENT_InToRecordState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{
	XDEBUG_DEFINE_FUNC(EVENT_InToRecordState)

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_REC_TO_RECORD) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}



PUBFUNC XBOOL EVENT_InActualRecordingState (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_){
	return 0;
}

PUBFUNC XBOOL EVENT_InPlayingState (XCATHANDLE cat_handle _in_,
									XPROGHANDLE prog_handle _in_){
	return 0;
}

PUBFUNC XBOOL EVENT_InRecordingState (XCATHANDLE cat_handle _in_,
									  XPROGHANDLE prog_handle _in_){
	return 0;
}

PUBFUNC XBOOL EVENT_IsCurrent (XCATHANDLE cat_handle _in_,
							   XPROGHANDLE prog_handle _in_){
	return 0;
}
PUBFUNC XBOOL EVENT_IsFailed    (XCATHANDLE cat_handle _in_,
								 XPROGHANDLE prog_handle _in_){
	return 0;
}

PUBFUNC XBOOL EVENT_IsFuture (XCATHANDLE cat_handle _in_,
							  XPROGHANDLE prog_handle _in_){
	return 0;
}

PUBFUNC XBOOL EVENT_IsPast (XCATHANDLE cat_handle _in_,
							XPROGHANDLE prog_handle _in_){
	return 0;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgramFileName(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XUCHAR *file_name)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetProgramFileName)

    XSTATUS stat = X_OK;

    stat = XCATALOG_GetPropString(cat_handle,
		prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);

    if ((stat == X_OK) && (!strcmp((char *)file_name, ""))) {
        stat = XCATALOG_ERR_FILE_DOESNT_EXIST;
    }
    return stat;
}


 


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
