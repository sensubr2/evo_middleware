/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jeth.h"
#include "jeth_adapter.h"

jeth_adapter_t *jeth_adapter_init(jeth_adapter_t *ad)
{
    if (!ad)
    {
        ad = (jeth_adapter_t *)jmalloc(sizeof(jeth_adapter_t), M_ZERO);

        if (!ad)
        {
            DBG_E(DHOST_ETH, ("jeth_adapter_init: No memory\n"));
            return NULL;
        }
    }
    else
    {
        j_memset(ad, 0, sizeof(jeth_adapter_t));
    }

    ad->uninit = jeth_adapter_uninit;

    return ad;
}

void jeth_adapter_uninit(jeth_adapter_t *ad)
{
    if (ad)
        jfree(ad);
}
