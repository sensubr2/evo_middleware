#ifndef SERBOOK_H
#define SERBOOK_H

#define E_SER_NO_PROGRAM								XSTATUS_NO_MATCH	/*no such program*/
#define E_SER_NOT_READY_YET								127					/*series isn't ready yet*/
#define E_SER_EVENT_TIME_FOR_THIS_ACTION_HAS_PASSED		128					/*event is too old to preform this function*/
#define E_SER_NO_MORE_CLIENTS							129					/*no more db handles can be created*/
#define E_SER_BAD_SER_TYPE                              130

typedef enum {
    E_SER_TYPE_REGULAR = 0,
    E_SER_TYPE_TRACKING
} E_SER_TYPE;

typedef enum {
	E_SER_BIT_ACTIVE=0,
	E_SER_BIT_RECORD,
	E_SER_BIT_REMINDER,
	E_SER_BIT_KEEP,
    E_SER_BIT_PARENTAL_LOCK,
    E_SER_BIT_PARENT_EVENT_VALID
} E_SER_BIT;


/*must delete !!!!!*/
#define E_XCATALOG_PROP_STRATEGY_TRACK E_XCATALOG_PROP_STRATEGY_LINK


/*===========================================================================*/
PKGFUNC XBOOL SERIES_IsInactiveEvent (_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle);
/*!<
  \Description: is an event defined as inactive event
  NOTE:currentlly means not record/reminder
  \Parameters:
	\cat_handle-catalog handle
	\program handle-program handle
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERIES_HandleDeleted (_in_ XNOTIFY_PAYLOAD *payload);
/*!<
  \Description: handle event before deleting it-if needed activate series.
  \Parameters: 
      \- payload : the notify callback payload
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_SetPsc (_in_ XCATHANDLE cat_handle,
					  _in_ XPROGHANDLE prog_handle,
					  _in_ XSERIES_NUM ser_id _in_);
/*!<
  \Description: set series id in PSC
  \Parameters: 
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- _ser_id : series id
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_GetPsc (_in_ XCATHANDLE cat_handle,
						_in_ XPROGHANDLE prog_handle,
						_out_ XSERIES_NUM *pSer_id );
/*!<
  \Description: get series id from PSC
  \Parameters: 
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- pSer_id : series id
  \Returns: 
\*===========================================================================*/


/*--------------------------------
is event an inactive event -
set seroies ID
-------------------------------*/
XSTATUS SERIES_SetSeriesID (CDBHANDLE *cdb_handle _in_,
						XCRID_ID *ser_id);
/*------------------------------
get seroies ID
-------------------------------*/
XSTATUS SERIES_GetSeriesID (CDBHANDLE *cdb_handle _in_,
						XCRID_ID *ser_id);
/*------------------------------
set seroies type
-------------------------------*/
XSTATUS SERIES_GetSeriesType (CDBHANDLE *cdb_handle _in_,
                            E_SER_TYPE *ser_type);
/*------------------------------
set seroies type
-------------------------------*/
XSTATUS SERIES_SetSeriesType (CDBHANDLE *cdb_handle _in_,
                            E_SER_TYPE ser_type);
/*------------------------------
get Series parent channel key
-------------------------------*/
XSTATUS SERIES_GetSeriesParentChannelKey (CDBHANDLE *cdb_handle _in_,
                            XUSHORT *ser_parent_channel_key);


/*===========================================================================*/
XSTATUS SERIES_SetBit (	_in_ CDBHANDLE *cdb_handle ,
						_in_ E_SER_BIT bit_num ,
						_in_ XBOOL value  );
/*!<
  \Description: set bit (bit_num) to on/off
  \Parameters: 
      \- cdb_handle : series db
      \- bit_num : bit number
      \- value : value of bit
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_IsBit (	_in_ CDBHANDLE *cdb_handle ,
						_in_ E_SER_BIT bit_num ,
						_out_ XBOOL *pValue  );
/*!<
  \Description: is bit (bit_num) is on
  \Parameters: 
      \- cdb_handle : series db
      \- bit_num : bit number
      \- pValue : value of bit
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_Init (void);
/*!<
  \Description: Init Series
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
XSTATUS SERIES_Term (void);
/*!<
\Description: set series status to NOT AVAILABLE
\Parameters: 
\Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERIES_Run (_in_ XCLIENT_ID client_ID ,_in_ XCATHANDLE cat_handle );
/*!<
  \Description: Run (stage 2 of init) of series
  \Parameters: 
      \- client_ID : client id
      \- cat_handle:catalog handle to use 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_HandleStartRecord ( 		 _in_ CDBHANDLE *cdb_handle,
										_in_ XCATHANDLE cat_handle ,
										 _in_ XPROGHANDLE prog_handle,
										 _out_ XBOOL *is_del );
/*!<
  \Description: handle program status when record starts
  \Parameters: 
      \- cdb_handle : series db handle
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- is_del : is program was deleted
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERIES_HandleStopRecord ( 		 _in_ CDBHANDLE *cdb_handle,
										_in_ XCATHANDLE cat_handle ,
										 _in_ XPROGHANDLE prog_handle,
										 _out_ XBOOL *is_del );
/*!<
  \Description: handle program status when record stops
  \Parameters: 
      \- cdb_handle : series db handle
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- is_del : is program was deleted
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_HandleFailed ( 			_in_ CDBHANDLE *cdb_handle,
										_in_ XCATHANDLE cat_handle ,
										 _in_ XPROGHANDLE prog_handle ,
										 _out_ XBOOL *is_del );
/*!<
  \Description: handle the case of series event failed to record
  \Parameters: 
      \- cdb_handle : series db handle
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- is_del : was program deleted
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERIES_SetFlagInPSC (_in_ XCATHANDLE cat_handle,
							 _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: set series flags in psc
  \Parameters: 
	\cat_handle-catalog handle
	\prog_handle-program handle
  \Returns: 
\*===========================================================================*/
										 
/*===========================================================================*/
XSTATUS SERIES_DisplayInternal (_in_ CDBHANDLE *cdb_handle);
/*!<
  \Description: display by view
  \Parameters: 
      \- cdb_handle :db view 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_DeletePreviousTrackedEvents (_in_ XCATHANDLE cat_handle  ,
                                            _in_ XLOCATOR* resolved_locator  ,
                                            _in_ XSERIES_NUM resolved_track_id );

/*!<
  \Description: delete all future events of a specific series
  which are different from the locator
  \Parameters: 
      \- cat_handle : catalog view
      \- resolved_locator : locator to compare too
      \- resolved_track_id : tracked series
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XSTATUS SERIES_FromCrid (_in_ XCRID_ID crid , _in_ XCRID_TYPE crid_type ,
                         _out_ XSERIES_NUM *pSer_id ,_out_ E_SER_TYPE *pSer_type );
/*!<
  \Description: convert crid to series EPG format
  \Parameters: 
      \- crid : crid
	  \-cridType-type of crid
      \- pSer_id : series identifier
	  \-pSer_type-series type
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SERIES_ToCrid (_in_ XSERIES_NUM ser_id ,_in_ E_SER_TYPE ser_type _in_,
					   _out_ XCRID_ID * pCrid, _out_ XCRID_TYPE* pCrid_type );
/*!<
  \Description: convert series to crid format
  \Parameters: 
      \- ser_id : series identifier
	  \-ser_type-series type
      \- pCrid : crid
	  \-pCrid_type-crid type
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
/*NA@NDS added 27/10/2008 for Foxtel CR38*/
PKGFUNC XSTATUS SERIES_SetSeriesEndGuardTimeExt (CDBHANDLE *cdb_handle _in_,	/*db handle*/
                                              XULONG end_guard_time_ext _out_);
/*!<
  \Description: Set the guard time in the series
  \Parameters: 
      \- cdb_handle : Crid db handle
	  \-end_guard_time_ext : the guard time extension
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS SERIES_GetSeriesEndGuardTimeExt (CDBHANDLE *cdb_handle _in_,	/*db handle*/
                                              XULONG *end_guard_time_ext _out_);
/*!<
  \Description: Set the guard time from the series
  \Parameters: 
      \- cdb_handle : Crid db handle
	  \-end_guard_time_ext : the guard time extension
  \Returns: 
\*===========================================================================*/
/*End of adding*/

#endif
