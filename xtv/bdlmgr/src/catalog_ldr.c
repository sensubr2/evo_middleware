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
#include "catalog_ldr.h"
#include "ce_loader.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, BDLM)


typedef enum _INDEX_LDR_EVENT
{
    E_INDEX_LDR_EVENT_UNDEF,

    E_INDEX_LDR_EVENT_XPVR_JOB_STARTED,      /*job started*/
    E_INDEX_LDR_EVENT_XPVR_JOB_STOPPED,      /*job stopped*/
    E_INDEX_LDR_EVENT_XPVR_JOB_COMPLETED,    /*job completed*/

    E_INDEX_LDR_EVENT_LAST
}INDEX_LDR_EVENT;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#if 0/*def BDLM_CONFIG_DEBUG_ON**/
static char *state_names[] = 
{
	"E_INDEX_LDR_STATE_UNDEF",

    "E_INDEX_LDR_STATE_IDLE",      /*CE is created but not running*/
    "E_INDEX_LDR_STATE_PENDING",   /*waiting for some objects to be loaded*/
    "E_INDEX_LDR_STATE_COMPLETED", /*everything is completed*/

    "E_INDEX_LDR_STATE_LAST"
};




static char *event_names[] = 
{
	"E_INDEX_LDR_EVENT_UNDEF",

    "E_INDEX_LDR_EVENT_XPVR_JOB_STARTED",      /*job started*/
    "E_INDEX_LDR_EVENT_XPVR_JOB_STOPPED",      /*job stopped*/
    "E_INDEX_LDR_EVENT_XPVR_JOB_COMPLETED",    /*job completed*/

    "E_INDEX_LDR_EVENT_LAST"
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
XSTATUS CATALOG_LDR_Construct(CATALOG_LDR *this)
{
    XDEBUG_DEFINE_FUNC(CATALOG_LDR_Construct)
    XSTATUS status = XSTATUS_OK;
    
    XDEBUG_LOW_REPORT_0(0u ,"Created");
    
    return status;
}


/*===========================================================================*/
/*Destructor*/
XSTATUS CATALOG_LDR_Destruct(CATALOG_LDR *this)
{
    XSTATUS status = XSTATUS_OK;
    /*Destruct the CE*/
    
    return status;
}






/*Notification handling*/
