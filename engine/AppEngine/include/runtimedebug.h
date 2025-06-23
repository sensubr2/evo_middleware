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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    : Xdebug                                   *
*  File Name           :  runtimedebug.h                                            *
*  Author              :  Daniel Rex                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XDEBUG                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifndef _RUNTIME_DEBUG_H_
#define _RUNTIME_DEBUG_H_

#define EPGE_MAX_FEATURE_NAME 	(20)


typedef struct _FEATURE_INFO_XDEBUG_OBJECT
{
	UBYTE	    feature_name[EPGE_MAX_FEATURE_NAME];
	BOOLEAN    feature_state;	
} FEATURE_INFO_XDEBUG_OBJECT;


typedef struct _xdebug_feature_list
{
	FEATURE_INFO_XDEBUG_OBJECT feature_xdebug;
	UBYTE  num_component;
	UBYTE  component_name[XDEBUG_MAX_NUM_COMPONENTS][EPGE_MAX_FEATURE_NAME];
}xdebug_feature_list;


STATUS   ENGAPIEnableDebugFeatureList(void);

USHORT ENGAPIGetDebugListSize(void);

STATUS  ENGAPISetDebugFeatureState(_in_ USHORT  feature_index, _in_ BOOLEAN  state);

STATUS ENGAPIGetDebugFeatureConfigFromIndex(_in_ USHORT list_index, _out_ FEATURE_INFO_XDEBUG_OBJECT *featureConfig);

#endif
