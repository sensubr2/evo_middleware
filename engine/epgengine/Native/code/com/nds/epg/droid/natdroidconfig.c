/******************************************************************************
*           Copyright (c) 2014       : CISCO            					  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO.       					  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGE                                          	  *
*  Task/Module Name    :  Native part of File Module                 		  *
*  File Name           :  natdroidconfig.c                           		  *
*  Author              :  Pratap S                                       	  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with file                		  *
*                      :                                                      *
*                                                                             *
******************************************************************************/
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "type.h"

#include "nat.h"
#include "jni.h"
#include "natdata.h"

#include "systemconfig.h"
#include "systemconfig_common.h"
#include "natdroidconfig.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
/*#define EPGE_DBG(params) printf params; printf("\n")*/

#define DROID_CFG_FILE_NAME			("droid.cfg") 	
#define DROID_CFG_FILE_NAME_LEN		(50)
#define DROID_CFG_SECTION_NAME_LEN	(50)
#define DROID_CFG_KEY_NAME_LEN		(50)


SYSTEMCONFIG_HANDLE droid_cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;



NATEXPORT jint NATCALL NATDROIDCONFIG_natOpenDroidCfgFile(NatEnv *env, 
														jclass thisClass)
{
	jint			jStatus = JNI_ERROR;
	SYSTEM_STATUS	ret_sys_status = SYSTEMCONFIG_STATUS_NOT_OK;


    EPGE_DBG(("NATDROIDCONFIG_natOpenDroidCfgFile -- Entry"));

	ret_sys_status = SYSTEMCONFIG_OpenFile((char *)DROID_CFG_FILE_NAME, 
											&droid_cfg_handle);
	if((ret_sys_status ==  SYSTEMCONFIG_STATUS_OK) && 
		(droid_cfg_handle != SYSTEMCONFIG_HANDLE_INVALID))
	{
		jStatus = JNI_OK;
		EPGE_DBG(("NATDROIDCONFIG_natOpenDroidCfgFile, droid_cfg_handle:[0x%x]", droid_cfg_handle));
	}
	else
	{
		EPGE_DBG(("NATDROIDCONFIG_natOpenDroidCfgFile, ret_sys_status:[0x%x], droid_cfg_handle:[0x%x]", 
									ret_sys_status, droid_cfg_handle));	
	}

	EPGE_DBG(("NATDROIDCONFIG_natOpenDroidCfgFile, jStatus:[%d]", jStatus));

	return (jStatus);
}


NATEXPORT jstring NATCALL NATDROIDCONFIG_natGetStringValue(NatEnv *env, 
														jclass thisClass, 
														jstring jSectionName,
														jstring jKeyName)
{
	UBYTE			section_name[DROID_CFG_SECTION_NAME_LEN] = {0};
	UBYTE			key_name[DROID_CFG_KEY_NAME_LEN] = {0};
	uint32_t		string_length = DROID_CFG_KEY_NAME_LEN;
    char			string_name[DROID_CFG_KEY_NAME_LEN] = {0};
	SYSTEM_STATUS	ret_sys_status = SYSTEMCONFIG_STATUS_NOT_OK;


	EPGE_DBG(("NATDROIDCONFIG_natGetStringValue -- Entry"));

	if((jSectionName != NULL) && (jKeyName != NULL))
	{
		JavaStringToUTF8ByteArray(env, jSectionName, section_name, DROID_CFG_SECTION_NAME_LEN);
		JavaStringToUTF8ByteArray(env, jKeyName, key_name, DROID_CFG_KEY_NAME_LEN);

		EPGE_DBG(("NATDROIDCONFIG_natGetStringValue, droid_cfg_handle:[0x%x], section_name:[%s], key_name:[%s]", 
										droid_cfg_handle, section_name, key_name));

		ret_sys_status = SYSTEMCONFIG_GetStringValue(droid_cfg_handle,
													&section_name[0],
													&key_name[0],
													&string_length,
													&string_name[0]);
		if(ret_sys_status != SYSTEMCONFIG_STATUS_OK )
		{ 			
			EPGE_DBG(("NATDROIDCONFIG_natGetStringValue, SYSTEMCONFIG_GetStringValue .. failed, ret_sys_status:[0x%x]", 
													ret_sys_status));
		}
		else
		{
			EPGE_DBG(("NATDROIDCONFIG_natGetStringValue, string_name:[%s], ret_sys_status:[0x%x]", 
													string_name, ret_sys_status));
		}
	}
	else
	{
		EPGE_DBG(("NATDROIDCONFIG_natGetStringValue, jSectionName or jKeyName are invalid"));
	}

	EPGE_DBG(("NATDROIDCONFIG_natGetStringValue -- Exit"));
	
	return NAT_NEW_STRING(env, string_name, string_length);
}


NATEXPORT jint NATCALL NATDROIDCONFIG_natGetIntegerValue(NatEnv *env, 
														jclass thisClass, 
														jstring jSectionName,
														jstring jKeyName)
{
	UBYTE			section_name[DROID_CFG_SECTION_NAME_LEN] = {0};
	UBYTE			key_name[DROID_CFG_KEY_NAME_LEN] = {0};
	uint32_t		value = 0;
	SYSTEM_STATUS	ret_sys_status = SYSTEMCONFIG_STATUS_NOT_OK;


	EPGE_DBG(("NATDROIDCONFIG_natGetIntegerValue -- Entry"));

	if((jSectionName != NULL) && (jKeyName != NULL))
	{
		JavaStringToUTF8ByteArray(env, jSectionName, section_name, DROID_CFG_SECTION_NAME_LEN);
		JavaStringToUTF8ByteArray(env, jKeyName, key_name, DROID_CFG_KEY_NAME_LEN);

		EPGE_DBG(("NATDROIDCONFIG_natGetIntegerValue, droid_cfg_handle:[0x%x], section_name:[%s], key_name:[%s]",
										droid_cfg_handle, section_name, key_name));

		ret_sys_status = SYSTEMCONFIG_GetIntegerValue(droid_cfg_handle,
													section_name,
													key_name,
													&value);
		if(ret_sys_status != SYSTEMCONFIG_STATUS_OK )
		{
			EPGE_DBG(("NATDROIDCONFIG_natGetIntegerValue, SYSTEMCONFIG_GetIntegerValue .. failed, ret_sys_status:[0x%x] value[%u]",
													ret_sys_status, value));
			/* Need to reset the value on error case */
			value = 0;
		}
		else
		{
			EPGE_DBG(("NATDROIDCONFIG_natGetIntegerValue, value:[%d], ret_sys_status:[0x%x]",
													value, ret_sys_status));
		}
	}
	else
	{
		EPGE_DBG(("NATDROIDCONFIG_natGetIntegerValue, jSectionName or jKeyName are invalid"));
	}

	EPGE_DBG(("NATDROIDCONFIG_natGetIntegerValue, value:[%d] -- Exit", value));
	
	return (value);
}


NATEXPORT jint NATCALL NATDROIDCONFIG_natCloseDroidCfgFile(NatEnv *env, 
														jclass thisClass)
{
	jint			jStatus = JNI_ERROR;
	SYSTEM_STATUS	ret_sys_status = SYSTEMCONFIG_STATUS_NOT_OK;

    EPGE_DBG(("NATDROIDCONFIG_natCloseDroidCfgFile -- Entry"));

	if((droid_cfg_handle != SYSTEMCONFIG_HANDLE_INVALID) || (droid_cfg_handle != NULL))
	{
		EPGE_DBG(("NATDROIDCONFIG_natCloseDroidCfgFile droid_cfg_handle:[0x%x]", droid_cfg_handle));
		 
		ret_sys_status = SYSTEMCONFIG_CloseFile(droid_cfg_handle);
		if(ret_sys_status ==  SYSTEMCONFIG_STATUS_OK)
		{
			jStatus = JNI_OK;
		}
		else
		{
			EPGE_DBG(("NATDROIDCONFIG_natCloseDroidCfgFile, ret_sys_status:[0x%x], droid_cfg_handle:[0x%x]", 
										ret_sys_status, droid_cfg_handle)); 
		}
	}

	EPGE_DBG(("NATDROIDCONFIG_natOpenDroidCfgFile, jStatus:[%d]", jStatus));

	return (jStatus);
}

