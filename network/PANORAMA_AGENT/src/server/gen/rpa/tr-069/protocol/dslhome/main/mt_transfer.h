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

#ifndef _MT_TRANSFER_H_
#define _MT_TRANSFER_H_

#include <xml/rg_xml.h>
#include "../cwmp_session.h"

typedef struct mt_cwmp_transfer_cb_tag{
    /* Ack the specified TransferComplete. */
    void (*ack_transfer_complete)(void *context, char *command_key);
	/* if postpone != 0 -> postpone reboots, otherwise allow reboots. */
	void (*reboot_postpone)(void *context, int postpone);
} mt_cwmp_transfer_cb_t;

typedef struct mt_cwmp_transfer_tag mt_cwmp_transfer_t;


void *mt_cwmp_transfer_complete_response(void *context, xml_t **args, cwmp_session_t *sess);
void mt_cwmp_transfer_inform_new_session(mt_cwmp_transfer_t *transfer, cwmp_session_t *sess);
void *mt_cwmp_download(void *context, xml_t **args, cwmp_session_t *sess);
void *mt_cwmp_upload(void *context, xml_t **args, cwmp_session_t *sess);
mt_cwmp_transfer_t *mt_transfer_open(mt_cwmp_transfer_cb_t *cb, void *context);
void mt_transfer_close(mt_cwmp_transfer_t *mt_transfer);
int mt_transfer_init(void);
void mt_transfer_term(void);


#endif /* _MT_TRANSFER_H_ */


