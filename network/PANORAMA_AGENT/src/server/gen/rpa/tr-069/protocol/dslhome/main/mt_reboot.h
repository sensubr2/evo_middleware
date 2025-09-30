/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/main/mt_reboot.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _MT_REBOOT_H_
#define _MT_REBOOT_H_

#include <xml/rg_xml.h>

typedef struct {
	/* Save CommandKey */
	void (*save_command_key)(void *context, char *command_key);

	/* Require reboot after session end. */
	void (*reboot_request)(void *context);
} mt_cwmp_reboot_cb_t;

typedef struct mt_cwmp_reboot_tag mt_cwmp_reboot_t;

mt_cwmp_reboot_t *mt_cwmp_reboot_open(mt_cwmp_reboot_cb_t *cb, void *context);

void mt_cwmp_reboot_close(mt_cwmp_reboot_t *mt_reboot);

void *mt_cwmp_reboot(void *context, xml_t **args, cwmp_session_t *sess);

#endif

