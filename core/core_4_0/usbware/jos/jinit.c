/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "jos_internal.h"
#include "jinit.h"

bool_t bootverbose;
bool_t cold;
#define JOS_MEM_INIT    0x1
#define JOS_SAFE_INIT   0x2
#define JOS_PORT_INIT   0x4
#define JOS_SYNC_INIT   0x8
static uint8_t jos_init_stage;

#ifdef DEBUG
void check_byte_order(void)
{
    uint32_t res_val = 0, test_val = 0x01020304;

#if CONFIG_BYTE_ORDER == CPU_LITTLE_ENDIAN
    htole32_t(&res_val, test_val);
#elif CONFIG_BYTE_ORDER == CPU_BIG_ENDIAN 
    htobe32_t(&res_val, test_val);
#endif
    KASSERT(res_val == test_val, ("Invalid CONFIG_BYTE_ORDER specified\n"));
}
#endif

result_t jos_init(uw_args_t *args)
{
    result_t rc;

#ifdef DEBUG
    check_byte_order();
#endif
    
    rc = jos_mem_init(args);
    if (rc)
        goto Error;

    jos_init_stage |= JOS_MEM_INIT;

#ifndef SINGLE_THREADED
    rc = jos_safe_init();
    if (rc)
        goto Error;
#endif

    jsafe_enter();

    jos_init_stage |= JOS_SAFE_INIT;

    rc = os_port_init();
    if (rc)
        goto Error;

    jos_init_stage |= JOS_PORT_INIT;

    rc = jos_sync_init();
    if (rc)
        goto Error;

    jos_init_stage |= JOS_SYNC_INIT;

    return UWE_OK;

Error:
    jos_uninit();
    return rc;
}

void jos_uninit()
{
    if (jos_init_stage & JOS_SYNC_INIT)
        jos_sync_uninit();
   
    if (jos_init_stage & JOS_MEM_INIT)
        jdma_free_all();

    if (jos_init_stage & JOS_PORT_INIT)
        os_port_uninit();

    if (jos_init_stage & JOS_SAFE_INIT)
    {
        jsafe_leave();
#ifndef SINGLE_THREADED
        jos_safe_uninit();
#endif
    }

    if (jos_init_stage & JOS_MEM_INIT)
        jos_mem_uninit();

    jos_init_stage = 0;
}

