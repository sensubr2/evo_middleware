/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/main/mt_reboot.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include "../cwmp_session.h"
#include "../cwmp_soap_strings.h"
#include "../cwmp_soap_encoder.h"
#include "mt_reboot.h"
#include "mt_cwmp_utils.h"
#include <util/alloc.h>

#include "alloc.h"

struct mt_cwmp_reboot_tag {
	mt_cwmp_reboot_cb_t *cb;
	void *context;
};

mt_cwmp_reboot_t *mt_cwmp_reboot_open(mt_cwmp_reboot_cb_t *cb, void *context)
{
	mt_cwmp_reboot_t *mt_reboot = zalloc_e(sizeof(mt_cwmp_reboot_t));

	mt_reboot->cb = cb;
	mt_reboot->context = context;

	return mt_reboot;
}

void mt_cwmp_reboot_close(mt_cwmp_reboot_t *mt_reboot)
{
	PANOS_VFree(mt_reboot);
}

void *mt_cwmp_reboot(void *context, xml_t **args, cwmp_session_t *sess)
{
	mt_cwmp_reboot_t *mt_reboot = context;
	char *command_key = mt_cwmp_command_key_get(args, sess);

	if (!command_key)
	return NULL;

	/* Save CommandKey */
	mt_reboot->cb->save_command_key(mt_reboot->context, command_key);

	mt_reboot->cb->reboot_request(mt_reboot->context);

	/* Moved to the body of the callback reboot_request() */
	/*
	cwmp_session_method_return(sess, xml_alloc(CWMP_NS(CWMP_REBOOT_RESPONSE)));
	*/
	return NULL;
}

