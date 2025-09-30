/*
Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#include <string.h>
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "pan_params.h"
#include "rg_conf_entries.h"
#include "mt_cwmp.h"
#include "cwmp_soap_strings.h"
#include "cwmp_soap_encoder.h"
#include "pan_common.h"

#include "pan_cmd_reboot_reset.h"
#include "tr069_rpc_common.h"

typedef struct X_NDS_COM_RESET_Command_Tag 
{
	char* name;
	PAN_CMD_ResetOptions defaultOption;
} X_NDS_COM_RESET_Command;

void *X_NDS_COM_RESET_Handler(void *context, xml_t **args,cwmp_session_t *sess)
{
	char *command_key = NULL;
	char *command = NULL;
	char *restorePoint = NULL;
	set_t **set;
	xml_t *response = xml_alloc(CWMP_NS("X_NDS_COM_ResetResponse"));

	X_NDS_COM_RESET_Command known_cmd[] = {
		{ "FormatDisk", { PAN_CMD_RESET_FLAG_DISK_FORMAT } },
		{ "FactoryReset", { PAN_CMD_RESET_FLAG_DISK_FORMAT | PAN_CMD_RESET_FLAG_LOCAL_SETTINGS } },
		{ "FactoryResetRetainingRecordings", { PAN_CMD_RESET_FLAG_LOCAL_SETTINGS } },
		{ NULL, { 0 } } };

										  
	X_NDS_COM_RESET_Command *cmd_it;
	bool processCommand = true;

	PANOS_DECLARE_FUNCTION("X_NDS_COM_RESET_Handler");

	/* get the command type to get */
	command 		= xml_get_str( args, "CommandType"  );
	command_key 	= xml_get_str( args, "CommandKey"   );
	restorePoint = xml_get_str( args, "RestorePoint" );

	PANOS_LOG_INFO( "Receive X_NDS_COM_RESET with, command=%s; restorePoint=%s", command, restorePoint );

	PAN_CMD_ResetOptions resetOption;

	if (!strncmp(command, "Bootlog", strlen("Bootlog")))
	{
		FILE * bootlogFlagFile;
		if (PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_BOOTLOG_FULL_FILE_NAME) == NULL)
		{
			(void)cwmp_soap_encode_fault(&response, CWMP_ERR_INVALID_ARGS, NULL ); /* 9003 */
		}
		else {
			PANOS_LOG_INFO("Reboot initiated for bootlog. Bootlag trigger path=%s", PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_BOOTLOG_FULL_FILE_NAME)->ds.string);
			bootlogFlagFile = fopen(PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_BOOTLOG_FULL_FILE_NAME)->ds.string.buf, "w");
			if (bootlogFlagFile == NULL)
			{
				(void)cwmp_soap_encode_fault(&response, CWMP_ERR_INVALID_ARGS, NULL ); /* 9003 */
			}
			else
			{
				fclose(bootlogFlagFile);
				mt_cwmp_reboot_requested(context);
			}
		}
	}
	else
	{
		for ( cmd_it = known_cmd; cmd_it->name != NULL; ++cmd_it )
		{
			/* NOTE: The +1 is to also compare the NULL and elimnate cases that the command is a substring of other command */
			if ( 0 == strncmp( command, cmd_it->name, strlen( cmd_it->name ) + 1 ) )
			{

				resetOption.flags = cmd_it->defaultOption.flags;
				break;
			}
		}


		if ( cmd_it->name == NULL )
		{
			/* The received command is not supported */
			(void)cwmp_soap_encode_fault(&response, CWMP_ERR_INVALID_ARGS, NULL ); /* 9003 */
			processCommand = false;
		}

		if (processCommand)
		{
			if ( ( resetOption.flags & PAN_CMD_RESET_FLAG_LOCAL_SETTINGS ) &&
					( 0 == strcmp( restorePoint, "Default" ) ) )
			{
				resetOption.flags |= PAN_CMD_RESET_FLAG_REMOTE_SETTINGS;
			}

			set = set_set(rg_conf, Scwmp "/" Snext_boot_events);
			set = set_index_add(set, SET_IDX_ADD_AUTO);
			(void)set_set_path_int(set, Scode, X_NDS_COM_RESET_EVENT);
			(void)set_set_path_str(set, Skey, command_key);

			/* SAVE the Snext_command_events persistently in pan_persistent.cfg to be save for the inform of the next reboot */
			(void)PAN_CONF_SaveConf();

			/* command string will be freed by CWMP */
			mt_cwmp_factory_reset_requested(context, &resetOption );
		}
	}
	cwmp_session_method_return(sess, response);
	return NULL;
}

