/* Modifications by Jungo Ltd. Copyright (c) 2011 Jungo Ltd. All Rights reserved */
/*
 * Copyright (c) 2004 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Lennart Augustsson (lennart@augustsson.net) and by Charles M. Hannum.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *        This product includes software developed by the NetBSD
 *        Foundation, Inc. and its contributors.
 * 4. Neither the name of The NetBSD Foundation nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _USBDI_UTIL_H_
#define _USBDI_UTIL_H_

#define usbd_get_desc(dev, type, index, len, desc) \
    usbd_get_desc_flags(dev, type, index, len, desc, 0, 0)

#ifdef CONFIG_JOTG
#include <uw_otg_app.h>
#endif

result_t usbd_get_desc_flags(usbd_device_handle dev, uint8_t type, 
    uint8_t index, uint16_t len, void *desc, uint16_t flags, uint32_t *actlen);
result_t usbd_get_config_desc(usbd_device_handle dev, uint8_t confidx,
    usb_config_descriptor_t *d);
result_t usbd_get_config_desc_full(usbd_device_handle dev, uint8_t index,
    usb_config_descriptor_t **cdp);
result_t usbd_get_device_qualifier(usbd_device_handle dev, 
    usb_device_qualifier_t *d);
result_t usbd_get_device_desc(usbd_device_handle dev,
    usb_device_descriptor_t *d);
result_t usbd_set_address(usbd_device_handle dev, uint8_t addr);
result_t usbd_reset_port(usbd_device_handle dev, uint8_t port,
    usb_port_status_t *ps);
result_t usbd_get_port_status(usbd_device_handle dev, uint8_t port,
    usb_port_status_t *ps);
result_t usbd_set_hub_feature(usbd_device_handle dev, uint16_t sel);
result_t usbd_clear_hub_feature(usbd_device_handle, uint16_t sel);
result_t usbd_set_port_feature(usbd_device_handle dev, uint8_t port,
    uint16_t sel);
result_t usbd_clear_port_feature(usbd_device_handle dev, uint8_t port,
    uint16_t sel);
result_t usbd_get_device_status(usbd_device_handle dev,
    usb_status_t *st);
result_t usbd_get_hub_status(usbd_device_handle dev,
    usb_hub_status_t *st);
result_t usbd_get_config(usbd_device_handle dev, uint8_t *conf);
result_t usbd_get_string_desc(usbd_device_handle dev, uint8_t sindex,
    int16_t langid,usb_string_descriptor_t *sdesc, uint32_t *sizep);
result_t usbd_set_remote_wakeup(usbd_device_handle dev, bool_t set);

result_t usbd_set_config_no(usbd_device_handle dev, uint8_t no, int_t msg);
result_t usbd_set_config_index(usbd_device_handle dev, uint8_t index,
    int_t msg);

result_t usbd_bulk_transfer(usbd_xfer_handle xfer, usbd_pipe_handle pipe,
    uint16_t flags, uint32_t timeout, void *buf, uint32_t *size);

result_t   usbd_intr_transfer(usbd_xfer_handle xfer, usbd_pipe_handle pipe,
    uint16_t flags, uint32_t timeout, void *buf, uint32_t *size);

#ifdef CONFIG_JOTG
result_t usbd_set_otg_mode(usbd_device_handle dev, uint16_t value);
result_t usbd_check_iface_support(usbd_device_handle dev,
    usb_interface_descriptor_t *iface, otg_peripheral_state_t *support_state);
#endif

#endif

