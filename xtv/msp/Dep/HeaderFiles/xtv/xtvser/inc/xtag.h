/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/



/******************************************************************************\
  Include files
\******************************************************************************/


/******************************************************************************\
  Definitions
\******************************************************************************/
#ifndef _XTAG_H_
#define _XTAG_H_

/* module XSTATUS codes */
#include "xdebug_ng.h"
#include "xdebug_api.h"
#include "pscser_common.h"
#include "xtv1_037.h"
#include "xdb.h"
#include "x37_xtag.h"

#define ILLEGAL_INDEX -1
#define XTAG_INVALID_CREATION_TIME 0

typedef XDB_FILTER FILTERFUNC;
typedef XDB_SORT SORTFUNC;


typedef XDB_CLIENT *XTAG_DB_CLIENT;

typedef struct XTAG_OBJ{
	XTAG_DB_CLIENT	Dbclient;
	XTAG_VIEW_HANDLE internal_tag_view_handle;
	XTAG_VIEW_HANDLE auto_tag_view_handle;
	XTAG_VIEW_HANDLE delete_tag_view_handle;
	XTAG_VIEW_HANDLE old_booking_tag_view_handle;
	XCATHANDLE cat_autotag_handle;
	XCATHANDLE cat_xtag_handle;
	XCATHANDLE	psc_cat_handle;
	XCLIENT_ID Xtag_ClientID;
	XBOOL is_enabled;
	XSTATUS fatal_error;
}XTAG_OBJ;

/* Name of ppv manager db file */

#define XTAG_DB_MAX_LOCK 500
#define XTAG_DB_FLUSH	3000
#define XTAG_LIST_MAX_NAME_SIZE 	64

#define XTAG_XCLIENT_NAME "XTAG"
#define XTAG_ILLEGAL_BOOL_BIT	0xff

#define E_XTAG_PROP_DELETION_STRATEGY ((E_XTAG_PROP)(XTAG_PROP_INTERNAL_START+1))
#define E_XTAG_PROP_DELETION_STAGE	((E_XTAG_PROP)(XTAG_PROP_INTERNAL_START+2))
#define E_XTAG_PROP_DELETION_TIME	((E_XTAG_PROP)(XTAG_PROP_INTERNAL_START+3))
#define E_XTAG_PROP_AUTOTAG_PREV_BOOKINGS	((E_XTAG_PROP)(XTAG_PROP_INTERNAL_START+4))
#define E_XTAG_PROP_LOCK_COUNT	((E_XTAG_PROP)(XTAG_PROP_INTERNAL_START+5))
#define E_XTAG_PROP_IS_TEMP		((E_XTAG_PROP)(XTAG_PROP_INTERNAL_START+6)) /* Tag will b emarked as temp till its committed */

#define E_XTAG_FILTER_AUTOTAG_IN_PROGRESS ((XTAG_FILTER_FUNC_TYPE)(XTAG_FILTER_FUNC_TYPE_INTERNAL_RANGE_START+1))

typedef enum _XTAG_DELETION_STAGE{
	E_XTAG_DELETION_NOT_TRIGGERED =0,
	E_XTAG_DELETION_MARKED_DELETION,
	E_XTAG_DELETION_DELETE_PERMANENT,
	E_XTAG_DELETION_DELETE_COMPLETED,
	E_XTAG_DELETION_LAST
}XTAG_DELETION_STAGE;

typedef enum _XTAG_AUTOTAG_PREV_BOOKING{
	AUTOTAG_PREV_BOOK_NONE,
	AUTOTAG_PREV_BOOK_NOT_INITIATED,
	AUTOTAG_PREV_BOOK_STARTED,
	AUTOTAG_PREV_BOOK_COMPLETED,
	AUTOTAG_PREV_BOOK_LAST
}XTAG_AUTOTAG_PREV_BOOKING;


/******************************************************************************\
  Functions prototypes
\******************************************************************************/

/*============================================================================*/
PUBFUNC XSTATUS XTAG_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
								   _in_ XSYSTEM_MODE_ACTION action, 
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
								   _in_ XULONG tag);
/*!<
  \Description: Initialize module
  \Parameters:
  	\-mode : System mode - Live or PVR
       \- action :Action to be taken in defined mode
       \-cb : Callback function pointer to be used by component to notify XINIT
       	   if the component initialisation is asynchronous
       \-tag: component tag to be used by component in callback
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured*/

/*===========================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS XTAG_Init( void );
/*!<
  \Description: Basic Initializiation module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured*/

/*============================================================================*/

/*============================================================================*/

PKGFUNC XSTATUS XTAG_ClientNotify(XULONG client_id,XCLIENT_notifyParams *params);

/*!<
  \Description: callback function from psd about notifications
  \Parameters: 
      \- client_id : client id that got notification
      \- params : parameters of notification
  \Returns: 
\*===========================================================================*/

/*
PUBFUNC XSTATUS XTAG_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData);

*/

PUBFUNC XSTATUS XTAG_Receivemsg(void);

#endif //_XTAG_H_


