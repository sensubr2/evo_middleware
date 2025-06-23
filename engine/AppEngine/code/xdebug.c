/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        	:  Xdebug Client                                  *
*  Task/Module Name    :  Xdebug client Application configuration                *
*  File Name           		:  xdebug.c                                            *
*  Author              		:  Daniel Rex , Ritesh G							*
*  Originated         		 :                                                      *
*                                                                             *
*  Description         		:  Interface to deal with Xdebug configuration    *
*                    			  :                                                      *
*                                                                             *
*******************************************************************************/
#include <stdio.h>
#include <time.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "apigui.h"
#include "xdebug_runtime.h"
#include "project_xdebug.h"
#include "runtimedebug.h"

/* Global variable to hold the complete feature config array */
#ifdef XDEBUG_FEATURE_LIST
static xdebug_feature_list f_feature_xdebug_info[XDEBUG_TOTAL_FEATURES]  = {XDEBUG_FEATURE_LIST};


/* Static Function declarations */
static STATUS EnableDebugFeatureComponents(USHORT  feature_id_xdebug, BOOLEAN epg_state);

/* Function to Enable xdebug feature list information. */
STATUS   ENGAPIEnableDebugFeatureList()
{
	STATUS              status  = ERROR;

	status = OK;
	return status;
}

/* Function to get xdebug feature list size. */
USHORT ENGAPIGetDebugListSize()
{
	USHORT size = 0;

    	size = sizeof(f_feature_xdebug_info)/sizeof(f_feature_xdebug_info[0]);

	return size;

}

/* Function to set xdebug feature state at particular index. */
STATUS  ENGAPISetDebugFeatureState(_in_ USHORT  feature_index, _in_ BOOLEAN  state)
{
	STATUS              status  = ERROR;

	status = EnableDebugFeatureComponents(feature_index, state);

	return status;
}

/* Function to get xdebug feature config information from list index. */
STATUS ENGAPIGetDebugFeatureConfigFromIndex(_in_ USHORT list_index, _out_ FEATURE_INFO_XDEBUG_OBJECT *featureConfig)
{
	STATUS						status			= ERROR;
	USHORT						list_size			= 0;

	if(featureConfig != NULL)
	{
		list_size = ENGAPIGetDebugListSize();

		if(list_index < list_size)
		{
			strcpy(featureConfig->feature_name, f_feature_xdebug_info[list_index].feature_xdebug.feature_name);
			featureConfig->feature_state = f_feature_xdebug_info[list_index].feature_xdebug.feature_state;			
			
			status = OK;
		}
	}
	
	return status;
}

/* Function to enable/disable a particular xtv xdebug component. */
static STATUS EnableDebugFeatureComponents(USHORT  feature_id_xdebug, BOOLEAN epg_state)
{	
	STATUS         			status = ERROR;
	RUNTIME_CONFIG	xdb_state = E_RUNTIME_CONFIG_OFF;
	USHORT comp_id = 0 ;			 /*comp_id to hold the id with which the component is registered with xdebug */
	USHORT comp_index = 0;		     	/*comp_index to traverse through the list of components for a particular feature, */
	USHORT no_of_components = 0;	 /*no_of_components to hold the no of componnets to be enabled for a particular feature*/
	
   	xdb_state = (epg_state == TRUE) ? E_RUNTIME_CONFIG_ON : E_RUNTIME_CONFIG_OFF;
	no_of_components = f_feature_xdebug_info[feature_id_xdebug].num_component;	
	f_feature_xdebug_info[feature_id_xdebug].feature_xdebug.feature_state = epg_state;
	
	for (comp_index = 0; comp_index < no_of_components; comp_index++) /*looping through feature_comp_mapping array to get the list of component names*/
	{
		status = RUNTIME_GetCompId(f_feature_xdebug_info[feature_id_xdebug].component_name[comp_index], &comp_id); /*Passing the component name to get the comp id (id registered with xdebug)*/
		if(status == OK){
			status = RUNTIME_SetCompStatus(comp_id, xdb_state);  /*passing the comp id to set the debug state*/
		}	
		comp_id = 0;										  /*resetting the comp_id value*/			
	}
	return status;
}

#endif

