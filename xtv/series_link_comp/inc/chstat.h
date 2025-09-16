

#ifndef CHSTAT_H
#define CHSTAT_H

/*handle owner programs when initilizing script (every init)*/
/*===========================================================================*/
XSTATUS CHSTAT_Init (_in_ XCATHANDLE cat_handle );
/*!<
  \Description: Init chstat
  \Parameters: 
      \- cat_handle : catalog handle
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CHSTAT_Run (_in_ XCATHANDLE cat_handle);
/*!<
  \Description: Startchstat action
  \Parameters: 
      \- cat_handle : catalog handles
  \Returns: 
\*===========================================================================*/

/*handle property changes*/
/*===========================================================================*/
XSTATUS CHSTAT_HandleProp (_in_ CDBHANDLE *cdb_handle ,
						   _in_ XCATHANDLE cat_handle,
										 _in_ XPROGHANDLE prog_handle,
										 _in_ XCATALOG_PROP prop_type,
										 _out_ XBOOL	*pIs_del );
/*!<
  \Description: handle program property change
  \Parameters: 
      \- cdb_handle : crid db handle
      \- cat_handle : catalog handle
      \- prog_handle : program handle for changed program
      \- prop_type : property which has changed
      \- pIs_del : was program deleted
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS CHSTAT_HandleStartRecord (	_in_ CDBHANDLE *cdb_handle,
									_in_ XCATHANDLE cat_handle  ,
									_in_ XPROGHANDLE prog_handle ,
									_out_ XBOOL *pIs_del);
/*!<
  \Description: handle program status when recording starts
  \Parameters: 
      \- cdb_handle : crid db handle
      \- cat_handle : catalog handle
      \- prog_handle : program handle 
      \- pIs_del : was program deleted
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS CHSTAT_HandleStopRecord (	_in_ CDBHANDLE *cdb_handle,
									_in_ XCATHANDLE cat_handle  ,
									_in_ XPROGHANDLE prog_handle ,
									_out_ XBOOL *pIs_del);
/*!<
  \Description: handle program status when recording stops
  \Parameters: 
      \- cdb_handle : crid db handle
      \- cat_handle : catalog handle
      \- prog_handle : program handle 
      \- pIs_del : was program deleted
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS CHSTAT_HandleFailed (	_in_ CDBHANDLE *cdb_handle,
									_in_ XCATHANDLE cat_handle  ,
									_in_ XPROGHANDLE prog_handle ,
									_out_ XBOOL *pIs_del);
/*!<
  \Description: handle program status when recording fails
  \Parameters: 
      \- cdb_handle : crid db handle
      \- cat_handle : catalog handle
      \- prog_handle : program handle 
      \- pIs_del : was program deleted
  \Returns: 
\*===========================================================================*/


#endif
