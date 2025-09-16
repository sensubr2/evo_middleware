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

/** @addtogroup config_mgr_port_fusion config_mgr_port_fusion
 * @{
 */
/**
 *
 * @file   config_mgr_port_fusion.c
 * @author Keren Tal
 * @date   Sun May 24 18:04:46 2009
 *
 * @brief
 *
 *
 */

/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_xdebug.h"
#include "ms_port.h"        /* for MS_PRINT */
#include "config_mgr.h"
#include "msm_common.h"     /* MSM_STATUS_OK */
#include "systemconfig.h"   /* Fusion system config file */

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CONFIG_MGR_FILE_ID, "CONFIG_MGR");

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define MS_CONFIG_FILENAME 		"fusion_ms.cfg"
#define SYSTEM_COMMON_CONFIG_FILENAME 	"systemcommon.cfg"
#define MS_CONFIG_FILE_SECTION 		"MS_SYSTEMCONFIG_SECTION"

static SYSTEMCONFIG_HANDLE  MsConfigFileHandle = SYSTEMCONFIG_HANDLE_INVALID;
static SYSTEMCONFIG_HANDLE  SystemCommonConfigFileHandle = SYSTEMCONFIG_HANDLE_INVALID;

typedef struct _CONFIG_VAR_MAPPING
{
    char* config_var_name;
    char* mapped_config_var_name;
    char* config_file_name;
    char* config_file_section_name;

}CONFIG_VAR_MAPPING;


/*
some vars are taken from cfg files other than MS.CFG [system comong cfg file for instance].
this array holds all this special vars and mapping to the appropriate files, sections and names
*/
/*#ifndef MS_TEST_HOOKS_ENABLED */
static CONFIG_VAR_MAPPING ConfigVariableMappings[] =
{
    //{"MaxItems",                  "MAX_CONCURRENT_CONNECTIONS",SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MaxPlaybacksToNetwork",     "MAX_PLAYBACKS_TO_NETWORK",  SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MaxLiveToNetwork",          "MAX_LIVE_TO_NETWORK",       SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MaxLocalRecordings",        "MAX_LOCAL_RECORDINGS",      SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MaxLocalPlaybacks",         "MAX_LOCAL_PLAYBACKS",       SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MAX_SUBSTITUTED_PLAYBACKS", "MAX_SUBSTITUTED_PLAYBACKS", SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MaxStreamsFromNetwork",     "MAX_STREAM_FROM_NETWORK",   SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MaxUDPClients",             "MAX_MP2TS_IP_CAPTURE",      SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"MaxTranscodePlaybacksToNetwork", "MAX_TRANSCODINGS",     SYSTEM_COMMON_CONFIG_FILENAME, "MAX_MEDIA_CONNECTIONS"},
    {"NffPortNumber",             "NFF_PORT_NUMBER",           SYSTEM_COMMON_CONFIG_FILENAME, "NETWORK_STREAMING"    },
    {"NffPath",                   "NFF_PATH",                  SYSTEM_COMMON_CONFIG_FILENAME, "NETWORK_STREAMING"    },
    {"MsSsPortNumber",            "MS_SS_PORT_NUMBER",         SYSTEM_COMMON_CONFIG_FILENAME, "NETWORK_STREAMING"    },
    {"MsSsPath",                  "MS_SS_PATH",                SYSTEM_COMMON_CONFIG_FILENAME, "NETWORK_STREAMING"    },
    {"MsHttpPortNumber",          "HTTP_PORT_NUMBER",          SYSTEM_COMMON_CONFIG_FILENAME, "NETWORK_STREAMING"    },
    {"MsStreamingPath",           "STREAMING_PATH",            SYSTEM_COMMON_CONFIG_FILENAME, "NETWORK_STREAMING"    },
    {"MsmLicenseId",              "msm_license_id",            SYSTEM_COMMON_CONFIG_FILENAME, "MSM_LICENSE_ID"       },
    {"MsTranscodingUriPath",      "TRANSCODE_URI_PATH",        SYSTEM_COMMON_CONFIG_FILENAME, "TRANSCODING"          },
    {"MsTranscodingPortNumber",   "TRANSCODE_PORT_NUMBER",     SYSTEM_COMMON_CONFIG_FILENAME, "TRANSCODING"          },
};
/*
#else
*/
/*
  @hack since we dont have all this config file params in the system common cfg file yet we use this hijack
  so we will take all values from the regular config file
*/
/*
static CONFIG_VAR_MAPPING ConfigVariableMappings[] =
{
};
#endif */ /*MS_TEST_HOOKS_ENABLED  */

#ifndef CONFIG_FILE
#error "cannot use config mgr port to fusion together with file to memory! use MS_PORT_CONFIG_MGR=ms!"
#endif /* CONFIG_FILE */

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

static XBOOL 	IsSystemConfigFileVar(_in_ const  char* var_name);

static void GetSystemVarMappingEntry(
    _in_ const char*   		p_var_name,
    _out_ CONFIG_VAR_MAPPING** 	pp_system_var_entry);

static void GetConfigVariableParameters(
    _in_  const char*  		p_input_var_name,
    _out_ const char** 		pp_output_var_name,
    _out_ SYSTEMCONFIG_HANDLE*  p_config_file_handle,
    _out_ char**                pp_config_file_section);

static MS_STATUS OpenConfigFile(
    _in_  const char* 		config_file_name,
    _out_ SYSTEMCONFIG_HANDLE*  p_config_file_handle);

static MS_STATUS CloseConfigFile(
    _in_ SYSTEMCONFIG_HANDLE* 	p_config_file_handle,
    _in_ const char* 		config_file_name);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/
/*===========================================================================*/
static MS_STATUS OpenConfigFile(
    _in_  const char* 			config_file_name,
    _out_ SYSTEMCONFIG_HANDLE*    	p_config_file_handle)

{
    XDEBUG_DEFINE_FUNC_INFO("OpenConfigFile");

    MS_STATUS           ms_status = MS_STATUS_OK;
    SYSTEM_STATUS	file_stat = MSM_STATUS_OK;

    if (SYSTEMCONFIG_HANDLE_INVALID != *p_config_file_handle)
    {
	XDEBUG_ERR1_1("Config handle already allocated = %d!", *p_config_file_handle);
	MS_ASSERT_ZERO("Config file already allocated!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* Open config file */
    file_stat = SYSTEMCONFIG_OpenFile(config_file_name, p_config_file_handle);

    if (!SYSTEM_STATUS_IS_OK(file_stat))
    {
	XDEBUG_ERR1_1("Failed to open config file %s!", config_file_name);
	MS_ASSERT_ZERO("Failed to open config file!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_Init");

    MS_STATUS           ms_status = MS_STATUS_OK;
    char                MsCfgFileVersion[CONFIG_MGR_VERSION_LENGTH];
    XULONG              unused_string_variable_length = 0 ;

    /* open config files  */
    ms_status = OpenConfigFile(MS_CONFIG_FILENAME,
			       &MsConfigFileHandle);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = OpenConfigFile(SYSTEM_COMMON_CONFIG_FILENAME,
			       &SystemCommonConfigFileHandle);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueStr("MsCfgFileVersion",
				       CONFIG_MGR_VERSION_LENGTH,
				       MsCfgFileVersion,
				       &unused_string_variable_length);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    MS_PRINT(("%s file version=%s. MsConfigFileHandle=0x%x\n",
	      MS_CONFIG_FILENAME,
	      MsCfgFileVersion,
	      MsConfigFileHandle));
    MS_PRINT(("%s file  SystemCommonConfigFileHandle=0x%x\n",
	      SYSTEM_COMMON_CONFIG_FILENAME,
	      SystemCommonConfigFileHandle));

XDEBUG_EXIT_POINT:
    return ms_status;
}
/*===========================================================================*/


static MS_STATUS CloseConfigFile(
    _in_ SYSTEMCONFIG_HANDLE* 	p_config_file_handle,
    _in_ const char* 			config_file_name)
{
    XDEBUG_DEFINE_FUNC_INFO("CloseConfigFile");

    SYSTEM_STATUS	file_stat = MSM_STATUS_OK;
    MS_STATUS           ms_status = MS_STATUS_OK;
    /*close config file handle */
    if (SYSTEMCONFIG_HANDLE_INVALID == *p_config_file_handle)
    {
	XDEBUG_ERR1_0("Config handle Invalid!");
	MS_XERR_AB(SYSTEMCONFIG_HANDLE_INVALID != *p_config_file_handle);
    }

    MS_PRINT(("Terminate config file %s handle=0x%x\n",
	      config_file_name,
	      *p_config_file_handle));

    file_stat = SYSTEMCONFIG_CloseFile(*p_config_file_handle);

    /* in any case, invalidate the config file handle */
    *p_config_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (!SYSTEM_STATUS_IS_OK(file_stat))
    {
	XDEBUG_ERR1_1("Failed to close config file %s!", config_file_name);
	MS_XERR_AB(SYSTEM_STATUS_IS_OK(file_stat));
    }

XDEBUG_EXIT_POINT:
    return ms_status;

}
/*===========================================================================*/
PUBFUNC void CONFIG_MGR_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_Term");

    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = CloseConfigFile(&MsConfigFileHandle,
				MS_CONFIG_FILENAME);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CloseConfigFile(&SystemCommonConfigFileHandle,
				SYSTEM_COMMON_CONFIG_FILENAME);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueStr(
    _in_  const char *p_variable_name,
    _in_  XULONG      buffer_str_len,
    _out_ char       *p_variable_value,
    _out_ XULONG     *p_actual_length)
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueStr");

    MS_STATUS           ms_status 	      = MS_STATUS_OK;
    SYSTEM_STATUS	file_stat 	      = MSM_STATUS_OK;
    const char* 	p_output_var_name     = NULL;
    SYSTEMCONFIG_HANDLE config_file_handle    = SYSTEMCONFIG_HANDLE_INVALID;
    char*               p_config_file_section = NULL;

    /* check which config file, section and var name to use in the mapping array  */
    GetConfigVariableParameters(p_variable_name,
				&p_output_var_name,
				&config_file_handle,
				&p_config_file_section);

    XDEBUG_TRACE1_4("Asked to read variable %s.Parameters for read are file=%s section=%s name=%s (after mapping the var name)",
		    p_variable_name,
		    (config_file_handle == MsConfigFileHandle) ? MS_CONFIG_FILENAME:SYSTEM_COMMON_CONFIG_FILENAME,
		    p_config_file_section,
		    p_output_var_name);

    *p_variable_value = 0;

    if (SYSTEMCONFIG_HANDLE_INVALID == config_file_handle)
    {
 	XDEBUG_ERR1_1("Failed to get var %s, Config handle Invalid",
		      p_variable_name);
	MS_ASSERT_ZERO("Config handle Invalid!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    file_stat = SYSTEMCONFIG_GetStringValue(config_file_handle,
					    p_config_file_section,
					    p_output_var_name,
					    (uint32_t *)&buffer_str_len,
					    p_variable_value);
    if (!SYSTEM_STATUS_IS_OK(file_stat))
    {
	XDEBUG_ERR1_1("Failed to get string var %s from config file!", p_variable_name);
	MS_ASSERT_ZERO("Failed to get string var from config file!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    *p_actual_length = buffer_str_len ;

    XDEBUG_TRACE1_3("%s=[%s] (len=%d)",
		    p_variable_name,
		    p_variable_value,
		    buffer_str_len);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueSignedInt32(
    _in_  const char *p_variable_name,
    _out_ XLONG      *p_variable_value)
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueSignedInt32");

    MS_STATUS           ms_status = MS_STATUS_OK;
    SYSTEM_STATUS	file_stat = MSM_STATUS_OK;
    const char*		p_output_var_name     = NULL;
    SYSTEMCONFIG_HANDLE config_file_handle    = SYSTEMCONFIG_HANDLE_INVALID;
    char*               p_config_file_section = NULL;

    /* check which config file, section and var name to use in the mapping array  */
    GetConfigVariableParameters(p_variable_name,
				&p_output_var_name,
				&config_file_handle,
				&p_config_file_section);

    XDEBUG_TRACE1_4("Asked to read variable %s.Parameters for read are file=%s section=%s name=%s (after mapping the var name)",
		    p_variable_name,
		    (config_file_handle == MsConfigFileHandle) ? MS_CONFIG_FILENAME:SYSTEM_COMMON_CONFIG_FILENAME,
		    p_config_file_section,
		    p_output_var_name);

    *p_variable_value = 0;

    if (SYSTEMCONFIG_HANDLE_INVALID == config_file_handle)
    {
 	XDEBUG_ERR1_1("Failed to get var %s, Config handle Invalid",
		      p_variable_name);
	MS_ASSERT_ZERO("Config handle Invalid!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    file_stat =  SYSTEMCONFIG_GetIntegerValue(config_file_handle,
					      p_config_file_section,
					      p_output_var_name,
					      (uint32_t *)p_variable_value);
    if (!SYSTEM_STATUS_IS_OK(file_stat))
    {
	XDEBUG_ERR1_2("Failed to get integer var %s from config file! status = %d. Setting value to 0", p_variable_name, file_stat);
	MS_ASSERT_ZERO("Failed to get integer var from config file!");
	/*XERR_RAISE(ms_status, MS_STATUS_ERROR);*/
	*(uint32_t *)p_variable_value = 0;
    }

    XDEBUG_TRACE1_2("%s=[%d]",
		    p_variable_name,
		    *p_variable_value);

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueUnsignedInt32(
    _in_ const char *p_variable_name,
    _out_ XULONG    *p_variable_value)
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueUnsignedInt32");

    MS_STATUS           ms_status = MS_STATUS_OK;
    XLONG               temp_value = 0;

    ms_status = CONFIG_MGR_GetValueSignedInt32(p_variable_name,
					       &temp_value);

    if (temp_value < 0)
    {
	*p_variable_value = 0;
	XDEBUG_ERR1_1("Failed to get unsigned int var %s from config file, got signed value!! Setting it to 0",
		      p_variable_name);
	MS_ASSERT_ZERO("Failed to get unsigned int var from config file, got signed value!!");
	/*XERR_RAISE(ms_status, MS_STATUS_ERROR);*/
	temp_value = 0;
    }

    *p_variable_value = (XULONG)temp_value;

/*XDEBUG_EXIT_POINT:*/
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS CONFIG_MGR_GetValueBool(
    _in_  const char *p_variable_name,
    _out_ XBOOL      *p_variable_value)
{
    XDEBUG_DEFINE_FUNC_INFO("CONFIG_MGR_GetValueBool");

    MS_STATUS           ms_status 	      = MS_STATUS_OK;
    SYSTEM_STATUS	file_stat 	      = MSM_STATUS_OK;
    bool                temp_value 	      = false;
    const char* 	p_output_var_name     = NULL;
    SYSTEMCONFIG_HANDLE config_file_handle    = SYSTEMCONFIG_HANDLE_INVALID;
    char*               p_config_file_section = NULL;

    /* check which config file, section and var name to use in the mapping array  */
    GetConfigVariableParameters(p_variable_name,
				&p_output_var_name,
				&config_file_handle,
				&p_config_file_section);

    XDEBUG_TRACE1_4("Asked to read variable %s.Parameters for read are file=%s section=%s name=%s (after mapping the var name)",
		    p_variable_name,
		    (config_file_handle == MsConfigFileHandle) ? MS_CONFIG_FILENAME:SYSTEM_COMMON_CONFIG_FILENAME,
		    p_config_file_section,
		    p_output_var_name);

    *p_variable_value = XFALSE;

    if (SYSTEMCONFIG_HANDLE_INVALID == config_file_handle)
    {
 	XDEBUG_ERR1_1("Failed to get var %s, Config handle Invalid",
		      p_variable_name);
	MS_ASSERT_ZERO("Config handle Invalid!");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    file_stat = SYSTEMCONFIG_GetBooleanValue(config_file_handle,
					     p_config_file_section,
					     p_output_var_name,
					     &temp_value);
    if (!SYSTEM_STATUS_IS_OK(file_stat))
    {
	XDEBUG_ERR1_1("Failed to get bool var %s from config file! Setting it to false", p_variable_name);
	MS_ASSERT_ZERO("Failed to get bool var from config file!");
	/*XERR_RAISE(ms_status, MS_STATUS_ERROR);*/
	temp_value = false;
    }

    if (temp_value == true)
    {
	*p_variable_value = XTRUE;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}


static XBOOL IsSystemConfigFileVar(_in_ const char* p_var_name)
{
    int i = 0;
    for(i=0; i<(sizeof(ConfigVariableMappings)/sizeof(CONFIG_VAR_MAPPING)); i++)
    {
	if(strcmp(ConfigVariableMappings[i].config_var_name,p_var_name) == 0)
	{
	    return XTRUE;
	}
    }
    return XFALSE;
}


static void GetSystemVarMappingEntry(
    _in_ const char*   		p_var_name,
    _out_ CONFIG_VAR_MAPPING** 	pp_cfg_var_entry)
{
    int i = 0;
    *pp_cfg_var_entry = NULL;

    for(i=0; i<(sizeof(ConfigVariableMappings)/sizeof(CONFIG_VAR_MAPPING)); i++)
    {
	if(strcmp(ConfigVariableMappings[i].config_var_name, p_var_name) == 0)
	{
	    *pp_cfg_var_entry =  &ConfigVariableMappings[i];
	}
    }
}

static void  GetConfigVariableParameters(
    _in_  const char*  			p_input_var_name,
    _out_ const char** 			pp_output_var_name,
    _out_ SYSTEMCONFIG_HANDLE*    	p_config_file_handle,
    _out_ char**                        pp_config_file_section)
{
    XDEBUG_DEFINE_FUNC_INFO("GetConfigVariableParameters");

    CONFIG_VAR_MAPPING* 	p_cfg_var_entry = NULL;
    ;

    if(IsSystemConfigFileVar(p_input_var_name)==XTRUE)
    {
	GetSystemVarMappingEntry(p_input_var_name,&p_cfg_var_entry);
	*pp_output_var_name = p_cfg_var_entry->mapped_config_var_name;
	*pp_config_file_section = p_cfg_var_entry->config_file_section_name;

	MS_ASSERT(p_cfg_var_entry->config_file_name != NULL);
	/* Set appropriate handle according to cfg file name */
	if(strcmp(p_cfg_var_entry->config_file_name, SYSTEM_COMMON_CONFIG_FILENAME) == 0)
	{
	    *p_config_file_handle = SystemCommonConfigFileHandle;
	}
	else if(strcmp(p_cfg_var_entry->config_file_name, MS_CONFIG_FILENAME) == 0)
	{
	    *p_config_file_handle = MsConfigFileHandle;
	}
	else
	{
	    XDEBUG_ERR1_1("config_file_name = %s is not supported yet",p_cfg_var_entry->config_file_name);
	    *p_config_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	}
    }
    else /* use regular ms config file and section withoout changing the name */
    {
	*pp_output_var_name = p_input_var_name;
	*p_config_file_handle = MsConfigFileHandle;
	*pp_config_file_section = MS_CONFIG_FILE_SECTION;
    }
}

/** @} end addtogroup config_mgr_port_fusion
 */
