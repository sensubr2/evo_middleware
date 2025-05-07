/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JETH_JPEGASUS_H_INCLUDED_
#define _JETH_JPEGASUS_H_INCLUDED_

#include "../jeth.h"
#include "../jeth_adapter.h"
#include "../jeth_utils.h"
#include "../generic/jeth_adapter_generic.h"
#include "../generic/jeth_hw_generic.h"

typedef struct jeth_adapter_pegasus_s {
    void                            (*link_task)(void *data);
} jeth_adapter_pegasus_t;

typedef struct jeth_hw_pegasus_s {
    uint8_t                         ec0;
    uint8_t                         ec2;
    jtask_h                         link_task_handle;
} jeth_hw_pegasus_t;

jeth_adapter_t *jeth_pegasus_init(jeth_adapter_t *ad);

#endif
