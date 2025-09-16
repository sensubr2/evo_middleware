/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : XPUSH for Sky
*  Task/Module Name    : 
*  File Name           : crdrsapi.c
*  Author              : Nitzachon Azani
*  Originated          : 9/26/2005
*  
*  Description         : This is the CRIDResAPI module which handle the interface of CRIDResolver
*                      : and manager CRIDResStorage and the CRIDBrowser modules
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 6:32:38 PM $
*  
******************************************************************************/
/*===========================================================================*/

#ifdef XTVSER_CONFIG_CRIDRES_QUERY_API
/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xgeneral.h"
#include "xpush_types.h"
#include "bgtask.h"

/* project include files */
#include "cridres.h"
#include "crdrmgr.h"
#include "querymgr.h"
#include "crdgeneral.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CRID)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
extern XSTATUS CRIDRES_SendMsg ( _in_ XMSG *msg);

PRVFUNC XBOOL CRDMGR_CB_CridQuery( _in_ void *prv_data,
								  _in_ XPUSH_CRID *crid,
                                    _out_ XCRID_HANDLE *handle);

PRVFUNC void CRDMGR_CB_CridResolution( _in_ void *prv_data,
									  _in_ XRESOLVE_INFO *info);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*Task message functions*/
/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_SendMsg ( _in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(CRDMGR_SendMsg)

    XSTATUS status=XSTATUS_OK;

    status=CRIDRES_SendMsg(msg);
    if(status != XSTATUS_OK)
        return XSTATUS_ERROR;

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_HandleMsg (_in_out_ CRDMGR *this,
								  _in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(CRDMGR_HandleMsg)

    /*Maybe it is better if we ask the crdbrws if the message is belong to him before we send it*/
    CRDBRWS_HandleNotify(&this->cridbrws,msg);

    return XSTATUS_OK;
}


/*Module specific functions*/
/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_Construct( _in_out_ CRDMGR *this,
								  _in_ CRDMGR_CB_Query query_cb,
								  _in_ CRDMGR_CB_ResultAvailable result_available_cb)
{
    XDEBUG_DEFINE_FUNC(CRDMGR_Construct)

    XSTATUS status;

	this->crdmgr_query_cb=query_cb;
	this->crdmgr_result_available_cb=result_available_cb;

    /*Construct CRDSTRG*/
    CRDSTRG_Construct(&this->cridstrg);

    /*Construct CRDBRWS*/
    status=CRDBRWS_Construct(&this->cridbrws,(XUCHAR*)"pushVOD",CRDMGR_CB_CridQuery,CRDMGR_CB_CridResolution,(void*)this);
    if( status != XSTATUS_OK )
        return XSTATUS_ERROR;

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_Add (_in_out_ CRDMGR *this,
							_in_ XPUSH_CRID crid, 
							_in_ XCRID_HANDLE handle)
{
    /*TODO:  add here code to support this option for future purpose*/
    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_Delete (_in_out_ CRDMGR *this,
							   _in_ XCRID_HANDLE handle)
{
    /*TODO:  add here code to support this option for future purpose*/
    return XSTATUS_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_GetInfo (_in_out_ CRDMGR *this,
								_in_ XCRIDRES_HANDLE handle, 
                                _out_ XRESOLVE_INFO *info)
{
    XDEBUG_DEFINE_FUNC(CRDMGR_GetInfo)

    XSTATUS stat = XSTATUS_OK;

    stat=CRDSTRG_Get(&this->cridstrg,handle,info);
    if(stat == CRDSTRG_HANDLE_NOT_AVAILABLE)
        return CRDMGR_HANDLE_NOT_AVAILABLE;
    if(stat != XSTATUS_OK)
        return XSTATUS_ERROR;

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_ReleaseHandle (_in_out_ CRDMGR *this,
									  _in_ XCRIDRES_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(CRDMGR_ReleaseHandle)

    XSTATUS stat = XSTATUS_OK;

    stat=CRDSTRG_Release(&this->cridstrg,handle);
    if(stat == CRDSTRG_HANDLE_NOT_AVAILABLE)
        return CRDMGR_HANDLE_NOT_AVAILABLE;
    if(stat != XSTATUS_OK)
        return XSTATUS_ERROR;

    return XSTATUS_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS CRDMGR_LocatorCancelled (_in_out_ CRDMGR *this,
										 _in_ XCRID_HANDLE crid_handle,
                                         _in_ XPUSH_UCRID ucrid,
						                 _in_ XLOCATOR_EVENT * event,
                                         _in_ XTIME * startTime )
{
    /*TODO:  Consider whether we need to add here code*/
    return XSTATUS_OK;
}

/*===========================================================================*/
PRVFUNC XBOOL CRDMGR_CB_CridQuery( _in_ void *prv_data,
								   _in_ XPUSH_CRID *crid,
                                   _out_ XCRID_HANDLE *handle)
{
    XDEBUG_DEFINE_FUNC(CRDMGR_CB_CridQuery)

	CRDMGR *this=(CRDMGR*)prv_data;

    return this->crdmgr_query_cb (crid,handle);
}

/*===========================================================================*/
PRVFUNC void CRDMGR_CB_CridResolution( _in_ void *prv_data,
									   _in_ XRESOLVE_INFO *info)
{
    XDEBUG_DEFINE_FUNC(CRDMGR_CB_CridResolution)

    XCRIDRES_HANDLE handle;
    XSTATUS stat = XSTATUS_OK;

	CRDMGR *this=(CRDMGR*)prv_data;

    stat=CRDSTRG_Add(&this->cridstrg,info,&handle);
    MIL_LOG_1(stat,CRID_RESOLVER_RESULT_AVAILABLE__HANDLE_d,handle);
    if(stat == XSTATUS_ERROR)
    {
        XDEBUG_ASSERT_ZERO("SOMEHOW CRDSTRG_Add FAILED!!!");
        return ; /*trying to recover in release version*/
    }

    /*Notify the client*/
    this->crdmgr_result_available_cb(handle);
}
#endif /* XTVSER_CONFIG_CRIDRES_QUERY_API */




