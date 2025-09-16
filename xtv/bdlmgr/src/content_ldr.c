/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xdebug_ng.h"
#include "bdlmgr_common.h"
#include "x37_ctlg.h"
#include "content_ldr.h"
#include "xdebug_ng.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, BDLM)


typedef enum _CONTENT_LDR_EVENT
{
    E_CONTENT_LDR_EVENT_UNDEF,

    E_CONTENT_LDR_EVENT_XPVR_JOB_STARTED,      /*job started*/
    E_CONTENT_LDR_EVENT_XPVR_JOB_STOPPED,      /*job stopped*/
    E_CONTENT_LDR_EVENT_XPVR_JOB_COMPLETED,    /*job completed*/

    E_CONTENT_LDR_EVENT_LAST
}CONTENT_LDR_EVENT;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#if 0
static char *state_names[] = 
{
	"E_CONTENT_LDR_STATE_UNDEF",

    "E_CONTENT_LDR_STATE_IDLE",      /*CE is created but not running*/
    "E_CONTENT_LDR_STATE_PENDING",   /*waiting for some objects to be loaded*/
    "E_CONTENT_LDR_STATE_COMPLETED", /*everything is completed*/

    "E_CONTENT_LDR_STATE_LAST"
};




static char *event_names[] = 
{
	"E_CONTENT_LDR_EVENT_UNDEF",

    "E_CONTENT_LDR_EVENT_XPVR_JOB_STARTED",      /*job started*/
    "E_CONTENT_LDR_EVENT_XPVR_JOB_STOPPED",      /*job stopped*/
    "E_CONTENT_LDR_EVENT_XPVR_JOB_COMPLETED",    /*job completed*/

    "E_CONTENT_LDR_EVENT_LAST"
};


#endif /* BDLM_CONFIG_DEBUG_ON */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*Constructor*/
PKGFUNC XSTATUS CONTENT_LDR_Construct(CONTENT_LDR *this)
{
    XDEBUG_DEFINE_FUNC(CONTENT_LDR_Construct)
    XSTATUS status = XSTATUS_OK;
    
    XDEBUG_LOW_REPORT_0(0u ,"Created");
    
    this->state = E_CONTENT_LDR_STATE_IDLE;
    
    return status;
}


/*===========================================================================*/
/*Destructor*/
PKGFUNC XSTATUS CONTENT_LDR_Destruct(CONTENT_LDR *this)
{
    XDEBUG_DEFINE_FUNC(CONTENT_LDR_Destruct)
    XSTATUS status = XSTATUS_OK;
    
    XDEBUG_LOW_REPORT_0(0u ,"Destroyed...");
    /*Destruct the CE*/
    this->state = E_CONTENT_LDR_STATE_IDLE;
    
    return status;
}

/*===========================================================================*/
/**/
PKGFUNC XSTATUS CONTENT_LDR_Start(CONTENT_LDR *this,_in_ CE_INFO *ce_info)
{
    XDEBUG_DEFINE_FUNC(CONTENT_LDR_Start)
    XSTATUS status = XSTATUS_OK;

    switch(ce_info->type)
    {
        case XPVR_BDLMGR_JOB_EVENT_STARTED:
            XDEBUG_LOW_REPORT_0(0u ,"XPVR_BDLMGR_JOB_EVENT_STARTED");
            this->state = E_CONTENT_LDR_STATE_PENDING;
            break;
        case XPVR_BDLMGR_JOB_EVENT_STOPPED:
            XDEBUG_LOW_REPORT_0(0u ,"XPVR_BDLMGR_JOB_EVENT_STOPPED");
            /*this->state = E_CONTENT_LDR_STATE_PENDING;*/
            break;
        case XPVR_BDLMGR_JOB_EVENT_COMPLETED:
            XDEBUG_LOW_REPORT_0(0u ,"XPVR_BDLMGR_JOB_EVENT_COMPLETED");
            this->state = E_CONTENT_LDR_STATE_COMPLETED;
            break;
        default:
            break;
    } 
     
    return status;
}

/*===========================================================================*/
/**/
PKGFUNC XSTATUS CONTENT_LDR_GetState(CONTENT_LDR *this,CONTENT_LDR_STATE *state)
{
    XDEBUG_DEFINE_FUNC(CONTENT_LDR_GetState)
    XSTATUS status = XSTATUS_OK;
  
    return status;
}







/*Notification handling*/

