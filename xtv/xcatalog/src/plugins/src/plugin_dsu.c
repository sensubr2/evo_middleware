/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog dynamical subsciption upgrade module
							Support dynamical subsciption upgrade functionality

  ===========================================================================
  VSS file:    $Workfile: plugin_dsu.c $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

#ifndef XTVSER_FEATURE_DYNAMICAL_SUBSCRIPTION_UPDATE  
#error "This file should not be compiled in projects without dynamic subscription upgrade (dsu) feature"
#endif /* XTVSER_FEATURE_DYNAMICAL_SUBSCRIPTION_UPDATE  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "plugin_dsu.h"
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
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_Init(void)
{	
	XSTATUS stat = XSTATUS_OK;

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_Term(void)
{	
	XSTATUS stat = XSTATUS_OK;

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetFlags(void)
{
	XSTATUS stat= XSTATUS_OK;

	return (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
															_in_ XPROGHANDLE prog_handle)
{
	XSTATUS stat= XSTATUS_OK;
	
	/* no need to update props */
	
	return (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetExtendedData(_in_ XCATHANDLE cat_handle, 
															_in_ XPROGHANDLE prog_handle,
															_in_ const MW_EXTENDED_PRIVATE_DATA *pData)
{
	XSTATUS stat= XSTATUS_OK;
	XCDATA subscr_track_tag_data;

	if(pData->subscr_channel_key != 0)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle,
                                             prog_handle,
                                             E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY,
                                             pData->subscr_channel_key,
                                             XFALSE);
    } 
	XERR_GO(stat == XSTATUS_OK);

    subscr_track_tag_data.data = pData->subscr_track_tag;
    subscr_track_tag_data.length = XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN;
    stat = CATALOG_SetPropDataInternal(cat_handle,
                                       prog_handle,
                                       E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG,
                                       &subscr_track_tag_data,
                                       XTRUE);
	XERR_GO(stat == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (stat);
}

/*===========================================================================*/
 PUBFUNC XSTATUS CTLG_PLUGIN_DSU_GetExtendedData(_in_ XCATHANDLE cat_handle, 
													_in_ XPROGHANDLE prog_handle,
													_out_ MW_EXTENDED_PRIVATE_DATA *pData)
{
	 XSTATUS stat = X_OK;
	 XDATA   subscr_track_tag_data;

	 stat = XCATALOG_GetPropShort( cat_handle,
                                      prog_handle,
                                      E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY,
                                      &pData->subscr_channel_key);
	XERR_GO(stat == XSTATUS_OK);

    
    subscr_track_tag_data.data = pData->subscr_track_tag;
    subscr_track_tag_data.length = XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN;
    stat = XCATALOG_GetPropData( cat_handle,
                                 prog_handle,
                                 E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG,
                                 &subscr_track_tag_data);
	XERR_GO(stat == XSTATUS_OK);

    XDEBUG_EXIT_POINT;
	return (stat);

}

/*===========================================================================*/

PUBFUNC XSTATUS CTLG_PLUGIN_DSU_PrintDebug(_in_ XCATHANDLE cat_handle, 
											_in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(GX_DS)
	
	XSTATUS stat= XSTATUS_OK;
	XUSHORT subs_upgrade_channel_key = 0;                                     /*Subscription upgrade channel key*/
	XUCHAR subs_upgrade_trck_tag_str[XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN];
    XDATA subs_upgrade_trck_tag; 
    char subs_upgrade_trck_tag_dbg_str[XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN+1];
    int i;
	
	
	/* Subscription upgrade channel key */
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
								  E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY, (XULONG *) &subs_upgrade_channel_key);
    XERR_GO(stat == XSTATUS_OK);
   
    if (subs_upgrade_channel_key == 0)
        return X_OK;
	
	/*Subscription upgrade track tag */
	subs_upgrade_trck_tag.data = subs_upgrade_trck_tag_str;              
    subs_upgrade_trck_tag.length = XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN;

    stat = XCATALOG_GetPropData(cat_handle,prog_handle, 
				                E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG, &subs_upgrade_trck_tag);
	XERR_GO(stat == XSTATUS_OK);

    for(i=0; i<XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN; i++)
        sprintf (subs_upgrade_trck_tag_dbg_str+i, "%x", subs_upgrade_trck_tag.data[i]);
    subs_upgrade_trck_tag_dbg_str[XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN] = '\0';
	
   /*print debug*/
	XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG ,
        "subs_chnl:[%d], subs_trck_tag:[%s]", 
		 subs_upgrade_channel_key, 
		 subs_upgrade_trck_tag_dbg_str);
    
    XDEBUG_EXIT_POINT;
	
	return (stat);

}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
