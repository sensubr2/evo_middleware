/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog PVOD control module
							Support PVOD control functionality

  ===========================================================================
  VSS file:    $Workfile:  plugin_pvod_control.c $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

#ifndef XTVSER_FEATURE_PVOD_CONTROL  
#error "This file should not be compiled in projects without pvod control feature"
#endif /* XTVSER_FEATURE_PVOD_CONTROL  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "plugin_pvod_control.h"
#include "x37_ctlg.h"
#include "x37_ctlg_proj.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_Init(void)
{	
	XSTATUS stat = XSTATUS_OK;

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_Term(void)
{	
	XSTATUS stat = XSTATUS_OK;

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetFlags(void)
{
	XSTATUS stat = XSTATUS_OK;

	stat = CATALOG_setPropFlags(E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME, E_PROP_PSC_UPDATE_NEEDED);
	XERR_GO(stat == XSTATUS_OK);
    
	XDEBUG_EXIT_POINT
	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
															_in_ XPROGHANDLE prog_handle)
{
	XSTATUS stat= XSTATUS_OK;
	
	stat = CATALOG_SetPropNumberInternal( cat_handle, prog_handle,
                                          E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME,
                                          (XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE);
	XERR_GO(stat == XSTATUS_OK);
    
    stat = CATALOG_SetPropBooleanInternal( cat_handle, prog_handle,
                                           E_XCATALOG_PROP_REMOVED_FROM_ANYTIME,
                                           XFALSE, XFALSE);
	XERR_GO(stat == XSTATUS_OK);
      
	stat = CATALOG_SetPropBooleanInternal( cat_handle, prog_handle,
                                           E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED,
                                           XTRUE, XFALSE);
    XERR_GO(stat == XSTATUS_OK);

    stat = CATALOG_SetPropBooleanInternal( cat_handle, prog_handle,
                                           E_XCATALOG_PROP_EXPIRE_AFTER_SAVE,
                                           XFALSE, XTRUE);
    XERR_GO(stat == XSTATUS_OK);


	XDEBUG_EXIT_POINT;
	return (stat);
}

/*===========================================================================*/

PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ const MW_EXTENDED_PRIVATE_DATA *pData)
{
	XSTATUS stat= XSTATUS_OK;

	stat = CATALOG_SetPropBooleanInternal( cat_handle,
                                           prog_handle,
                                           E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED,
                                           pData->allow_copy_to_planner,
                                           XFALSE);
    XERR_GO(stat == XSTATUS_OK);

    stat = CATALOG_SetPropBooleanInternal( cat_handle,
                                          prog_handle,
                                          E_XCATALOG_PROP_EXPIRE_AFTER_SAVE,
                                          pData->expire_from_planner,
                                          XTRUE);
	XERR_GO(stat == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (stat);
}
	
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_GetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ MW_EXTENDED_PRIVATE_DATA *pData)
{
	XSTATUS stat= XSTATUS_OK;

	stat = XCATALOG_GetPropBool( cat_handle,
                                 prog_handle,
                                 E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED,
                                 &pData->allow_copy_to_planner);
    XERR_GO(stat == XSTATUS_OK); 

    
	stat = XCATALOG_GetPropBool( cat_handle,
                                 prog_handle,
                                 E_XCATALOG_PROP_EXPIRE_AFTER_SAVE,
                                 &pData->expire_from_planner);
	XERR_GO(stat == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	
	return (stat);

}
/*===========================================================================*/
PUBFUNC XBOOL CTLG_PLUGIN_PVOD_CONTROL_IsRemovedFromAnytime(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle)
{
	XSTATUS stat= XSTATUS_OK;
	XBOOL isRemoved = XFALSE;
	
	stat = XCATALOG_GetPropBool( cat_handle,prog_handle,
                                 E_XCATALOG_PROP_REMOVED_FROM_ANYTIME,
                                 &isRemoved);
	XERR_GO(stat == XSTATUS_OK);
    
	XDEBUG_EXIT_POINT
	return (isRemoved);  
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_CalculateExpirationDateByPVODHeadend(_in_ XCATHANDLE cat_handle, 
															  _in_ XPROGHANDLE prog_handle,
											                  _out_ XTIME* expiration_time )
{
	XSTATUS stat= XSTATUS_OK;
	XULONG expiration_policy = 0;
	XTIME pvod_headend_expiration_time = XTIME_ZERO;
	XTIME default_time = {XCATALOG_EXP_DATE_DEFAULT,0};
	

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
		E_XCATALOG_PROP_EXPIRATION_POLICY, &expiration_policy);
	XERR_GO(stat == XSTATUS_OK);

	if(expiration_policy & F_XEXPIRATION_POLICY_HEADEND_PVOD)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME, &pvod_headend_expiration_time.time);
		XERR_GO(stat == XSTATUS_OK);

		if(TDATE_Compare(pvod_headend_expiration_time, default_time) != 0)
		{
			if((TDATE_Compare(*expiration_time, default_time) == 0) ||
				(TDATE_Compare(*expiration_time, pvod_headend_expiration_time) > 0))
			{
				*expiration_time = pvod_headend_expiration_time;
			}
		}
	}

	XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG ,
		"exp_policy=[%d],exp_time=[%d]", 
         expiration_policy, expiration_time->time);
		
	
	XDEBUG_EXIT_POINT;
	
	return (stat);

}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_PrintDebug(_in_ XCATHANDLE cat_handle, 
											_in_ XPROGHANDLE prog_handle)
{    
    XDEBUG_DEFINE_FUNC(GX_PC)

	XSTATUS stat = XSTATUS_OK;						/*function stat*/
	XTIME headend_pvod_expiration_time = XTIME_NULL;
	XUCHAR headend_pvod_expiration_time_str [20] = "";	
	XBOOL removed_from_anytime = XFALSE;
	XBOOL save_to_planner_allowed = XTRUE;
	XBOOL expire_after_save = XFALSE;
	
	/* Headend PVOD expiration time */
	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, 		
								  E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME, 
							     (XULONG *) &headend_pvod_expiration_time.time);
	XERR_GO(stat == XSTATUS_OK);
	
	
	stat = TYPE2STR_Xtime (headend_pvod_expiration_time, headend_pvod_expiration_time_str); 
	XERR_GO(stat == XSTATUS_OK);
	
	
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, 
									   E_XCATALOG_PROP_REMOVED_FROM_ANYTIME, &removed_from_anytime);
	XERR_GO(stat == XSTATUS_OK);
	
	
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, 
									   E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED, &save_to_planner_allowed);
	XERR_GO(stat == XSTATUS_OK);
	
	
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, 
									   E_XCATALOG_PROP_EXPIRE_AFTER_SAVE, &expire_after_save);
	XERR_GO(stat == XSTATUS_OK);
	
	/*print debug*/
    /*TBD: Convert these to bools: rmvd_from_anyTV=[%d],save2plnr:[%d],exp_aft_save:[%d]*/

	XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG ,
        "headend_pvod_exp:[%s],rmvd_from_anytv:[%d],save2plnr:[%d],exp_aft_save:[%d]",
		 headend_pvod_expiration_time_str,
		 removed_from_anytime,
		 save_to_planner_allowed,
		 expire_after_save);

    XDEBUG_EXIT_POINT;
	return (stat);		

}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
