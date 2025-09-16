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
*                      : and manger CRIDResStorage and the CRIDBrowser modules
*                      : The current mudule is only the base class for the api implementation!
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 6:32:38 PM $
*  
******************************************************************************/
/*===========================================================================*/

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
#include "pushmgr.h"
#include "crdgeneral.h"
#include "crdstrg.h"
#include "crdbrws.h"
#include "cridres_version.h"
#ifdef XTVSER_CONFIG_TEST_CRIDRES_ON
    #include "testcrdr.h"
#endif /*XTVSER_CONFIG_TEST_CRIDRES_ON*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(CRID)
XDEBUG_DEFINE_FILE(__FILE__, CRID)

/* version string for WHAT.COM */
#ifdef XTVSER_CONFIG_CRIDRES_ON
    #ifdef TIMEOUT_8_MINUTES_PLUS_LED
        static const char *CRID_VersionString = XTVSER_VERSION_STRING("XCrid Resolver", CRIDRES_VERSION "_8min_led ");
    #else
        static const char *CRID_VersionString = XTVSER_VERSION_STRING("XCrid Resolver", CRIDRES_VERSION);
    #endif /* TIMEOUT_8_MINUTES_PLUS_LED */
#else
    static const char *CRID_VersionString = XTVSER_VERSION_STRING("XCrid Resolver", "Disabled");
#endif /* XTVSER_CONFIG_CRIDRES_ON */

/*Crid Resolver must define one of the two macros:
  XTVSER_CONFIG_CRIDRES_QUERY_API or XTVSER_CONFIG_CRIDRES_PUSH_API*/
#ifdef XTVSER_CONFIG_CRIDRES_ON

    #ifdef XTVSER_CONFIG_CRIDRES_QUERY_API
        #ifdef XTVSER_CONFIG_CRIDRES_PUSH_API
            #error "Only one of these XTVSER_CONFIG_CRIDRES_QUERY_API and XTVSER_CONFIG_CRIDRES_PUSH_API should be defined"
        #endif/*XTVSER_CONFIG_CRIDRES_PUSH_API*/
    #else
        #ifndef XTVSER_CONFIG_CRIDRES_PUSH_API
            #error "One of these macros (XTVSER_CONFIG_CRIDRES_QUERY_API , XTVSER_CONFIG_CRIDRES_PUSH_API) must be defined!"
        #endif/*XTVSER_CONFIG_CRIDRES_PUSH_API*/
    #endif/*XTVSER_CONFIG_CRIDRES_QUERY_API*/

#endif /*XTVSER_CONFIG_CRIDRES_ON*/

typedef struct _CRIDRES
{
    XBOOL is_running;
	XULONG client_data_handle;
	CRDMGR crdmgr;
}CRIDRES;

static CRIDRES cridres;
static CRIDRES *this=&cridres;
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XBOOL CRIDRES_CB_CridQuery( _in_ XPUSH_CRID *crid,
                                    _out_ XCRID_HANDLE *handle);

PRVFUNC void CRIDRES_CB_CridResolution( _in_ XCRIDRES_HANDLE handle);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*Task message functions*/
/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_HandleMsg ( _in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_HandleMsg)
    XSTATUS status = XSTATUS_OK;

	XDEBUG_APIENTER_4(0u,"(XMSG:[msg_class:%d, type:%d, info:[l[0]:0x%x, l[1]:0x%x]])", msg->msg_class, msg->type, msg->info.l[0], msg->info.l[1]);
    if( msg->XCLASS == BGTASK_MSG_CLASS_CRIDRES )
    {
        status = CRDMGR_HandleMsg(&this->crdmgr,msg);
    }
    else
	{
        status = XSTATUS_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_SendMsg ( _in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_SendMsg)
    XSTATUS status = XSTATUS_OK;

	XDEBUG_APIENTER_4(0u,"(XMSG:[msg_class:%d, type:%d, info:[l[0]:0x%x, l[1]:0x%x]])", msg->msg_class, msg->type, msg->info.l[0], msg->info.l[1]);
    
	/*Will work only if BGTASK is active*/
#ifdef XTVSER_CONFIG_BGTASK_ON
    msg->XCLASS = BGTASK_MSG_CLASS_CRIDRES;
    status = BGTASK_SendMessage(msg);
	status = (status == XSTATUS_OK) ? XSTATUS_OK : XSTATUS_ERROR;
#endif /*XTVSER_CONFIG_BGTASK_ON*/

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return(status);
}

/*Module specific functions*/
/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Init(void)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_Init)
    XSTATUS status;

	status = XDEBUG_REGISTER(CRID, XTRUE, NORMAL_DEBUG, CRID_VersionString, XDEBUG_UNIT_TEST_NONE);
	if (status != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "CRIDRES_Init: XDEBUG_REGISTER failed (status = %d)", status);
	}

	XDEBUG_APIENTER_0(0u, "(void)");
	/* Construct CRID Resolver manager */
	status = CRDMGR_Construct(&this->crdmgr,CRIDRES_CB_CridQuery,CRIDRES_CB_CridResolution);
    MIL_LOG_0(status,CRID_RESOLVER_INIT__);
	XERR_CHECK_RAISE_P(status, XSTATUS_OK, status, XSTATUS_ERROR);


    /* Notify the client */
    status = CRIDRES_CB_Initlized(&this->client_data_handle);
    MIL_LOG_0(status,CRID_RESOLVER_READY__);
    if(status != XSTATUS_OK )
    {
        XDEBUG_ERROR_0(0u, "Crid Resolver failed to inform EPG when it is ready!!! will try to run anyway!!!");
		status = XSTATUS_OK;
    }	
	XDEBUG_LOW_REPORT_0(0u, "Crid Resolver is initialized!!!");
    this->is_running=XTRUE;

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Term (void)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_Term)

	XDEBUG_APIENTER_0(0u, "(void)");
    this->is_running=XFALSE;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", XSTATUS_OK);
    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Add (_in_ XPUSH_CRID crid, _in_ XCRID_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_Add)
    XSTATUS status;

	XDEBUG_APIENTER_2(0u, "(XPUSH_CRID:[-], XCRID_HANDLE:[id:%d, row:%d])", handle.id, handle.row);
	XERR_CHECK_RAISE_S(this->is_running != XFALSE, status, E_CRIDRES_NOT_ACTIVE);

    status = CRDMGR_Add(&this->crdmgr,crid,handle);
    MIL_LOG_1(status,CRID_RESOLVER_ADD__CRID_NAME_s,crid.buf);
	/* we don't have an error as a return value except E_CRIDRES_LIST_IS_FULL!
		furthermore it will help the client to recover	*/
	XERR_CHECK_RAISE(status != CRDMGR_CRID_LIST_FULL, status, E_CRIDRES_LIST_IS_FULL);
	XERR_CHECK_RAISE_P(status, XSTATUS_OK, status, XSTATUS_ERROR);

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Delete (_in_ XCRID_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_Delete)
    XSTATUS status;

	XDEBUG_APIENTER_2(0u, "(XCRID_HANDLE:[id:%d, row:%d])", handle.id, handle.row);
	XERR_CHECK_RAISE_S(this->is_running != XFALSE, status, E_CRIDRES_NOT_ACTIVE);

    status = CRDMGR_Delete(&this->crdmgr,handle);
	XERR_CHECK_RAISE_S(status != CRDMGR_NOT_IN_LIST, status, E_CRIDRES_NOT_IN_LIST);
    if(status != XSTATUS_OK)
	{   /*we don't have an error as a return value! so we will just return XSTATUS_OK*/
		XDEBUG_ERROR_0(0u, "An error occure while trying to delete a crid!!! will return XSTATUS_OK");
		status = XSTATUS_OK;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_GetInfo (_in_ XCRIDRES_HANDLE handle, 
                                 _out_ XRESOLVE_INFO *info)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_GetInfo)
	XSTATUS status;

	XDEBUG_APIENTER_1(0u, "(XCRIDRES_HANDLE:%d)", handle);
	XERR_CHECK_RAISE_S(this->is_running != XFALSE, status, E_CRIDRES_NOT_ACTIVE);

	status = CRDMGR_GetInfo(&this->crdmgr, handle, info);
    MIL_LOG_1(status, CRID_RESOLVER_CLIENT_RETRIEVE_INFO__HANDLE_d, handle);
	XERR_CHECK_RAISE_S(status != CRDMGR_HANDLE_NOT_AVAILABLE, status, E_CRIDRES_HANDLE_UNAVAILABLE);

    if(status != XSTATUS_OK)
    {   /*we don't have an error as a return value except E_CRIDRES_HANDLE_UNAVAILABLE!
          furthermore it will help the client to recover*/
        XDEBUG_ERROR_0(0u, "An error occure while trying to retrieve info!!! will return E_CRIDRES_HANDLE_UNAVAILABLE");
        status = E_CRIDRES_HANDLE_UNAVAILABLE;
    }

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d) _out_:(XRESOLVE_INFO*:[-])", status);
    return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_ReleaseHandle (_in_ XCRIDRES_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_ReleaseHandle)
	XSTATUS status;

	XDEBUG_APIENTER_1(0u, "(XCRIDRES_HANDLE:%d)", handle);
	XERR_CHECK_RAISE_S(this->is_running != XFALSE, status, E_CRIDRES_NOT_ACTIVE);

    status = CRDMGR_ReleaseHandle(&this->crdmgr, handle);
    MIL_LOG_1(status, CRID_RESOLVER_RELEASE_INFO__HANDLE_d, handle);
	XERR_CHECK_RAISE_S(status != CRDMGR_HANDLE_NOT_AVAILABLE, status, E_CRIDRES_HANDLE_UNAVAILABLE);
	status = XSTATUS_OK;

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_LocatorCancelled ( _in_ XCRID_HANDLE crid_handle,
                                           _in_ XPUSH_UCRID ucrid,
						                   _in_ XLOCATOR_EVENT * event,
                                           _in_ XTIME * startTime )
{
	XDEBUG_DEFINE_FUNC(CRIDRES_LocatorCancelled)
	XSTATUS status = XSTATUS_OK;

	XDEBUG_APIENTER_0(0u, "(-)");
    /*Not special behave is needed here as long as bDom is our source
      or till the requirement will be changed*/ 
    if(this->is_running == XFALSE)
        status = E_CRIDRES_NOT_ACTIVE;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", status);
    return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL CRIDRES_CB_CridQuery( _in_ XPUSH_CRID *crid,
                                    _out_ XCRID_HANDLE *handle)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_CB_CridQuery)

    XBOOL is_stored=XFALSE;
    XSTATUS status=XSTATUS_OK;

    if(this->is_running == XFALSE)
        return XFALSE;
    
    /*Query the client if the crid is relevant for resolution*/
    status = CRIDRES_CB_Query (this->client_data_handle,crid,handle,&is_stored);
    if(status != XSTATUS_OK)
    {   
        XDEBUG_ERROR_0(0u, "An error occure In CRIDRES_CB_Query function!!!");
        return XFALSE;
    }

    return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CRIDRES_CB_CridResolution( _in_ XCRIDRES_HANDLE handle)
{
    XDEBUG_DEFINE_FUNC(CRIDRES_CB_CridResolution)

    XSTATUS status=XSTATUS_OK;

    if(this->is_running == XFALSE)
        return;

    /*Notify the client*/
    status = CRIDRES_CB_ResultAvailable(this->client_data_handle,handle);
    if(status != XSTATUS_OK)
    {   
        XDEBUG_ERROR_0(0u, "An error occure In CRIDRES_CB_ResultAvailable function!!!");
    }
}



