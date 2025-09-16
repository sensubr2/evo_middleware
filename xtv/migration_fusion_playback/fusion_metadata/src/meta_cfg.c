/*
   Copyright (c) NDS Limited 2005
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
#include "meta_cfg.h"
#include "meta_utl.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemconfig_common.h"

#include <string.h> /* for strncpy */

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_CFG_FILE_ID, "META_CFG");

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define META_CONFIG_FILENAME 			"fusion_mdi.cfg"
#define SYSTEM_COMMON_CONFIG_FILENAME	"systemcommon.cfg"

SYSTEMCONFIG_HANDLE  MetaConfigFileHandle 			= SYSTEMCONFIG_HANDLE_INVALID;
SYSTEMCONFIG_HANDLE  SystemCommonConfigFileHandle	= SYSTEMCONFIG_HANDLE_INVALID;

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static META_STATUS getConfigHandleBySectionName(const char 			*pSectionName,
												SYSTEMCONFIG_HANDLE	*pConfigHandle);

static META_STATUS term(SYSTEMCONFIG_HANDLE  configFileHandle);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*===========================================================================*/
META_STATUS MetaCfgInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaCfgInit");

    META_STATUS           	metaStatus;
    SYSTEM_STATUS			sysStatus;

	metaStatus 	= META_SUCCESS;

	if	(	(SYSTEMCONFIG_HANDLE_INVALID != MetaConfigFileHandle)
		||	(SYSTEMCONFIG_HANDLE_INVALID != SystemCommonConfigFileHandle))
	{
		META_PRINT_ERROR_2("Config handle already allocated. mdi=0x%p, systemCommon=0x%p",
							MetaConfigFileHandle,
							SystemCommonConfigFileHandle);
		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		/* Open mdi config file */
		sysStatus = SYSTEMCONFIG_OpenFile(META_CONFIG_FILENAME, &MetaConfigFileHandle);

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			META_PRINT_ERROR_1("Failed to open config file %s!", META_CONFIG_FILENAME);
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/* Open system config file */
		sysStatus = SYSTEMCONFIG_OpenFile(SYSTEM_COMMON_CONFIG_FILENAME, &SystemCommonConfigFileHandle);

		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			META_PRINT_ERROR_1("Failed to open config file %s!", SYSTEM_COMMON_CONFIG_FILENAME);
			metaStatus = META_FAILURE;
		}
	}
    return (metaStatus);
}

/*===========================================================================*/
void MetaCfgTerm(void)
{
	META_DEBUG_DEFINE_FUNC("MetaCfgTerm");

    META_STATUS metaStatus;

	metaStatus = term (MetaConfigFileHandle);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("Failed to term mdi configHandle");
	}

	metaStatus = term (SystemCommonConfigFileHandle);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("Failed to term SystemCommon configHandle");
	}

    return;
}

/*===========================================================================*/
META_STATUS MetaCfgGetValueStr(
    _in_  const char *pSectionName,
    _in_  const char *pVariableName,
    _out_ char       *pVariableValue,
    _in_  XULONG      bufferStrLen)
{
	META_DEBUG_DEFINE_FUNC("MetaConfigGetValueStr");

    META_STATUS			metaStatus;
    SYSTEM_STATUS		sysStatus;
	SYSTEMCONFIG_HANDLE	configHandle;

    *pVariableValue 	= 0;
	metaStatus 			= META_SUCCESS;

	metaStatus = getConfigHandleBySectionName(pSectionName, &configHandle);

    if (metaStatus != META_SUCCESS)
    {
		META_PRINT_ERROR_1("getConfigHandleBySectionName failed. section name is %s", pSectionName);
    }
	else
	{
    	sysStatus = SYSTEMCONFIG_GetStringValue(configHandle,
											    pSectionName,
											    pVariableName,
											    (uint32_t *)&bufferStrLen,
											    pVariableValue);
	    if (!SYSTEM_STATUS_IS_OK(sysStatus))
	    {
			META_PRINT_ERROR_3("Failed call to SYSTEMCONFIG_GetStringValue for section %s "
								"variable %s , error 0x%x",
								pSectionName,
								pVariableName,
								sysStatus);
			metaStatus = META_FAILURE;
	    }
	}

	if (metaStatus == META_SUCCESS)
	{
	    META_PRINT_TRACE_4("%s %s=[%s] (len=%d)",
			    pSectionName,
			    pVariableName,
			    pVariableValue,
			    bufferStrLen);
	}

    return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaCfgGetValueSignedInt32(
    _in_  const char *pSectionName,
    _in_  const char *pVariableName,
    _out_ XLONG      *pVariableValue)
{
	META_DEBUG_DEFINE_FUNC("MetaCfgGetValueSignedInt32");

    META_STATUS			metaStatus;
    SYSTEM_STATUS		sysStatus;
	SYSTEMCONFIG_HANDLE	configHandle;

    *pVariableValue = 0;
	metaStatus 		= META_SUCCESS;

	metaStatus = getConfigHandleBySectionName(pSectionName, &configHandle);

    if (metaStatus != META_SUCCESS)
    {
		META_PRINT_ERROR_1("getConfigHandleBySectionName failed. section name is %s", pSectionName);
    }
	else
	{

	    sysStatus =  SYSTEMCONFIG_GetIntegerValue(configHandle,
											      pSectionName,
											      pVariableName,
											      (uint32_t *)pVariableValue);
	    if (!SYSTEM_STATUS_IS_OK(sysStatus))
	    {
			META_PRINT_ERROR_3("Failed call to SYSTEMCONFIG_GetIntegerValue for section %s "
								"variable %s , error 0x%x",
								pSectionName,
								pVariableName,
								sysStatus);
			metaStatus = META_FAILURE;
	    }
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_TRACE_3("%s %s=[%d]",
				pSectionName,
				pVariableName,
				*pVariableValue);
	}
	else
	{
		META_PRINT_WARN_2("can't find value for %s at section %s setting in to be 0. returning success",
				pSectionName,
				pVariableName);

		*pVariableValue = 0;
		metaStatus = META_SUCCESS;
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaCfgGetValueUnsignedInt32(
    _in_  const char *pSectionName,
    _in_ const char *pVariableName,
    _out_ XULONG    *pVariableValue)
{
	META_DEBUG_DEFINE_FUNC("MetaCfgGetValueUnsignedInt32");

    META_STATUS	metaStatus;
    XLONG		tempValue;

	metaStatus 	= META_SUCCESS;
	tempValue 	= 0;

    metaStatus = MetaCfgGetValueSignedInt32(pSectionName,
											pVariableName,
					       					&tempValue);
	if (metaStatus == META_SUCCESS)
	{
	    if (tempValue < 0)
	    {
			*pVariableValue = 0U;
			META_PRINT_ERROR_1("Failed to get unsigned int var %s from config file, got signed value!!",
				      pVariableName);
			metaStatus = META_FAILURE;
	    }
		else
		{
		    *pVariableValue = (XULONG)tempValue;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_TRACE_3("%s %s=[%d]",
				pSectionName,
				pVariableName,
				*pVariableValue);
	}
	else
	{
		META_PRINT_WARN_2("can't find value for %s at section %s setting in to be 0. returning success",
				pSectionName,
				pVariableName);

		*pVariableValue = 0u;
		metaStatus = META_SUCCESS;
	}

    return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaCfgGetValueBool(
	    _in_  const char	*pSectionName,
	    _in_  const char	*pVariableName,
	    _out_ XBOOL			*pVariableValue)
{
	META_DEBUG_DEFINE_FUNC("MetaCfgGetValueBool");

    META_STATUS			metaStatus;
    SYSTEM_STATUS		sysStatus;
    bool				tempValue;
	SYSTEMCONFIG_HANDLE	configHandle;

    *pVariableValue = XFALSE;
	metaStatus 		= META_SUCCESS;
	tempValue 		= false;

	metaStatus = getConfigHandleBySectionName(pSectionName, &configHandle);

    if (metaStatus != META_SUCCESS)
    {
		META_PRINT_ERROR_1("getConfigHandleBySectionName failed. section name is %s", pSectionName);
    }
	else
	{
		sysStatus = SYSTEMCONFIG_GetBooleanValue(configHandle,
												 pSectionName,
												 pVariableName,
												 &tempValue);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			META_PRINT_ERROR_3("Failed call to SYSTEMCONFIG_GetBooleanValue for section %s "
								"variable %s , error 0x%x",
								pSectionName,
								pVariableName,
								sysStatus);
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
	    if (tempValue == true)
	    {
			*pVariableValue = XTRUE;
	    }
		else
		{
			*pVariableValue = XFALSE;
		}

		META_PRINT_TRACE_3("%s %s=[%s]",
			pSectionName,
			pVariableName,
			(*pVariableValue == XTRUE)?"TRUE":"FALSE");
	}
    return (metaStatus);
}

/******************************************************************************
 *
 * getConfigHandleBySectionName -- get config handle according to the section name
 *
 * NOTE: This function needs to be updated evrey time we want to supoort a new section.
 *		Assuming that there is no section name that is used in two files
 *
 * INPUTS
 *		pSectionName			section name
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pConfigHandle			-> config handle
 *
 ******************************************************************************/
static META_STATUS getConfigHandleBySectionName(const char 			*pSectionName,
												SYSTEMCONFIG_HANDLE	*pConfigHandle)
{
	META_DEBUG_DEFINE_FUNC("getConfigHandleBySectionName");

	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	if (strcmp(pSectionName, MDI_CONFIGURATION_SECTION_NAME)==0)
	{
		if (MetaConfigFileHandle != SYSTEMCONFIG_HANDLE_INVALID)
		{
			*pConfigHandle = MetaConfigFileHandle;
		}
		else
		{
			META_PRINT_ERROR_0("mdi config handle Invalid!");
			metaStatus = META_FAILURE;
		}
	}
	else if (	(strcmp(pSectionName, SYSTEM_COMMON_MAX_MEDIA_CONNECTIONS_SECTION_NAME)==0)
			||	(strcmp(pSectionName, SYSTEM_COMMON_IP_CLIENTS_SECTION_NAME)==0))
	{
		if (SystemCommonConfigFileHandle != SYSTEMCONFIG_HANDLE_INVALID)
		{
			*pConfigHandle = SystemCommonConfigFileHandle ;
		}
		else
		{
			META_PRINT_ERROR_0("systemCommon config handle Invalid!");
			metaStatus = META_FAILURE;
		}
	}
	else
	{
		META_PRINT_ERROR_1("no systemCommon config handle found for section %s", pSectionName);
		metaStatus = META_FAILURE;
	}

	return metaStatus;
}

/******************************************************************************
 *
 * term -- terminate config handle closing the config fle
 *
 *
 * INPUTS
 *		configFileHandle		the config handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS term(SYSTEMCONFIG_HANDLE  configFileHandle)
{
	META_DEBUG_DEFINE_FUNC("term");

    SYSTEM_STATUS	sysStatus;
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

    if (SYSTEMCONFIG_HANDLE_INVALID == configFileHandle)
    {
		META_PRINT_ERROR_0("Config handle Invalid!");
		metaStatus = META_FAILURE;
    }
    else
    {
    	META_PRINT_DEBUG_1("Terminate MetaConfigFileHandle=0x%p\n",
	      configFileHandle);

    	sysStatus = SYSTEMCONFIG_CloseFile(configFileHandle);

	    /* in any case, invalidate the config file handle */
	    configFileHandle = SYSTEMCONFIG_HANDLE_INVALID;

	    if (!SYSTEM_STATUS_IS_OK(sysStatus))
	    {
			META_PRINT_ERROR_1("Failed to close config file. error 0x%x", sysStatus);
			metaStatus = META_FAILURE;
	    }
    }

    return metaStatus;
}


