/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */
#ifndef _JETH_USB_GENERIC_H_INCLUDED_
#define _JETH_USB_GENERIC_H_INCLUDED_

#include "../jeth.h"
#include "../jeth_adapter.h"
#include "jeth_adapter_generic.h"

struct jeth_usb_s {
    jeth_adapter_t          *ad;
    jdevice_t               sc;
    jeth_hw_t               *hw;

    bool_t                  attached;

    usbd_device_handle      dev;
    usbd_interface_handle   iface;
    usbd_pipe_handle        bulk_pipe_out;
    usbd_pipe_handle        bulk_pipe_in;
    uint8_t                 intr_pipe_address;
    uint16_t                intr_buff_size;
    usbd_pipe_handle        intr_pipe;
    mem_desc_t              interrupt_buffer;
};

/* Buffer size for notifications based on Interrupt pipe's Max Packet Size
 * and maximum notification size supported */
#define ETH_NOTIF_BUF_SIZE(ep_mps, max_notif_size)              \
    ( ((ep_mps) >= max_notif_size) ? (ep_mps) :                 \
    ((max_notif_size / (ep_mps) + 1) * (ep_mps)) )

/*****************************************************************************/
/* USB related virtual methods                                               */
/*****************************************************************************/

bool_t jeth_usb_generic_probe(jeth_adapter_t *ad, jdevice_t self);
result_t jeth_usb_generic_attach(jeth_adapter_t *ad, jdevice_t self,
    jeth_usb_t **usbh);
void jeth_usb_generic_detach(jeth_usb_t *usb);

result_t jeth_usb_generic_resume(jeth_usb_t *usb);
result_t jeth_usb_generic_suspend(jeth_usb_t *usb);

result_t jeth_usb_generic_write_cmd(jeth_usb_t *usb, uint8_t cmd,
    uint16_t value, uint16_t index, uint32_t length, void *buffer);
result_t jeth_usb_generic_read_cmd(jeth_usb_t *usb, uint8_t cmd,
    uint16_t value, uint16_t index, uint32_t length, void *buffer,
    uint32_t *actlen);

result_t jeth_usb_generic_receive_data(jeth_usb_t *usb, mem_desc_h buffer,
    uint32_t length, void *priv, jeth_usb_transfer_complete_cb_t cb);
result_t jeth_usb_generic_send_data(jeth_usb_t *usb, mem_desc_h buffer,
    uint32_t length, void *priv, jeth_usb_transfer_complete_cb_t cb);

#endif
