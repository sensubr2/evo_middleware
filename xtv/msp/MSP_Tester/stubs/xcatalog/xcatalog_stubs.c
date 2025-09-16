/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: 


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


/* project include files */
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "xdebug.h"



typedef struct _CATALOG_ENTRY {
	char	name[10];
	XULONG	startTime;
	XULONG	duration;
	XBOOL	isKeep;
	XBOOL	isPPV;
	XBOOL	isTemp;
	XBOOL	isRB;
	XBOOL	isForeground;
	XBOOL	isPlaying;
	XULONG	eventStatus;
	XUSHORT expectedLevel;
	
} CATALOG_ENTRY;



/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO (5000, "xcatalog_stubs");


typedef enum _E_JOB_TOKEN_MEANING
{
	E_JOB_TOKEN_MEANING_NONE = 0,
	E_JOB_TOKEN_MEANING_NAME,
	E_JOB_TOKEN_MEANING_START,
	E_JOB_TOKEN_MEANING_END,
	E_JOB_TOKEN_MEANING_KEEP,
	E_JOB_TOKEN_MEANING_PPV,
	E_JOB_TOKEN_MEANING_EXPECTED_LEVEL,
	E_JOB_TOKEN_MEANING_LAST
} E_JOB_TOKEN_MEANING;

typedef enum _RCM_JOB_PROP_DATA_TYPE {

	E_PROP_DATA_TYPE_UNDEF = 0,

	E_PROP_DATA_TYPE_ULONG = E_XPROP_TYPE_ULONG, 	/*!< @brief Correlates to E_XPROP_TYPE_ULONG */
	E_PROP_DATA_TYPE_LONG = E_XPROP_TYPE_LONG,		/*!< @brief Correlates to E_XPROP_TYPE_LONG */
	E_PROP_DATA_TYPE_USHORT = E_XPROP_TYPE_USHORT,	/*!< @brief Correlates to E_XPROP_TYPE_USHORT */
	E_PROP_DATA_TYPE_SHORT = E_XPROP_TYPE_SHORT,	/*!< @brief Correlates to E_XPROP_TYPE_SHORT */
	E_PROP_DATA_TYPE_CHAR = E_XPROP_TYPE_CHAR,		/*!< @brief Correlates to E_XPROP_TYPE_CHAR */
	E_PROP_DATA_TYPE_UCHAR = E_XPROP_TYPE_UCHAR,	/*!< @brief Correlates to E_XPROP_TYPE_UCHAR */
	E_PROP_DATA_TYPE_BOOL = E_XPROP_TYPE_BOOLEAN,	/*!< @brief Correlates to E_XPROP_TYPE_BOOLEAN */
	E_PROP_DATA_TYPE_XDATA,	/*!< @brief Reference to a buffer allocated by the client + length */
	E_PROP_DATA_TYPE_LAST
} RCM_JOB_PROP_DATA_TYPE;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
CATALOG_ENTRY catalogDB[50];
int	maxProgId = 0;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/* set properties of a program */

#if 0
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropertyInfo (
                                _in_  XCATHANDLE   cat_handle,
                                _in_ XCATALOG_PROP prop_num,
                                _out_ XUSHORT *pNum_items,
                                _out_ XPROP_TYPE *pProp_type)
{
	switch (prop_num) {
		case E_XCATALOG_PROP_TEMP:
		case E_XCATALOG_PROP_IPPV:
		case E_XCATALOG_PROP_KEEP:
		case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
		case E_XCATALOG_PROP_PLAYING:
		case E_XCATALOG_PROP_REVIEW_BUFFER:
			*pProp_type = (XPROP_TYPE)E_PROP_DATA_TYPE_BOOL;
			*pNum_items = 1;
			break;

		case E_XCATALOG_PROP_START_TIME:
		case E_XCATALOG_PROP_EVENT_STATUS:
			*pProp_type = (XPROP_TYPE)E_PROP_DATA_TYPE_ULONG;
			*pNum_items = 1;
			break;

		case E_XCATALOG_PROP_DURATION:
			*pProp_type = (XPROP_TYPE)E_PROP_DATA_TYPE_LONG;
			*pNum_items = 1;
			break;

		default:
			/* TBD stub */
			break;
	}
	return X_OK;
}


/*===========================================================================*/
XSTATUS XCATALOG_GetPropBool (
        _in_  XCATHANDLE     cat_handle,
        _in_  XPROGHANDLE prog_handle,
        _in_  XCATALOG_PROP prop_num,
        _out_ XBOOL          *pVal)
{

	/* catalog stub - handle equals prog id */

	switch (prop_num) {
		case E_XCATALOG_PROP_TEMP:
			*pVal = catalogDB[prog_handle].isTemp;
			break;

		case E_XCATALOG_PROP_IPPV:
			*pVal = catalogDB[prog_handle].isPPV;
			break;

		case E_XCATALOG_PROP_KEEP:
			*pVal = catalogDB[prog_handle].isKeep;
			break;

		case E_XCATALOG_PROP_REVIEW_BUFFER:
			*pVal = catalogDB[prog_handle].isRB;
			break;

		case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
			*pVal = catalogDB[prog_handle].isForeground;
			break;

		case E_XCATALOG_PROP_PLAYING:
			*pVal = catalogDB[prog_handle].isPlaying;
			break;

		default:
			/* TBD stub */
			break;			
	}

	return X_OK;
}
#endif
#if 0
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XDATA          *pData)
{
	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal)
{
	return X_OK;
}


/*===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Unlock (XCATHANDLE cat_handle _in_)
{
	return X_OK;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle, _in_ XUCHAR *cat_name)
{
	*pCat_handle = (XCATHANDLE)2;
	return X_OK;
}

#if 0
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ConvertDestIdToDestLocator(
    _in_ XULONG fgDestId,
    _out_ XLOCATOR *pFgDestLocator)
{
	return X_ERROR;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindById(XCATHANDLE cat_handle,
                                  XPROGHANDLE *prog_handle,
                                  XPROGRAM_ID id)
{
	/* catalog stub - handle equals prog id */
	*prog_handle = id;
	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle _in_,
                                     XPROGHANDLE prog_handle _in_,
                                     XLOCATOR_EVENT *event_ref _out_)
{
	return X_ERROR;
}
#endif

PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle)
{
	return 0;
}

PUBFUNC XSTATUS XCATALOG_ContinueDeletion(_in_ XCATHANDLE  cat_handle,
							              _in_ XPROGHANDLE prog_handle)
{
	return 0;
}

PUBFUNC XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
{
	return 0;
}

PUBFUNC XSTATUS XCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type)
{
	XSTATUS ret = 0;

	return ret;
}

PUBFUNC XSTATUS XCATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str                                              )
{
	return 0;
}

#if 0
PUBFUNC XSTATUS XCATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val)
{
	return 0;
}

XSTATUS XCATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val)
{
	return 0;
}
#endif

PUBFUNC XSTATUS XCATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str)
{
	return 0;
}

PUBFUNC XSTATUS XCATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name   , _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle)
{
	return 0;
}

PUBFUNC XSTATUS XCLIENT_Add(_in_ XUCHAR * client_name,
		            _out_ XCLIENT_ID *pClient_id)
{
	return 0;
}

PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func)
{
	return 0;
}

PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
		_in_ XCLIENT_PROP prop_num,
		_in_ XULONG         val)
{
	return 0;
}

XSTATUS XDEVICEMAN_RegisterClient(XCHAR * clientName , XULONG notifyDevices,
           DEVICEMAN_CLIENT_HANDLE * phClient  )
{ 
	return XSTATUS_OK;
}

XSTATUS XDEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
              DEVICEMAN_DEVICE device,
               XBOOL isPowerNeeded)
{ 
	return XSTATUS_OK;
}

XSTATUS XDEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
               DEVICEMAN_DEVICE device,
               XBOOL * pIsPowerNeeded)
{ 
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XUTIL_GetFatalErrorStatus (_in_out_ XDATA* pFatal_error_status)
{
	return 0;
}
#if 0
PUBFUNC XSTATUS XCATALOG_GetNumItems (XCATHANDLE cat_handle,
                                      XULONG *num )
 {
	*num = 1;
	return 0;
 }
#endif