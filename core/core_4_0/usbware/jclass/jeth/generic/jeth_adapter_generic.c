/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jeth_adapter_generic.h"

jeth_adapter_t *jeth_adapter_generic_init(jeth_adapter_t *ad)
{
    ad = jeth_adapter_init(ad);

    if (!ad)
        return NULL;

    ad->usb_probe = jeth_usb_generic_probe;

    ad->usb_attach = jeth_usb_generic_attach;
    ad->usb_detach = jeth_usb_generic_detach;

    ad->usb_resume = jeth_usb_generic_resume;
    ad->usb_suspend = jeth_usb_generic_suspend;

    ad->usb_read_cmd = jeth_usb_generic_read_cmd;
    ad->usb_write_cmd = jeth_usb_generic_write_cmd;
    ad->usb_receive_data = jeth_usb_generic_receive_data;
    ad->usb_send_data = jeth_usb_generic_send_data;

    ad->hw_attach = jeth_hw_generic_attach;
    ad->hw_detach = jeth_hw_generic_detach;

    ad->hw_resume = jeth_hw_generic_resume;
    ad->hw_suspend = jeth_hw_generic_suspend;

    ad->hw_rx = jeth_hw_generic_rx;
    ad->hw_tx = jeth_hw_generic_tx;

    return ad;
}
