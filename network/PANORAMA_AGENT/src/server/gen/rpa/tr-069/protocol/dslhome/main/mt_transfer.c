/*
		Copyright (c) NDS Limited 2013

		P R O P R I E T A R Y & C O N F I D E N T I A L

		The copyright of this code and related documentation together with
		any other associated intellectual property rights are vested in
		NDS Limited and may not be used except in accordance with the terms
		of the licence that you have entered into with NDS Limited.
		Use of this material without an express licence from NDS Limited
		shall be an infringement of copyright and any other intellectual
		property rights that may be incorporated with this material.
*/

#include "../cwmp_session.h"
#include "../cwmp_soap_strings.h"
#include "../cwmp_soap_encoder.h"
#include "mt_cwmp.h"
#include "mt_transfer.h"
#include "mt_cwmp_utils.h"
#include <sys/stat.h>
#include <sys/types.h>

#include "str.h"
#include "set.h"
#include "event.h"
#include "pan_mt.h"

#include "tr069_cfg.h"
#include "ftf.h"
#include "libpan.h"
#include "pan_common.h"

typedef struct transfer_fault_tag {
    struct transfer_fault_tag *next;
    char *command_key;
    int fault_code;
    char *fault_str;
} transfer_fault_t;

struct mt_cwmp_transfer_tag {
	void *context;
	mt_cwmp_transfer_cb_t *cb;
	transfer_fault_t *faults;
    transfer_fault_t *last_fault_sent;
    int last_result_sent; /* index in rg_conf of last result sent */
};

static void transfer_fault_add(transfer_fault_t **faults, char *command_key, cwmp_error_code_t err_code, char *err_str);
static void transfer_fault_delete(transfer_fault_t **faults, transfer_fault_t *fault);
static xml_t *create_transfer_complete_message(char *command_key, int fault_code, char *fault_str, time_t start_time, time_t complete_time);
static void mt_cwmp_send_next_fault_result(mt_cwmp_transfer_t *transfer, cwmp_session_t *sess);
static void mt_cwmp_transfer_complete_check_results(void *unused);
static void mt_cwmp_transfer_finished(FTF_DATA_t *t, uint32_t user_tag);
static void *mt_cwmp_file_transfer(void *context, xml_t **args, cwmp_session_t *sess, PAN_FT_DIRECTION_t direction);

static void transfer_fault_add(transfer_fault_t **faults, char *command_key, cwmp_error_code_t err_code, char *err_str)
{
    transfer_fault_t **fault;

    for (fault=faults; *fault; fault=&(*fault)->next);
    *fault = PANOS_Alloc(sizeof(transfer_fault_t));
    (*fault)->command_key = PANOS_StrDup(command_key);
    (*fault)->fault_code = err_code;
    (*fault)->fault_str = PANOS_StrDup(err_str);
}

static void transfer_fault_delete(transfer_fault_t **faults, transfer_fault_t *fault)
{
    for (; *faults!=fault; faults=&(*faults)->next);
    *faults = fault->next;

    PANOS_VZFree(fault->command_key);
    PANOS_VZFree(fault->fault_str);
    PANOS_VFree(fault);
}

static xml_t *create_transfer_complete_message(char *command_key, int fault_code, char *fault_str, time_t start_time, time_t complete_time)
{
    xml_t *msg = xml_alloc(CWMP_NS(CWMP_TRANSFER_COMPLETE));
    xml_t **fault_struct;

    xml_set_str(&msg, CWMP_COMMAND_KEY, command_key);
    fault_struct = xml_set(&msg, CWMP_FAULT_STRUCT);
    xml_set_u32(fault_struct, CWMP_FAULT_CODE, fault_code);
    xml_set_str(fault_struct, CWMP_FAULT_STR, fault_str);

    if (fault_code) 
    {
		cwmp_set_datetime_unknown(&msg, CWMP_START_TIME);
		cwmp_set_datetime_unknown(&msg, CWMP_COMPLETE_TIME);
    }
    else
    {
		xml_set_datetime(&msg, CWMP_START_TIME, start_time);
		xml_set_datetime(&msg, CWMP_COMPLETE_TIME, complete_time);
    }
    return msg;
}

static void mt_cwmp_send_next_fault_result(mt_cwmp_transfer_t *transfer, cwmp_session_t *sess)
{
    xml_t *resp = NULL;
    set_t **transfer_set = set_get(rg_conf, Scwmp "/" Stransfer);
    set_t **result_set;

    /* Check transfer faults */
    if (transfer->faults)
    {
		resp = create_transfer_complete_message(
			transfer->faults->command_key, 
			transfer->faults->fault_code,
			transfer->faults->fault_str, 0, 0);
			transfer->last_fault_sent = transfer->faults;
		rg_error(LDEBUG, "cwmp_transfer: sending fault %d: %s", transfer->faults->fault_code,  transfer->faults->fault_str);
		cwmp_session_method_return(sess, resp);
		return;
    }

    /* Check transfer results in rg_conf */
    result_set = set_get_son(transfer_set, 0);
    if (result_set)
    {
		resp = create_transfer_complete_message(
			set_get_path_strz(result_set, Scommand_key), 0, NULL,
			set_get_path_int(result_set, Sstart_time),
			set_get_path_int(result_set, Scomplete_time));
		transfer->last_result_sent = set_get_int(result_set);
		rg_error(LDEBUG, "cwmp_transfer: sending result %d", transfer->last_result_sent);
		cwmp_session_method_return(sess, resp);
		return;
    }

    /* No results pending - do nothing */
    cwmp_session_method_return(sess, NULL);
}

void *mt_cwmp_transfer_complete_response(void *context, xml_t **args, cwmp_session_t *sess)
{
    mt_cwmp_transfer_t *transfer = (mt_cwmp_transfer_t*) context;

    /* Remove last-sent result from faults/rg_conf */
    if (transfer->last_fault_sent)
    {
		transfer->cb->ack_transfer_complete(transfer->context,transfer->faults->command_key);
		transfer_fault_delete(&transfer->faults, transfer->last_fault_sent);
		transfer->last_fault_sent = NULL;
    }
    if (transfer->last_result_sent >= 0)
    {
		set_t **transfer_set = set_get(rg_conf, Scwmp "/" Stransfer);
		set_t **result_set = set_get(transfer_set, itoa(transfer->last_result_sent));
	
		transfer->cb->ack_transfer_complete(transfer->context,set_get_path_strz(result_set, Scommand_key));
		set_free(result_set);
		transfer->last_result_sent = -1;	
    }

    mt_cwmp_send_next_fault_result(transfer, sess);
    return NULL;
}

void mt_cwmp_transfer_inform_new_session(mt_cwmp_transfer_t *transfer, cwmp_session_t *sess)
{
    mt_cwmp_send_next_fault_result(transfer, sess);
}

static void mt_cwmp_transfer_complete_check_results(void *unused)
{
    set_t **result_set;

    for (result_set=set_get_son(set_get(rg_conf, Scwmp "/" Stransfer), 0); result_set; result_set=set_get_next(result_set))
    {
		mt_cwmp_init_transaction(CWMP_EVENT_CODE_TRANSFER_COMPLETE, set_get_path_strz(result_set, Scommand_key));
    }
}


static void mt_cwmp_transfer_finished(FTF_DATA_t *t, uint32_t user_tag)
{
	mt_cwmp_transfer_t *transfer = (mt_cwmp_transfer_t*) user_tag;
	cwmp_error_code_t err_code = (t->transferStatus == PAN_FT_STATUS_FAILED) ? CWMP_ERR_UPLOAD_FAIL : CWMP_ERR_NO_ERROR;

	if (err_code != CWMP_ERR_NO_ERROR)
    {
		rg_error(LWARN, "transfer complete: transfer error %d: %s", err_code, PANOS_StrDup(t->errorMessage));
		transfer_fault_add(&transfer->faults, t->commandKey, err_code, t->errorMessage);
		mt_cwmp_init_transaction(CWMP_EVENT_CODE_TRANSFER_COMPLETE, t->commandKey);
    }
    else
    {
		set_t **transfer_set = set_set(rg_conf, Scwmp "/" Stransfer);

		/* Store results in rg_conf */
		transfer_set = set_index_add(transfer_set, SET_IDX_ADD_AUTO);
		set_set_path_str(transfer_set, Scommand_key, t->commandKey);
		set_set_path_int(transfer_set, Sstart_time, t->started);
		set_set_path_int(transfer_set, Scomplete_time, t->ended);
		mt_cwmp_init_transaction(((t->panFt.direction == PAN_FT_DOWNLOAD)? CWMP_EVENT_CODE_M_DOWNLOAD : CWMP_EVENT_CODE_M_UPLOAD),t->commandKey);
    }
    /*mt_transfer->cb->reboot_postpone(mt_transfer->context, 0); //No longer wait for transfer complete before reboot */
}

void *mt_cwmp_download(void *context, xml_t **args, cwmp_session_t *sess )
{
	return mt_cwmp_file_transfer(context, args, sess, PAN_FT_DOWNLOAD);
}
void *mt_cwmp_upload(void *context, xml_t **args, cwmp_session_t *sess)
{
	return mt_cwmp_file_transfer(context, args, sess, PAN_FT_UPLOAD);
}

typedef struct fileTypeConversion_tag{
	char* tr069Name;
	PAN_FT_FILETYPE_t fileType;
	PAN_FT_DIRECTION_t direction;
} fileTypeConversion_t;

static fileTypeConversion_t fileTypeConversionTable[]={
	{"1 Firmware Upgrade Image"		, PAN_FT_FILETYPE_DOWN_1_FIRMWARE_UPGRADE_IMAGE, PAN_FT_DOWNLOAD},
	{"2 Web Content"				, PAN_FT_FILETYPE_DOWN_2_WEB_CONTENT, PAN_FT_DOWNLOAD},
	{"3 Vendor Configuration File"	, PAN_FT_FILETYPE_DOWN_3_FIRMWARE_UPGRADE_IMAGE, PAN_FT_DOWNLOAD},
	{"1 Vendor Configuration File"	, PAN_FT_FILETYPE_UP_1_VENDOR_CONFIGURATION_FILE, PAN_FT_UPLOAD},
	{"2 Vendor Log File"			, PAN_FT_FILETYPE_UP_2_VENDOR_LOG_FILE, PAN_FT_UPLOAD},
};

static void *mt_cwmp_file_transfer(void *context, xml_t **args, cwmp_session_t *sess, PAN_FT_DIRECTION_t direction)
{
	SYSTEM_STATUS sysStat = PAN_STATUS_FAILURE;
	xml_t *resp = NULL;
	FTF_DATA_t *t = FTF_DATA_alloc();
	const char* fileTypeStr;
	int i;
	int delay_seconds = xml_get_int(args, CWMP_DELAY_SECONDS);
	PANOS_DECLARE_FUNCTION("mt_cwmp_upload");
	UNUSED(context);
	if (!t)
	{
		E_GO_ERR("out of memory");
	}
	t->panFt.direction = direction;
	t->commandKey = PANOS_StrDup(mt_cwmp_command_key_get(args, NULL));
	fileTypeStr = xml_get_str(args, CWMP_FILE_TYPE);
	t->panFt.uri = PANOS_StrDup(xml_get_str(args, CWMP_URL));
	t->panFt.username = PANOS_StrDup(xml_get_str(args, CWMP_USERNAME));
	t->panFt.password = PANOS_StrDup(xml_get_str(args, CWMP_PASSWORD));

	if (t->panFt.direction == PAN_FT_DOWNLOAD)
	{
		t->panFt.fileSizeHint = xml_get_int(args, CWMP_FILE_SIZE);
		t->panFt.fileNameHint = PANOS_StrDup(xml_get_str(args, CWMP_TARGET_FILE_NAME));		
	}
	else /* if(t->panFt.direction == PAN_FT_UPLOAD) */
	{
		t->panFt.fileSizeHint = 0;
		t->panFt.fileNameHint = PANOS_StrDup("");		
	}	

	if (!t->commandKey || !t->panFt.uri || !t->panFt.username || !t->panFt.password || !t->panFt.fileNameHint)
	{
		E_GO_ERR("out of memory");
	}

	
	/* Check arguments */
	if (t->panFt.uri[0]=='\0')
	{
		E_GO_ERR("URI is empty!");
	}
	if (delay_seconds < 0)
	{
		delay_seconds = 0;
	}
	t->plannedStartTime = PANOS_TIME_GetTime() + delay_seconds; /* Assuming POSIX time_t */
	t->started = t->plannedStartTime; /* Default value */

	t->panFt.fileType = PAN_FT_FILETYPE_UNKNOWN;
	for (i=0;i<ARRAY_SIZE(fileTypeConversionTable);++i)
	{
		if (t->panFt.direction == fileTypeConversionTable[i].direction
			&& !strcmp(fileTypeConversionTable[i].tr069Name, fileTypeStr))
		{
			t->panFt.fileType = fileTypeConversionTable[i].fileType;
			break;
		}
	}
	E_CND(t->panFt.fileType != PAN_FT_FILETYPE_UNKNOWN);
	
	sysStat = FTF_FT_Start(&t, delay_seconds); /* transfer t's ownership */
	E(sysStat);
	
	/* Create response */
	resp = xml_alloc(CWMP_UPLOAD_RESPONSE);
	xml_set_int(&resp, CWMP_STATUS, 1 /* In progress */);
	cwmp_set_datetime_unknown(&resp, CWMP_START_TIME);
	cwmp_set_datetime_unknown(&resp, CWMP_COMPLETE_TIME);

	cwmp_session_method_return(sess, resp);
E_EXIT:
	FTF_DATA_free(t);
	if(!IS_OK(sysStat))
	{
		cwmp_soap_encode_fault(&resp, CWMP_ERR_UPLOAD_FAIL, NULL);
		cwmp_session_method_return(sess, resp);
	}
	return NULL;
}


mt_cwmp_transfer_t *mt_transfer_open(mt_cwmp_transfer_cb_t *cb, void *context)
{
	SYSTEM_STATUS sysStat;
	mt_cwmp_transfer_t *mt_transfer = PANOS_CAlloc(1U, sizeof(mt_cwmp_transfer_t));
	PANOS_DECLARE_FUNCTION("mt_transfer_open");
	if (mt_transfer)
	{
		mt_transfer->context = context;
		mt_transfer->cb = cb;
		mt_transfer->last_result_sent = -1;
	    /* Check pending results in rg_conf */
	    event_timer_set(0.0, mt_cwmp_transfer_complete_check_results, mt_transfer);
	}
	sysStat = FTF_RegisterCompleteListener(mt_cwmp_transfer_finished, (uint32_t) mt_transfer);
	E(sysStat);
E_EXIT:
	if (!IS_OK(sysStat))
	{
		PANOS_VZFree(mt_transfer);
	}
	return mt_transfer;
}

void mt_transfer_close(mt_cwmp_transfer_t *mt_transfer)
{
	while (mt_transfer->faults)
    {
		transfer_fault_delete(&mt_transfer->faults, mt_transfer->faults);
    }
    event_timer_del(mt_cwmp_transfer_complete_check_results, mt_transfer);
	FTF_UnregisterCompleteListener(mt_cwmp_transfer_finished);
	PANOS_VFree(mt_transfer);
}

int mt_transfer_init(void)
{
    return 0;
}

void mt_transfer_term(void)
{

}

