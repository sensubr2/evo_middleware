/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Purpose: Manage CA related information regarding PPV events.
  ===========================================================================
  VSS data:
  $Workfile: ppvman.h $    $Revision: 10 $    Last change:    $Author: Dtoubian $    $Date: 4/04/04 9:53a $
  $History: ppvman.h $
 * 
 * *****************  Version 10  *****************
 * User: Dtoubian     Date: 4/04/04    Time: 9:53a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/PSC/Inc
 * 
 * *****************  Version 9  *****************
 * User: Dtoubian     Date: 3/30/04    Time: 6:27p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/PSC/Inc
 * 
 * *****************  Version 8  *****************
 * User: Snovogro     Date: 18/03/04   Time: 15:44
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/PSC/Inc
 * removed create db client and cursor functions
 *
 * *****************  Version 7  *****************
 * User: Dkharito     Date: 2/04/04    Time: 8:09p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/PSC/Inc
 *
 * *****************  Version 6  *****************
 * User: Sarmon       Date: 9/15/03    Time: 5:09p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase4/XTVSer/PSCSer/PSC/Inc
 *
 * *****************  Version 4  *****************
 * User: Dkharito     Date: 5/05/03    Time: 9:05p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/PSCSer/PSC/Inc
 *
 * *****************  Version 3  *****************
 * User: Rnimrod      Date: 3/01/03    Time: 11:33p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/PSC/Inc

\*****************************************************************************/


#ifndef PPVMAN_H_
#define PPVMAN_H_


/******************************************************************************\
  Include files
\******************************************************************************/


/******************************************************************************\
  Definitions
\******************************************************************************/

/* module XSTATUS codes */
#define PPVMAN_MODULE  24

#define XSTATUS_NOT_CA_INITIALIZED 140

#define PPVMAN_ERR_NOT_FOUND X_ERR_CREATE(PPVMAN_MODULE, XSTATUS_NO_MATCH, "ppvman: Item doesn't exist in db")
#define PPVMAN_ERR_PARAM_ERROR X_ERR_CREATE(PPVMAN_MODULE, XSTATUS_INVALID_PARAMS, "ppvman: Bad parameters")
#define PPVMAN_ERR_INVALID_HANDLE X_ERR_CREATE(PPVMAN_MODULE, XSTATUS_INVALID_HANDLE, "ppvman: Invalid db handle")
#define PPVMAN_ERR_CANT_SET_PROP X_ERR_CREATE(PPVMAN_MODULE, XSTATUS_CANT_SET_PROP, "ppvman: Can't set property")
#define PPVMAN_ERR_NOT_CA_INITIALIZED X_ERR_CREATE(PPVMAN_MODULE, XSTATUS_NOT_CA_INITIALIZED, "ppvman: Can't set property")


/* properties of ppv event */
typedef enum _e_ppvman_props {
	E_PPVMAN_PROP_CA_SERV_DATA, /* CA record handle */
	E_PPVMAN_PROP_CA_SERV_DATA_LENGTH, /* CA record handle length */
	E_PPVMAN_PROP_EXPIRATION_TIME,   /* Event expiration time */
	E_PPVMAN_PROP_IS_VIEWED,       /* Whether event was viewed */
	E_PPVMAN_PROP_NUM_PROGRAMS,   /* number of programs in PSC DB for that event */
	E_PPVMAN_PROP_LAST
} E_PPVMAN_PROP;


/* Handle to ppv manager database */
typedef XULONG PPVMAN_HANDLE;
typedef void    *XPPVMAN_LIST_HANDLE;

#define XPPVLIST_HANDLE_ILLEGAL       ((XPPVMAN_LIST_HANDLE) 0) /*!< @brief illegal catalog handle value */
#define PPVMAN_ILLEGAL_HANDLE ((XULONG)(-1))

typedef XDB_CURSOR *PPV_DB_CURSOR;
typedef XDB_CLIENT *PPV_DB_CLIENT;

typedef XDB_FILTER FILTER_FUNC;
typedef XDB_SORT SORT_FUNC;

/* Id in ppv manger table */
typedef XULONG PPVMAN_ID;

#define PPVMAN_ILLEGAL_ID 0

/* Name of ppv manager db file */
#define PPVMAN_DB_FILE_NAME  "pman.dbf"

#define MSG_PPVMAN_ID info.l[0]

/* Bad expiration date - used for handling cases where entry is not valid. */
#define BAD_EXPIRATION_DATE 1


/*****************************************************************************/
/* PPV services DB definitions */

/* Private (internal) properties - actual properties of DB */
/* GET & DBS schemas have an additional property in DB, therefore they have their own schema */
#if ((defined (XTV_PROJECT_GETSD_PVR)) || (defined (DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT)))        

/* milindam - added for the DBS SD PVR roll forward - 23/06/2009  CQ 455712.
this is same as GET schenma at the moment*/

typedef enum PPVMAN_P_PROP_ {
	E_PPVMAN_P_PROP_ID,                             /* ID of entry in DB */
	E_PPVMAN_P_PROP_SERV_DATA,						/* CA record handle */
	E_PPVMAN_P_PROP_SERV_DATA_LENGTH,				/* Size of CA record handle. */
	E_PPVMAN_P_PROP_EXPIRATION_TIME,				/* Expiration time of event. */
	E_PPVMAN_P_PROP_EVENT_STATUS,					/* Status of event (bitmask) */
	E_PPVMAN_P_PROP_PROGRAM_COUNT,					/* number of PSC programs that point to that entry */
	E_PPVMAN_P_PROP_GMT_CORRECTED_GP,				/* gmt correction of grace period */	
	E_PPVMAN_P_PROP_RESERVED_1,
	E_PPVMAN_P_PROP_RESERVED_2,
	E_PPVMAN_P_PROP_RESERVED_3,
	E_PPVMAN_P_PROP_NULLMAP,						/* Null map - for DB internal use */
	E_PPVMAN_P_PROP_LAST							/* Dummy - indicates last prop. */
} PPVMAN_P_PROP;

#else 	

typedef enum PPVMAN_P_PROP_ {
	E_PPVMAN_P_PROP_ID,                             /* ID of entry in DB */
	E_PPVMAN_P_PROP_SERV_DATA,						/* CA record handle */
	E_PPVMAN_P_PROP_SERV_DATA_LENGTH,				/* Size of CA record handle. */
	E_PPVMAN_P_PROP_EXPIRATION_TIME,				/* Expiration time of event. */
	E_PPVMAN_P_PROP_EVENT_STATUS,					/* Status of event (bitmask) */
	E_PPVMAN_P_PROP_PROGRAM_COUNT,					/* number of PSC programs that point to that entry */
	E_PPVMAN_P_PROP_RESERVED_1,
	E_PPVMAN_P_PROP_RESERVED_2,
	E_PPVMAN_P_PROP_RESERVED_3,
	E_PPVMAN_P_PROP_NULLMAP,						/* Null map - for DB internal use */
	E_PPVMAN_P_PROP_LAST							/* Dummy - indicates last prop. */
} PPVMAN_P_PROP;

#endif /* XTV_PROJECT_GETSD_PVR */	


/******************************************************************************\
  Functions prototypes
\******************************************************************************/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Init( void );
/*
  Description : Initialize the ppv manager module.
  Returns : XSTATUS_OK if ok, other if error
  Parameters : None.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Shut( void ) ;
/*
  Description : Shutdown the ppv manager module
  Returns : XSTATUS_OK if ok, other if error
  Parameters : None.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_AddCaEvent (XPPVMAN_LIST_HANDLE ppvman_list_handle, XCA_HANDLE_TYPE xcaHandle _in_, PPVMAN_HANDLE *ppvManHandle _out_);
/*
  Description : Add CA event to be monitored in case of changes. If event already exists,
 				return the handle of that event and increase counter.
  Returns : 	XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle - The handle for the ppvman list.
  				 xcaHandle - ca handle of new event.
 				ppvManHandle - handle of entry in ppv manager db.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_RemoveCaEvent (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_);
/*
  Description : Notify PPV manager that a program with that handle was deleted.
  Returns : 	XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle - The handle for the ppvman list.
  				 ppvManHandle - handle of entry in ppv manager db.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_AddProgramRef (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_);
/*
  Description : Notify PPV manager to add PSC reference to that entry.
  Returns : 	XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle - The handle for the ppvman list.	
  				 ppvManHandle - handle of entry in ppv manager db.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_RefreshProgramsCounter (void);
/*
  Description : Refresh program counter for all programs (used for synchronization purposes).
  Returns : 	XSTATUS_OK if ok, other if error
  Parameters :	None.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_ReceiveMessage (XMSG *msg _in_);
/*
  Description : Message handler of module.
  Returns : 	XSTATUS_OK if ok, other if error
  Parameters :	msg - message to handle.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Run (void);
/*
  Description : Called at initialization time. Triggers refresh of ppv entries.
  Returns : 	XSTATUS_OK if ok, other if error
  Parameters :	None.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PPVMAN_Display (XPPVMAN_LIST_HANDLE ppvman_list_handle);
/*
  Description : Display content of ppv manager db (used for debug purposes).
  Returns : 	XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle-	The handle for the ppvman list.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_GetPropNumber (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_, E_PPVMAN_PROP propNum _in_, XULONG *propVal _out_);
/*
  Description : Read numeric property from ppv manager database.
  Returns : XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle-	The handle for the ppvman list.	
  				 ppvManHandle - handle of entry in ppv manager db.
				propNum - index of property.
				propVal - value of property.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_SetPropNumber (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_, E_PPVMAN_PROP propNum _in_, XULONG propVal _in_);
/*
  Description : Write numeric property to ppv manager database.
  Returns : XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle	The handle for the ppvman list.
				 ppvManHandle - handle of entry in ppv manager db.
				propNum - index of property.
				propVal - value of property.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_GetPropData (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_, E_PPVMAN_PROP propNum _in_, XDATA *propVal _out_);
/*
  Description : Read data property from ppv manager database.
  Returns : XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle - The handle for the ppvman list.
  				 ppvManHandle - handle of entry in ppv manager db.
				propNum - index of property.
				propVal - value of property.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_SetPropData (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_, E_PPVMAN_PROP propNum _in_, XCDATA *propVal _in_);
/*
  Description : Write data property to ppv manager database.
  Returns : XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle- The handle for the ppvman list.
  				 ppvManHandle - handle of entry in ppv manager db.
				propNum - index of property.
				propVal - value of property.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_GetId (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_, PPVMAN_ID *ppvManId _out_);
/*
  Description : Read id of entry.
  Returns : XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle -The handle for the ppvman list.
  				 ppvManHandle - handle of entry in ppv manager db.
				ppvManId - id of entry.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_FindByCaServiceId (XPPVMAN_LIST_HANDLE ppvman_list_handle, XUCHAR *caServiceId _in_, PPVMAN_HANDLE *ppvManHandle _out_);
/*
  Description : Find entry using ca service id of entry.
  Returns : XSTATUS_OK if ok, other if error
			PPVMAN_ERR_NOT_FOUND if event is not found in DB
  Parameters : ppvman_list_handle	The handle for the ppvman list.
  				 caServiceId - ca service id to search for.
				ppvManHandle - handle of entry in ppv manager db.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_FindById (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_ID ppvManId _in_, PPVMAN_HANDLE *ppvManHandle _out_);
/*
  Description : Find entry using id of entry.
  Returns : XSTATUS_OK if ok, other if error
			PPVMAN_ERR_NOT_FOUND if event is not found in DB
  Parameters : ppvman_list_handle - The handle for the ppvman list.
  				 ppvManId - id to search for.
				ppvManHandle - handle of entry in ppv manager db.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS PPVMAN_FreeHandle (PPVMAN_HANDLE ppvManHandle _in_);
/*
  Description : Free db handle.
  Returns : XSTATUS_OK if ok, other if error
  Parameters : ppvman_list_handle - The handle for the ppvman list.
  				 ppvManHandle - handle of entry in ppv manager db.
\*============================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_IsValid (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle _in_, XBOOL* pIsValid);
/*
  Description: checks whether the given record is valid or not
  Parameters: 
	   ppvman_list_handle - The handle for the ppvman list.
      ppvManHandle : handle in the ppvman DB
      pIsValid : XTRUE if the record is valid, XFALSE in the another case
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_GetInternalHandle (_out_ XPPVMAN_LIST_HANDLE *ppvman_list_handle );
/*
  Description: Get the internal handle
  Parameters: ppvman_list_handle - The handle for the ppvman list.
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_DB_OpenInternal(  _out_ XPPVMAN_LIST_HANDLE *ppvman_list_handle,
									  	 _in_ FILTER_FUNC filter,
									  	 _in_ SORT_FUNC sort,
										  _in_ const XUCHAR *view_name);
/*
  Description: open the new ppvman DB view
  Parameters:
	  ppvman_list_handle - The handle for the new ppvman list.
	  filter & sort - with new filter and sort
	  view_name	- name for the new ppvman list
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_Close (XPPVMAN_LIST_HANDLE ppvman_list_handle);
/*
  Description: close the opened ppvman list view 
  Parameters: ppvman_list_handle - The handle for the ppvman list. 
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_Lock(void);
/*
  Description: Locks the entire ppvman db, preventing other tasks from accessing the ppvman db. 
  Parameters: none
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_UnLock(void);
/*
  Description:Unlocks the entire ppvman db, allowing other tasks to access the ppvman db. 
  Parameters: none
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_GetItem(XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE *ppvManHandle, XULONG indx);
/*
  Description: Retrieves an item at a given index in the ppvman list handle.
  Parameters: ppvman_list_handle - The handle for the ppvman list.
				ppvManHandle - The handle for the item at the given 'index'.
				index - The index of the item in this ppvman list handle.
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PPVMAN_CommitItem (XPPVMAN_LIST_HANDLE ppvman_list_handle, PPVMAN_HANDLE ppvManHandle);
/*
  Description: Commit changes in ppvman db for one program
  Parameters: ppvman_list_handle - The handle for the ppvman list. 
				 ppvManHandle - prog handle for that program
  Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/
PUBFUNC XSTATUS Ppvman_notifyPropertyChanged(XPPVMAN_LIST_HANDLE ppvman_list_handle,PPVMAN_HANDLE prog_handle,PPVMAN_P_PROP prop_num,XBOOL notify_clients);
#endif  /* PPVMAN_H_ */




