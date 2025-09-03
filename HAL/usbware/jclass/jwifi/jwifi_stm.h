/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JRT_STM_H_INCLUDED_
#define _JRT_STM_H_INCLUDED_

typedef void (*jwifi_state_machine_func_t)(void *ctx, void *elem);

result_t jwifi_stm_init(uint32_t state_count, uint32_t msg_count,
    uint32_t init_state, jwifi_state_machine_func_t def_func, void *ctx,
    void **stm_handler);

void jwifi_stm_uninit(void *stm_handler);

void jwifi_stm_set_action(void *stm_handler, uint32_t state, uint32_t msg, 
    jwifi_state_machine_func_t func);

void jwifi_stm_reset(void *stm_handler);

void jwifi_stm_do_action(void *stm_handler, uint32_t msg, void *elem);

uint32_t jwifi_stm_get_state(void *stm_handler);
void jwifi_stm_set_state(void *stm_handler, uint32_t state);

#endif

