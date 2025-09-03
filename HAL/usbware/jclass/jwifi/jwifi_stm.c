/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_stm.h"

typedef struct jwifi_state_machine {
    void			*ctx;
    uint32_t			init_state;
    uint32_t			state_count;
    uint32_t			msg_count;
    uint32_t			curr_state;
    jwifi_state_machine_func_t	*funcs;
} jwifi_state_machine_t;

result_t jwifi_stm_init(uint32_t state_count, uint32_t msg_count,
    uint32_t init_state, jwifi_state_machine_func_t def_func, void *ctx,
    void **stm_handler)
{
    jwifi_state_machine_t *stm;
    uint32_t i = 0;
    uint32_t j = 0;
    
    DBG_V(DHOST_WIFI, ("jwifi_stm_init: Enter\n"));

    *stm_handler = NULL;

    stm = (jwifi_state_machine_t *)jmalloc(sizeof(jwifi_state_machine_t),
	M_ZERO);
    if (!stm)
	goto Error;

    if ((state_count) && (msg_count))
    {
	stm->funcs = 
	    (jwifi_state_machine_func_t *)jmalloc(
		sizeof(jwifi_state_machine_func_t) * state_count * msg_count,
		M_ZERO);

	if (!stm->funcs)
	    goto Error;
    }
    
    stm->ctx = ctx;
    stm->init_state = init_state;
    stm->state_count = state_count;
    stm->msg_count = msg_count;
    stm->curr_state = init_state;

    for (i = 0; i < state_count; i ++) 
    {
	for (j = 0; j < msg_count; j ++) 
	    stm->funcs[i * msg_count + j] = def_func;
    }

    *stm_handler = (void *)stm;

    DBG_V(DHOST_WIFI, ("jwifi_stm_init: OK\n"));

    return UWE_OK;

Error:

    if (stm)
    {
	if (stm->funcs)
	    jfree(stm->funcs);

	jfree(stm);
    }

    DBG_E(DHOST_WIFI, ("jwifi_stm_init: Error - No memory\n"));

    return UWE_NOMEM;
}

void jwifi_stm_uninit(void *stm_handler)
{
    jwifi_state_machine_t *stm = (jwifi_state_machine_t *)stm_handler;

    DBG_V(DHOST_WIFI, ("jwifi_stm_uninit: Enter\n"));

    if (!stm)
	return;

    if (stm->funcs)
	jfree(stm->funcs);

    jfree(stm); 

    DBG_V(DHOST_WIFI, ("jwifi_stm_uninit: OK\n"));
}

void jwifi_stm_set_action(void *stm_handler, uint32_t state, uint32_t msg, 
    jwifi_state_machine_func_t func)
{
    jwifi_state_machine_t *stm = (jwifi_state_machine_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_stm_set_action: Enter\n"));

    if (!stm || !stm->funcs)
	return;

    if (state >= stm->state_count)
	return;

    if (msg >= stm->msg_count)
	return;

    stm->funcs[state * stm->msg_count + msg] = func;

    DBG_V(DHOST_WIFI, ("jwifi_stm_set_action: OK\n"));
}

void jwifi_stm_reset(void *stm_handler)
{
    jwifi_state_machine_t *stm = (jwifi_state_machine_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_stm_reset: Enter\n"));

    if (!stm)
	return;

    stm->curr_state = stm->init_state;

    DBG_V(DHOST_WIFI, ("jwifi_stm_reset: OK\n"));
}

void jwifi_stm_do_action(void *stm_handler, uint32_t msg, void *elem)
{
    jwifi_state_machine_t *stm = (jwifi_state_machine_t *)stm_handler;
    jwifi_state_machine_func_t func;
    
    DBG_V(DHOST_WIFI, ("jwifi_stm_do_action: Enter\n"));

    if (!stm || !stm->funcs)
	return;

    if (msg >= stm->msg_count)
	return;

    func = stm->funcs[stm->curr_state * stm->msg_count + msg];

    if (func)
	func(stm->ctx, elem);

    DBG_V(DHOST_WIFI, ("jwifi_stm_do_action: OK\n"));
}

uint32_t jwifi_stm_get_state(void *stm_handler)
{
    jwifi_state_machine_t *stm = (jwifi_state_machine_t *)stm_handler;

    if (!stm)
	return (uint32_t)-1;

    return stm->curr_state;
}

void jwifi_stm_set_state(void *stm_handler, uint32_t state)
{
    jwifi_state_machine_t *stm = (jwifi_state_machine_t *)stm_handler;

    if (!stm)
	return;

    stm->curr_state = state;
}

