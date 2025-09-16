/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: the internal xsignup.h file

  ===========================================================================
  VSS file:    $Workfile: XSIGNUP_P.h $    $Revision: 19 $
  VSS last change:    $Author: Mfriedma $    $Date: 8/17/04 12:34p $    $Modtime: 8/12/04 3:14p $

\*****************************************************************************/


#ifndef _XSIGNUP_P_H_
#define _XSIGNUP_P_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xpush_common.h"
#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "system_common.h"
#include "type.h"
#include "dp_api.h"
#include "apitype.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"

#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef		XDB_FILTER	XSIGNUP_LIST_FILTER_FUNC;
typedef		XDB_SORT	XSIGNUP_LIST_SORT_FUNC;


#ifdef XTVSER_FEATURE_EMD_SUPPORT

/* initialisation the content_element structure*/
#define INIT_DBP_XTV_CONTENT_ELEMENT(content_element,prop_list,size)  memset(&prop_list,0,size*sizeof( DBP_XTV_CONTENT_PROPERTY));\
																content_element.content_property = &prop_list[0];\
																content_element.num_of_properties =0;

/* Add a property PROP_ID to the list of properties to be retrieved */
/* and increments the number of elements in the list */
#define DBP_ADD_PROP_TO_RETRIEVE_LIST(content_element,PROP_ID,OFFSET)\
															content_element.content_property[OFFSET].pvr_property_id = PROP_ID; \
														    OFFSET += 1;




/* These defines are for query construction in xtv */
#define FILL_XTV_QUERY_INT_CONSTRUCTOR(construct,prop_id,value,connector_string,query_operator)\
		construct.prop_list[construct.num_of_properties].property_id = prop_id;\
		construct.prop_list[construct.num_of_properties].connector_type = connector_string;\
		construct.prop_list[construct.num_of_properties].query_op = query_operator;\
		construct.prop_list[construct.num_of_properties].property_value.integer_value=value;\
		construct.num_of_properties++;

#define FILL_XTV_QUERY_STRING_CONSTRUCTOR(construct,prop_id,value,connector_string)\
		construct.prop_list[construct.num_of_properties].property_id = prop_id;\
		construct.prop_list[construct.num_of_properties].connector_type = connector_string;\
		construct.prop_list[construct.num_of_properties].property_value.char_value=value;\
		construct.num_of_properties++;

#define FILL_XTV_QUERY_DATA_CONSTRUCTOR(construct,prop_id,value,connector_string)\
		construct.prop_list[construct.num_of_properties].property_id = prop_id;\
		construct.prop_list[construct.num_of_properties].connector_type = connector_string;\
		construct.prop_list[construct.num_of_properties].property_value.private_value=value;\
		construct.num_of_properties++;

/* Initialises the sqlite query constructor structure */
#define INIT_XTV_QUERY_CONSTRUCTOR(construct,xtv_prop_list,num)  memset(&xtv_prop_list,0,num*sizeof( XTV_PROPERTY));\
															construct.prop_list = &xtv_prop_list[0];\
															construct.num_of_properties =0;

/* Note:This enum and connector_str are closely coupled */
/* Do not change the order in this enum */
/* Contains the sqlite connectors used to create the query string in xtv */
static XUCHAR sqlite_connector[][20]= { "",
	" AND ",
	" OR ",
	" WHERE "};

typedef enum {
	SIGNUP_NONE =0,
	SIGNUP_AND ,
	SIGNUP_OR ,
	SIGNUP_WHERE
} signup_connector;

/* The type of operator to be used in creating the sqlite query */
	/* SIGNUP_EQUAL -query of form "property==value" will be generated */
/* SIGNUP_NOT_EQUAL -query of form "property!=value" will be generated */
/* SIGNUP_AND_VALUE_EQUAL-query of form "property&value = value" will be generated */
/* SIGNUP_AND_VALUE_NOT_EQUAL- query of form "property&value != value" will be generated */
typedef enum _signup_operator{
	SIGNUP_EQUAL =0,               //=
	SIGNUP_NOT_EQUAL ,             //!=
	SIGNUP_AND_VALUE_EQUAL,		   //&value=value
	SIGNUP_AND_VALUE_NOT_EQUAL	//&value!=value
} SIGNUP_OPERATOR;


/* Defines for the sqlite query constructor */
/* DBP_XTV_Content_Property_Value to hold the value for DBP_XTV_CONTENT_PROPERTY */
typedef union xtv_prop_value
{
	XULONG  integer_value;      /* XUCHAR, XBOOL, USHORT is also placed here */
	XUCHAR  *char_value;        /* name, synopsis, etc., depends on MW_MAX_ defines from the project */
	XDATA   *private_value;     /* Reference of BLOB / Structure / Union associated to the property */
	XI64    int64_value;
} XTV_PROP_VALUE;

/* PVR_DB_CONTENT_PROPERTY to get/set properties for a given content */
typedef struct _xtv_content_property
{
    XULONG  property_id;                /* signup  Property ID  */
	XTV_PROP_VALUE property_value;      /* Value to hold for the above pvr_property_id */
	XUCHAR connector_type;              /*How to connect this string to rest of the query*/
	SIGNUP_OPERATOR query_op;    		/*Relation between property and property_value*/

} XTV_PROPERTY;

typedef struct xtv_query_constructor
{
    XULONG  num_of_properties;
    XTV_PROPERTY    *prop_list;
}XTV_QUERY_CONSTRUCTOR;

#endif

#ifndef XTVSER_FEATURE_EMD_SUPPORT
typedef enum _E_PACK_SIGNUP_PROP{
	E_XSIGNUP_PACK_PROP_HASHED_CRID=E_XSIGNUP_PROP_LAST,
	E_XSIGNUP_PACK_PROP_CRIDRES_STATE,
	E_XSIGNUP_PACK_PROP_TEMP,
	E_XSIGNUP_PACK_PROP_MANREC_TIME,
	E_XSIGNUP_PACK_PROP_MANREC_DURATION,
	E_XSIGNUP_PACK_PROP_MANREC_LOCATOR,
	E_XSIGNUP_PACK_PROP_MANREC_REOCCUR,
	E_XSIGNUP_PACK_PROP_MANREC,
/* [SY@NDS, 30/06/05] Added for SkyLA */
	E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,
	/*[MF@NDS, 30/03/08] added for MOR - to avoid adding manrec crids to cridres when doing rollback*/
	E_XSIGNUP_PACK_PROP_EXPIRE_TIME_OLD,
	E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,
	E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,		/*XDATA - data size = MAX_TRANSCODE_PROFILES * size of (XULONG)*/
	E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,  /* XBOOL - TRUE means signup is in addition of transcode items*/
	E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL, /* XBOOL - TRUE means signup is in deletion of transcode items*/
	E_XSIGNUP_PACK_PROP_LAST
}E_PACK_SIGNUP_PROP;
#endif
/*features supported in xpush versions*/
#define E_XPUSH_FEATURES_BASIC		0x0
#define E_XPUSH_FEATURES_MANREC		0x1
#define E_XPUSH_FEATURES_FUTURE1		0x2
#define E_XPUSH_FEATURES_FUTURE2		0x4
#define E_XPUSH_FEATURES_FUTURE3		0x8



typedef enum _E_XSIGNUP_DELETION_MANNER {
	E_XSIGNUP_DELETION_MANNER_COMPLETE, /* event shall not appear on any screen */
	E_XSIGNUP_DELETION_MANNER_HISTORY,  /* event shall be removed to history screen */
	E_XSIGNUP_DELETION_MANNER_LAST
}E_XSIGNUP_DELETION_MANNER;

typedef enum _E_XSIGNUP_DELETION_REASON {
	E_XSIGNUP_DELETION_REASON_NEW_IS_LOWER,
	E_XSIGNUP_DELETION_REASON_TO_DEL_BY_CRITERIA,
	E_XSIGNUP_DELETION_REASON_CONTENT_CONF,
	E_XSIGNUP_DELETION_REASON_OVER_LIMIT,
	E_XSIGNUP_DELETION_REASON_BEST_EVENT,
	E_XSIGNUP_DELETION_REASON_VIA_CAP,
	E_XSIGNUP_DELETION_REASON_DEL_CRITERIA,
	E_XSIGNUP_DELETION_REASON_DISK_CONF,
	E_XSIGNUP_DELETION_REASON_MAX_CONTENT,
	E_XSIGNUP_DELETION_REASON_SIGNUP_DELETED,
	E_XSIGNUP_DELETION_REASON_POLICY,
	E_XSIGNUP_DELETION_REASON_EVENT_UPDATE,
	E_XSIGNUP_DELETION_REASON_MID_UPDATE,
	E_XSIGNUP_DELETION_REASON_FAILED_LOCATOR,
	E_XSIGNUP_DELETION_REASON_DISAPPEARED_UCRID,
	E_XSIGNUP_DELETION_REASON_LAST
} E_XSIGNUP_DELETION_REASON;

typedef enum _E_XSIGNUP_REJECTION_REASON {
 E_XSIGNUP_REJECTION_REASON_NONE,
 E_XSIGNUP_REJECTION_REASON_OLD_IS_BEST,
 E_XSIGNUP_REJECTION_REASON_SUPPRESSED,
 E_XSIGNUP_REJECTION_REASON_SERIES_FILTER,
 E_XSIGNUP_REJECTION_REASON_CRID_FLAGS,
 E_XSIGNUP_REJECTION_REASON_ALREADY_BOOKED,
 E_XSIGNUP_REJECTION_REASON_CANCELED_LOCATOR,
 E_XSIGNUP_REJECTION_REASON_SFRB_LOCATOR,
 E_XSIGNUP_REJECTION_REASON_RB_LOCATOR,
 E_XSIGNUP_REJECTION_REASON_CONTENT_CONFLICT,
 E_XSIGNUP_REJECTION_REASON_DEL_CRITERIA,
 E_XSIGNUP_REJECTION_REASON_CRID_EXP,
 E_XSIGNUP_REJECTION_REASON_UCRID_EXIST,
 E_XSIGNUP_REJECTION_REASON_OLD_BDL_BEST,
 E_XSIGNUP_REJECTION_REASON_CSER_EVENT
} E_XSIGNUP_REJECTION_REASON;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetFatalError (void);
/*!<
  \Description: get xpush fatal error
  \Parameters:
  \Returns:
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_SchemaChange(void);
/*!<
 \Description: init relevant properties upon rollback or roll forward
 \Parameters:
 \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XBOOL XSIGNUP_IsMsg (
_in_ XMSG *msg
);
/*!<
  \Description:check if message belongs to cridmg module
  \Parameters:
	\msg-the message to check
  \Returns: XTRUE if message belongs to XSIGNUP_, XFALSE if not
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_ReceiveMsg (
_in_ XMSG *msg
);
/*!<
  \Description:handle received message
  \Parameters:
	\msg-the message to check
  \Returns: X_OK if function worked, error otherwise
\*---------------------------------------------------------------------------*/



/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetNumItems ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
									 _out_ XULONG *pNum);
/*!<
  \Description: return num of items in current view
  \Parameters:
      \- signup_list_handle : handle to view
      \- pNum : number of items in view
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Init( void );
/*!<
  \Description: Initialize the module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_TimeArrived( void );
/*!<
  \Description: time arrived
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*======================================================
Signup functions:
=========================================*/
/*===========================================================================*/

PKGFUNC XSTATUS XSIGNUP_GetSeriesFilterFunc (XSIGNUP_RESOLVE_FILTER_FUNC *func);
/*!<
  \Description: return series filter function
  \Parameters:
      \- func :
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_GetBookingTypeName  (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_out_ XSTRING name);
/*!<
  \Description: get the name of the booking type
  \Parameters:
      \- signup_list_handle: handle to signup list
	  \- signup_handle: handle to a specific signup
      \- name : the name of the signup
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XLONG XSIGNUP_HandleCmp (
_in_ XSIGNUP_HANDLE 		signup_handle1,
_in_ XSIGNUP_HANDLE 		signup_handle2
);
/*!<
  \Description: compare signup handles
  \Parameters:
      \- signup_handle1 : first signup
      \- signup_handle2 : second signup
  \Returns:
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_SetCatalogSignupHandle (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XSIGNUP_HANDLE signupHandle);
/*!<
  \Description: set signup handle in catalog
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- signupHandle : signup handle
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_GetCatalogSignupHandle (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _out_ XSIGNUP_HANDLE *pSignupHandle);
/*!<
  \Description: get signup handle from catalog
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- pSignupHandle : signup handle
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_SetCatalogUcrid (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XPUSH_UCRID ucrid );
/*!<
  \Description: set ucrid in catalog
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- ucrid : the program ucrid
  \Returns:
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/

PKGFUNC XSTATUS XSIGNUP_GetCatalogUcrid (_in_ XCATHANDLE cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _out_ XPUSH_UCRID *pUcrid );
/*!<
   \Description: set ucrid in catalog
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- pUcrid : the program ucrid
  \Returns:
\*---------------------------------------------------------------------------*/



/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_IsDel (XSIGNUP_LIST_HANDLE signup_list_handle, XSIGNUP_HANDLE signup_handle,XBOOL *pIsDel);
/*!<
  \Description: is signup deleted
  \Parameters:
      \- signup_list_handle : signup list handle
      \- row : row in db
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetView  (
	_out_ XSIGNUP_LIST_HANDLE *signup_list_handle,
	_in_ XSTRING name
);
/*!<
  \Description: return db view which belongs to current task
  \Parameters:
    \- signup_list_handle : pointer to signup db handle
	\-name-the view name
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_ReadLock  (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle
);
/*!<
  \Description: lock signup db view
  \Parameters:
    \- signup_list_handle : signup db handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_ReadUnlock  (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle
);
/*!<
  \Description: unlock signup db view
  \Parameters:
    \- signup_list_handle : signup db handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_WriteLock  (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle
);
/*!<
  \Description: lock signup db view
  \Parameters:
    \- signup_list_handle : signup db handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_WriteUnlock  (
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle
);
/*!<
  \Description: unlock signup db view
  \Parameters:
    \- signup_list_handle : signup db handle
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Debug (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*!<
  \Description: display signup db
  \Parameters:
	\- signup_list_handle:signup db view
	\-with delete-include deleted entries
	\client ref-incase client is checked-which client
	\check_client-to display only signups of a specific client
	\crid-incase crid checked-which crid
	\check_crid-to display only signups of a specific crid
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DebugEntry (
_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
_in_ XSIGNUP_HANDLE signup_handle,
_in_ XULONG	entry_num
);
/*!<
  \Description: display signup db
  \Parameters:
	\- signup_list_handle:signup db view
	\-signup_handle:handle to entry
	\- entry_num:number of current entry (for debug)
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_Queue (void);
/*!<
  \Description: call cridres queue
  \Returns:
\*===========================================================================*/


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XSIGNUP_DeleteProgram	(_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle,
									  _in_ E_XSIGNUP_DELETION_MANNER deletion_manner,
									  _in_ E_XSIGNUP_DELETION_REASON deletion_reason);
/*!<
  \Description: delete program by signup conditions
  \Parameters:
      \- cat_handle : the catalog handle
      \- prog_handle : the program to delete
	  \- reason_str: reason of deletion
  \Returns:
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_CommitItem ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                   _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the entry to commit
  \Returns:
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_OpenInternal ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle,
									 _in_ XSTRING app_name,
									  _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
									  _in_ XSIGNUP_SORT_FUNC_TYPE sort_type);
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle : db view
      \- app_name : name
      \- filter_type : filter
      \- sort_type : sort
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_CloseInternal ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle : db view
  \Returns:
\*===========================================================================*/
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_FindFirstInternal (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _out_ XSIGNUP_HANDLE   *pNew_handle) ;
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle : db view
      \- pNew_handle : first signup handle
  \Returns:
\*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_FindNextInternal (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
			_in_  XSIGNUP_HANDLE	old_handle,
            _out_ XSIGNUP_HANDLE   *pNew_handle) ;
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_GetPropCridInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_out_ XPUSH_CRID				*crid
);

/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_SetPropStringInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_in_ XSTRING					str
);
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_GetPropStringInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_out_ XSTRING					str
);
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_SetPropDataInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_in_ XDATA						*val
);

/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_GetPropDataInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_out_ XDATA						*pVal
);
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_SetPropNumberInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_in_ XULONG						num
);
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_GetPropNumberInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_out_ XULONG					*pNum
);
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_SetPropBoolInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP			prop,
_in_ XBOOL						val
);
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_GetPropBoolInternal (
_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
_in_ XSIGNUP_HANDLE				signup_handle,
_in_ E_XSIGNUP_PROP				prop,
_out_ XBOOL						*pVal
);


/*===========================================================================*/
PKGFUNC void XSIGNUP_IncrementPendingCRIDRESMsg (void);
/*!<
\Description: increment the shared variable for the number of CRID Resolver
			  pending messages by one.
\Parameters:
\- N/A
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC void XSIGNUP_DecrementPendingCRIDRESMsg (void);
/*!<
\Description: decrement the shared variable for the number of CRID Resolver
			  pending messages by one.
\Parameters:
\- N/A
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC int XSIGNUP_GetNumOfPendingCRIDRESMsg (void);
/*!<
\Description: get the value of the shared variable for the number of CRID Resolver
			  pending messages by one.
\Parameters:
\- N/A
\Returns:
\*===========================================================================*/

/*the following functions can't run using bridge , so we declare them here*/
#ifdef XPUSH_CONFIG_BRIDGE

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetBestEventFunc (XSIGNUP_BEST_EVENT_FUNC func);
/*!<
  \Description: Set system best event func
  \Parameters:
      \- func-func for finding best event in system
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetResolveFilterFunc (XSIGNUP_RESOLVE_FILTER_FUNC func);
#define XSIGNUP_SetSeriesFilterFunc XSIGNUP_SetResolveFilterFunc
/*!<
  \Description: Set resolution filter func
  \Parameters:
      \- func-filter func for series type
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
XSTATUS CRIDChannelToXLocator(XUCHAR* sub_str, XLOCATOR_EVENT* locator);
/* \Description:Callback function to be supplied by UI:
   CRIDChannelToXLocator
   ---------------------
   This is an externally defined conversion util to be used by XPush.
   The input string sub_str comes in the format
     "xxxxxxxxyyyyzz"
   where
     xxxxxxxx = 8 digit hex service id
     yyyy     = 4 digit hex network id
     zz       = 2 digit hex ts_id
   which is converted into an XLOCATOR_EVENT
  \Parameters:
  \sub_str-the string
  \locator-the event locator
  \Returns:
\*===========================================================================*/
#endif

#ifdef XTVSER_FEATURE_NETWORK_QUOTA_REMOVAL
/*===========================================================================*/
PKGFUNC XSTATUS XSIGNUP_DeleteNetworkQuotaSignups(void);
/*!<
  \Description: Delete the network quota signups (Refer CQ 990281)
  \Parameters:
      \- none
  \Returns:
      XSTATUS_OK upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT

PUBFUNC  XSTATUS TRANSSIGNUP_GetPropNumInternal (
                            _in_ XSIGNUP_ID                 trans_signup_id,
                            _in_ EMD_TRANS_SIGNUP_PROP      prop,
                            _out_ XULONG                    *pVal
                            );

PUBFUNC  XSTATUS TRANSSIGNUP_GetTranscodeSignupCountForSourceSignup (
                            _in_ XSIGNUP_ID                 signup_id,
                            _out_ XULONG                    *count
                            );

PUBFUNC XSTATUS TransSignupGetDataList(
                                    XULONG trans_signup_id,
                                    DBP_XTV_CONTENT_ELEMENT *content_element,
                                    XUCHAR* filterquery);

PUBFUNC XSTATUS TRANSSIGNUP_UpdateNumProperty (
                                        _in_ XSIGNUP_ID             transcode_signup_id,
                                        _in_ EMD_TRANS_SIGNUP_PROP  prop,
                                        _in_ XULONG                 pNum);

PUBFUNC  XSTATUS TRANSSIGNUP_GetTranscodePropInternal (
                            _in_ XSIGNUP_ID                 trans_signup_id,
                            _out_ XCATALOG_TRANSCODE_PROPERTIES *transcode_props
                            );

PUBFUNC  XSTATUS TRANSSIGNUP_GetTranscodeSignupFromSourceSignup (
                            _in_ XSIGNUP_ID     src_signup_id,
                            _in_ XULONG         index,
                            _out_ XSIGNUP_ID    *trans_signup_id
                            );
#endif
PUBFUNC XSTATUS SignupGetDataList( _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
		XULONG signup_id,
		DBP_XTV_CONTENT_ELEMENT *content_element,XUCHAR* filterquery);
PUBFUNC XSTATUS SignupGetResultIndex( DBP_XTV_CONTENT_ELEMENT *content_element,
										E_XSIGNUP_PROP property,
										XULONG *result);
PUBFUNC XSTATUS SignupConstructQuery(_in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
											XUCHAR* sql_query,
											 XULONG* query_length ,
											 XTV_QUERY_CONSTRUCTOR *construct);
#endif
#endif  /* _XSIGNUP_H_ */




