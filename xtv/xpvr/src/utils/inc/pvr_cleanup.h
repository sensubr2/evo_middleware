/*****************************************************************************
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\File       : pvr_cleanup.h
\Created    : April 8, 2008 
===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $
$History: $
*****************************************************************************/
#ifndef _PVR_CLEAN_UP_H_
#define _PVR_CLEAN_UP_H_

/*****************************************************************************
/ Constants
*****************************************************************************/
extern XUSHORT	noOfCleanupProgHndles;
extern XPROGHANDLE CleanupProgHndle[XCATALOG_MAX_SIZE];


PUBFUNC XSTATUS PvrCleanup_GetIsFgToDelete(     _in_  XCATHANDLE   cat_handle,
										        _in_  XPROGHANDLE  prog_handle,
										        _out_ XBOOL		   *is_fg_to_delete);

#ifdef XTVSER_FEATURE_CLEANUP_INVALID_LOCATOR_ENTRY
PUBFUNC XSTATUS PvrCleanup_DeleteInvalidLocatorItem(_in_ XCATHANDLE cat_handle,
															_in_ XPROGHANDLE prog_handle );	

#endif
PUBFUNC XSTATUS PvrCleanup_DeleteDisappearedRec(_in_ XCATHANDLE    cat_handle,
												_in_ XPROGHANDLE   prog_handle);								

PUBFUNC XSTATUS PvrCleanup_HandleReviewBuffer(  _in_ XCATHANDLE	   cat_handle,
											    _in_ XPROGHANDLE  prog_handle,
											    _in_ XBOOL		  is_rb);

PUBFUNC XSTATUS PvrCleanup_DeleteProg         ( _in_  XCATHANDLE   cat_handle,
									            _in_  XPROGHANDLE  prog_handle,
									            _in_  XBOOL		  is_only_temp,
									            _out_ XBOOL		  *deleted);

PUBFUNC XSTATUS PvrCleanup_SetProgDuration(    _in_ XCATHANDLE	  cat_handle,
										       _in_ XPROGHANDLE	  prog_handle,
										       _in_ XHISTORY_STATE history_state);
PUBFUNC XSTATUS PvrCleanup_SetTimer(void);

PUBFUNC XSTATUS PvrCleanup_ClearTimer(void);

#endif
