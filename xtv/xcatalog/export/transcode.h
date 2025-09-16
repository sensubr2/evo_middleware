/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: CATALOG package functions (for PSC use only)

  ===========================================================================
  VSS file:    $Workfile: CTLG.h $    $Revision: 96 $
  VSS last change:    $Author: Snovogro $    $Date: 1/09/04 20:05 $    $Modtime: 1/09/04 19:50 $

\*****************************************************************************/

#ifndef TRANSCODE_P_H
#define TRANSCODE_P_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtv1_037.h"
#include "xtvser_common.h" /* For XMSG */
#include "ctlg_transcode.h"
#include "transcode_db.h"

typedef XUSHORT TRANSCODEPROGHANDLE;

typedef void* TRANSCODEHANDLE;

/** @brief catalog program ID */
typedef XULONG      TRANSCODE_PROGRAM_ID;

typedef int TRANSCODE_SORT_FUNC_TYPE;

typedef int TRANSCODE_FILTER_FUNC_TYPE;


#define XTRANSCODEHANDLE_ILLEGAL       ((TRANSCODEHANDLE) 0)

#define E_TRANSCODE_NO_SUCH_HANDLE    (E_CATALOG_NO_SUCH_HANDLE) /*!< @To be moved to right place with proper value */

#define TRANSCODE_MAX_NAME_SIZE XCATALOG_MAX_HANDLE_DESC_NAME

#define MAX_OPEN_TRANSCODEVIEWS MAX_TRANSCODE_INDEXES

#define E_TRANSCODE_NULL_POINTER  E_CATALOG_NULL_POINTER



PUBFUNC XSTATUS XTRANSCODE_Init(void);

PUBFUNC XSTATUS XTRANSCODE_Term(void);


PUBFUNC XSTATUS TRANSCODE_Prepare (void);


PUBFUNC XSTATUS XTRANSCODE_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode,
								   _in_ XSYSTEM_MODE_ACTION action,
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb,
								   _in_ XULONG tag);


PUBFUNC XSTATUS TRANSCODE_Run(void);
PUBFUNC XSTATUS TRANSCODE_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag);


PUBFUNC XSTATUS TRANSCODE_Lock (void);

PUBFUNC XSTATUS TRANSCODE_UnLock(void);
PUBFUNC XSTATUS TRANSCODE_GetPropNumber(TRANSCODEHANDLE Trans_handle,
									   TRANSCODEPROGHANDLE prog_handle,
									   TRANSCODE_PROP prop_num,
									   XULONG *val);
PUBFUNC XSTATUS TRANSCODE_GetPropXI64 (
									  _in_ TRANSCODEHANDLE Trans_handle,
									  _in_ TRANSCODEPROGHANDLE prog_handle,
									  _in_ TRANSCODE_PROP prop_num,
									  _out_ XI64 *pVal		/* \XRPC OUT */);

PUBFUNC XSTATUS TRANSCODE_GetPropBool(TRANSCODEHANDLE Trans_handle,
									 TRANSCODEPROGHANDLE prog_handle,
									 TRANSCODE_PROP prop_num,
									 XBOOL *val);
PUBFUNC XSTATUS TRANSCODE_GetPropLong(
									 _in_  TRANSCODEHANDLE		Trans_handle,
									 _in_  TRANSCODEPROGHANDLE		prog_handle,
									 _in_  TRANSCODE_PROP	prop_num,
									 _out_ XULONG			*pVal /* \XRPC OUT */ );
PUBFUNC XSTATUS TRANSCODE_GetPropShort(
									  _in_  TRANSCODEHANDLE     Trans_handle,
									  _in_  TRANSCODEPROGHANDLE prog_handle,
									  _in_  TRANSCODE_PROP prop_num,
									  _out_ XUSHORT         *pVal /* \XRPC OUT */ );
PUBFUNC XSTATUS TRANSCODE_GetPropChar(
									 _in_  TRANSCODEHANDLE     Trans_handle,
									 _in_  TRANSCODEPROGHANDLE prog_handle,
									 _in_  TRANSCODE_PROP prop_num,
									 _out_ XUCHAR         *pVal /* \XRPC OUT */ );

PUBFUNC XSTATUS TRANSCODE_SetPropData(_in_ TRANSCODEHANDLE     Trans_handle,
                                    _in_ TRANSCODEPROGHANDLE prog_handle,
                                    _in_ TRANSCODE_PROP     prop_num,
                                    _in_ XCDATA         *pData);

PUBFUNC XSTATUS TRANSCODE_SetPropString(_in_ TRANSCODEHANDLE     Trans_handle,
                                        _in_ TRANSCODEPROGHANDLE prog_handle,
                                        _in_ TRANSCODE_PROP     prop_num,
                                        _in_ XUCHAR         *str);
PUBFUNC XSTATUS TRANSCODE_SetPropXI64(
									 _in_ TRANSCODEHANDLE	Trans_handle,
									 _in_ TRANSCODEPROGHANDLE	prog_handle,
									 _in_ TRANSCODE_PROP prop_num,
									 _in_ XI64*	pVal	 /* \XRPC IN */);
PUBFUNC XSTATUS TRANSCODE_SetPropLong(
                                     _in_ TRANSCODEHANDLE     Trans_handle,
                                      _in_ TRANSCODEPROGHANDLE prog_handle,
                                    _in_ TRANSCODE_PROP     prop_num,
                                     _in_ XULONG         val);

PUBFUNC XSTATUS TRANSCODE_SetPropShort(
									  _in_ TRANSCODEHANDLE     Trans_handle,
									  _in_ TRANSCODEPROGHANDLE prog_handle,
									  _in_ TRANSCODE_PROP prop_num,
									  _in_ XUSHORT         val);

PUBFUNC XSTATUS TRANSCODE_SetPropChar(
									 _in_ TRANSCODEHANDLE     Trans_handle,
									 _in_ TRANSCODEPROGHANDLE  prog_handle,
									 _in_ TRANSCODE_PROP prop_num,
									 _in_ XUCHAR         val);


/*********************View related function prototypes *******************************************/
PUBFUNC XSTATUS TRANSCODE_Open ( _in_out_ TRANSCODEHANDLE *pTrans_handle,

                                _in_ const XUCHAR *Trans_name);

PUBFUNC XSTATUS TRANSCODEOpenInternal ( TRANSCODEHANDLE *Trans_handle _out_,
									  	filterFUNC filter _in_,
									  	sortFUNC sort _in_,
										const XUCHAR *cat_name _in_);

PUBFUNC XSTATUS TRANSCODE_GetSortByType(TRANSCODE_SORT_FUNC_TYPE sort_type,
									  sortFUNC *sort);

PUBFUNC XSTATUS TRANSCODE_GetNumItems (TRANSCODEHANDLE Trans_handle _in_,
                                      XULONG *num _out_);

PUBFUNC XSTATUS TRANSCODE_Close (TRANSCODEHANDLE Trans_handle);
PUBFUNC XSTATUS TRANSCODE_VIEW_Init(void);
PUBFUNC XSTATUS TRANSCODE_FilterSortType(TRANSCODEHANDLE Trans_handle,
                                        XFILTER_FUNC_TYPE filter_type,
                                        XSORT_FUNC_TYPE sort_type);
PUBFUNC XSTATUS TRANSCODE_SetFilterData ( _in_ TRANSCODEHANDLE Trans_handle,
                                         _in_ XULONG data);

PUBFUNC XSTATUS TRANSCODE_GetFilterData ( _in_  TRANSCODEHANDLE  Trans_handle,
                                        _out_ XULONG *pData );
PUBFUNC XSTATUS TRANSCODE_FilterSort (TRANSCODEHANDLE Trans_handle,
									 filterFUNC filter,
                                     sortFUNC sort);
PUBFUNC XSTATUS TRANSCODE_GetFilterSort (TRANSCODEHANDLE Trans_handle,
									   filterFUNC *filter,
									   sortFUNC *sort);

PUBFUNC XSTATUS TRANSCODE_CommitItem (TRANSCODEHANDLE Trans_handle,
                                    TRANSCODEPROGHANDLE prog_handle);
PUBFUNC XSTATUS TRANSCODE_GetProgramId (TRANSCODEHANDLE cat_handle,
                                       TRANSCODEPROGHANDLE prog_handle,
                                       TRANSCODE_PROGRAM_ID *prog_id);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS TRANSCODE_AddEx(_in_  TRANSCODEHANDLE  Trans_handle,
                                _in_ XCATALOG_TRANSCODE_EVENT_PROPERTIES trans_event_prop,
                                _out_ TRANSCODEPROGHANDLE *prog_handle);
#endif

PUBFUNC	XSTATUS TRANSCODE_Add(_in_  TRANSCODEHANDLE  Trans_handle,
                              _in_ XULONG source_progid,
							  _in_ XULONG transcode_profile_id ,
							  _out_ TRANSCODEPROGHANDLE *prog_handle);

PUBFUNC XSTATUS TRANSCODE_Delete(_in_  TRANSCODEHANDLE  Trans_handle,
                                _in_ TRANSCODEPROGHANDLE prog_handle);

PUBFUNC XSTATUS TRANSCODE_GetPropData(TRANSCODEHANDLE Trans_handle,
									 TRANSCODEPROGHANDLE prog_handle,
									 TRANSCODE_PROP prop_num,
									 XDATA *data);

PUBFUNC XSTATUS TRANSCODE_GetPropString(TRANSCODEHANDLE Trans_handle,
									   TRANSCODEPROGHANDLE prog_handle,
									   TRANSCODE_PROP prop_num,
									   XUCHAR *str);
PUBFUNC XSTATUS TRANSCODE_SetPropNumber(
                                     _in_ TRANSCODEHANDLE     Trans_handle,
                                     _in_ TRANSCODEPROGHANDLE prog_handle,
                                     _in_ TRANSCODE_PROP     prop_num,
                                     _in_ XULONG         val);

PUBFUNC XSTATUS TRANSCODE_SetPropBool(_in_ TRANSCODEHANDLE     Trans_handle,
									 _in_ TRANSCODEPROGHANDLE prog_handle,
									 _in_ TRANSCODE_PROP     prop_num,
									 _in_ XBOOL         val);
PUBFUNC XSTATUS TRANSCODE_CursorAdd(_in_ TRANSCODEHANDLE *Trans_handle);

PUBFUNC XSTATUS TRANSCODE_GetPropertyInfo (_in_ TRANSCODEHANDLE Trans_handle,
                                          _in_ TRANSCODE_PROP prop_num,
                                          _out_ XUSHORT *prop_size,
                                          _out_ XPROP_TYPE *prop_type);

PUBFUNC XSTATUS TRANSCODE_IsPropInitialized(TRANSCODEHANDLE Trans_handle,
										    TRANSCODEPROGHANDLE prog_handle,
										    TRANSCODE_PROP prop_num,
										    XBOOL *val);

PUBFUNC XSTATUS TRANSCODE_GetEventSize (TRANSCODEHANDLE cat_handle,
										TRANSCODEPROGHANDLE prog_handle,
										XULONG *size);

PUBFUNC XSTATUS TRANSCODE_GetSortByType(TRANSCODE_SORT_FUNC_TYPE sort_type,
									  sortFUNC *sort);

PUBFUNC XSTATUS TRANSCODE_GetFilterByType(TRANSCODE_FILTER_FUNC_TYPE filter_type,
										filterFUNC *filter);


PUBFUNC XSTATUS TRANSCODE_GetTypeByFilter(filterFUNC filter_func,
                                        TRANSCODE_FILTER_FUNC_TYPE* filter_type);


PUBFUNC XSTATUS TRANSCODE_GetTypeBySort(sortFUNC sort_func,
                                        TRANSCODE_SORT_FUNC_TYPE* sort_type);

PUBFUNC XSTATUS TRANSCODE_GetItem (TRANSCODEHANDLE Trans_handle,
                                  	TRANSCODEPROGHANDLE* prog_handle,
                                    XULONG item_index);
PUBFUNC XSTATUS TRANSCODE_Display_Info(TRANSCODEHANDLE Trans_handle,
                                       TRANSCODEPROGHANDLE prog_handle);



PUBFUNC XSTATUS  TRANSCODE_Display (void);

PUBFUNC XSTATUS TRANSCODE_CheckIfMaxBookingsPerRecordReached(_in_  TRANSCODEHANDLE  Trans_handle,
                                                            _in_ XPROGHANDLE srcPrgHandle);

PUBFUNC	XSTATUS TRANSCODE_CheckDuplicateBooking(_in_  TRANSCODEHANDLE  Trans_handle,
                                                _in_ XPROGHANDLE srcPrgHandle,
									            _in_ XULONG transcode_profile_id ,
									            _in_ XUCHAR *audio_lang,
									            _in_ XUCHAR *subt_lang,
									            XPROGHANDLE *prog_handle);
PUBFUNC XSTATUS TRANSCODE_CloseClientCatalogs(XCLIENT_ID clientID _in_);

PUBFUNC XSTATUS TRANSCODE_ContinueDeletion(_in_ TRANSCODEHANDLE  Trans_handle,
							                _in_ XPROGHANDLE prog_handle);
PUBFUNC XSTATUS TRANSCODE_DeleteAllItems( _in_ XCATHANDLE     cat_handle,
                                           _in_ XPROGHANDLE prog_handle);

PUBFUNC XSTATUS TRANSCODE_DeletionInProcess( _in_ XCATHANDLE     cat_handle,
                                             _in_ XPROGHANDLE src_prog_handle,
                                             _out_ XBOOL *in_progress);

PUBFUNC XSTATUS  Transcode_CleanupInitializedProps(void);

#endif
