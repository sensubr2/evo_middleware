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

#ifndef _USBDI_H_
#define _USBDI_H_

typedef struct usbd_bus         *usbd_bus_handle;
typedef struct usbd_device      *usbd_device_handle;
typedef struct usbd_interface   *usbd_interface_handle;
typedef struct usbd_iad         *usbd_iad_handle;
typedef struct usbd_pipe        *usbd_pipe_handle;
typedef struct usbd_xfer        *usbd_xfer_handle;
typedef void                    *usbd_private_handle;

#include <uw_host_devmon.h>

typedef void (*usbd_callback)(usbd_xfer_handle xfer, usbd_private_handle priv,
    result_t status);

/* Open flags */
#define USBD_EXCLUSIVE_USE      0x01

/* Use default (specified by ep. desc.) interval on interrupt pipe */
#define USBD_DEFAULT_INTERVAL   (-1)

/* Request flags */
#define USBD_NO_COPY            0x01    /* do not copy data to DMA buffer */
#define USBD_SYNCHRONOUS        0x02    /* wait for completion */
#define USBD_SHORT_XFER_OK      0x04    /* allow short reads */
#define USBD_FORCE_SHORT_XFER   0x08    /* force last short packet on write */

#define USBD_NO_TIMEOUT 0
#define USBD_DEFAULT_TIMEOUT 5000 /* ms = 5 s */

/* DevMon */
result_t devmon_notify(devmon_msg_t msg, mdev_t dev, uint32_t param);

/* Pipe initialization */
result_t usbd_open_pipe(usbd_interface_handle iface, uint8_t address,
    uint8_t flags, usbd_pipe_handle *pipe);
result_t usbd_open_pipe_intr(usbd_interface_handle iface, uint8_t address,
    uint8_t xfer_flags, usbd_pipe_handle *pipe, usbd_private_handle priv,
    mem_desc_h membuf, uint32_t length, usbd_callback cb, int_t ival);
void usbd_close_pipe(usbd_pipe_handle pipe);

/* Control requests */
result_t usbd_do_request(usbd_device_handle dev, usb_device_request_t *req,
    void *data);
result_t usbd_do_request_async(usbd_device_handle dev, 
    usb_device_request_t *req, void *data);
result_t usbd_do_request_flags(usbd_device_handle dev,
    usb_device_request_t *req, void *data, uint16_t flags, uint32_t *actlen,
    uint32_t timeout);
result_t usbd_do_request_flags_pipe(usbd_device_handle dev,
    usbd_pipe_handle pipe, usb_device_request_t *req, void *data, 
    uint16_t flags, uint32_t *actlen, uint32_t);

/* XFER Manipulation */
usbd_xfer_handle usbd_alloc_xfer(usbd_device_handle dev);
void usbd_free_xfer(usbd_xfer_handle xfer);
void *usbd_alloc_buffer(usbd_xfer_handle xfer, uint32_t size);
void usbd_free_buffer(usbd_xfer_handle xfer);
void *usbd_get_buffer(usbd_xfer_handle xfer);

void usbd_setup_xfer(usbd_xfer_handle xfer, usbd_pipe_handle pipe,
    usbd_private_handle priv, mem_desc_h membuf, uint32_t length, 
    uint16_t flags, uint32_t timeout, usbd_callback callback);
void usbd_setup_default_xfer(usbd_xfer_handle xfer, usbd_device_handle dev,
    usbd_private_handle priv, uint32_t timeout, usb_device_request_t *req, 
    mem_desc_h membuf, uint32_t length, uint16_t flags, usbd_callback);
void usbd_setup_isoc_xfer(usbd_xfer_handle xfer, usbd_pipe_handle pipe,
    usbd_private_handle priv, mem_desc_h membuf, uint16_t *frlengths,
    uint32_t nframes, uint16_t flags, usbd_callback);
void usbd_get_xfer_status(usbd_xfer_handle xfer, usbd_private_handle *priv,
    mem_desc_h *membuf, uint32_t *count, result_t *status);

result_t usbd_transfer(usbd_xfer_handle req);
result_t usbd_sync_transfer(usbd_xfer_handle req);

void usbd_abort_pipe(usbd_pipe_handle pipe);
result_t usbd_clear_endpoint_stall(usbd_pipe_handle pipe);
result_t usbd_clear_endpoint_stall_async(usbd_pipe_handle pipe);
void usbd_clear_endpoint_toggle(usbd_pipe_handle pipe);

/* Descriptor access & manipulation (accessible only after SET_CONFIG) */
result_t usbd_endpoint_count(usbd_interface_handle iface, uint8_t *count);
result_t usbd_interface_count(usbd_device_handle dev, uint8_t *count);
usb_endpoint_descriptor_t *usbd_interface2endpoint_descriptor(
    usbd_interface_handle iface, uint8_t address);
void usbd_interface2device_handle(usbd_interface_handle iface,
    usbd_device_handle *dev);
result_t usbd_device2interface_handle(usbd_device_handle dev, 
    uint8_t ifaceno, usbd_interface_handle *iface);
usbd_device_handle usbd_pipe2device_handle(usbd_pipe_handle pipe);
usb_endpoint_descriptor_t *usbd_get_endpoint_descriptor(
    usbd_interface_handle iface, uint8_t address);
usb_interface_descriptor_t *usbd_get_interface_descriptor(
    usbd_interface_handle iface);
usb_config_descriptor_t *usbd_get_config_descriptor(usbd_device_handle dev);
usb_device_descriptor_t *usbd_get_device_descriptor(usbd_device_handle dev);

result_t usbd_set_interface(usbd_interface_handle iface, int_t altidx);
result_t  usbd_get_interface(usbd_interface_handle iface, uint8_t *aiface);
int_t usbd_get_interface_altindex(usbd_interface_handle iface);
#ifdef CONFIG_JOTG
usb_otg_descriptor_t *usbd_get_otg_descriptor(usbd_device_handle dev);
#endif

/* Descriptor access & manipulation (accessible only after GET_CONFIG) */
int_t usbd_get_no_alts(usb_config_descriptor_t *cdesc, int_t ifaceno);
usb_interface_descriptor_t *usbd_find_idesc(usb_config_descriptor_t *cd,
    int_t iindex, int_t altidx);
usb_endpoint_descriptor_t *usbd_find_edesc(usb_config_descriptor_t *cd,
    int_t ifaceidx, int_t altidx, int_t endptidx);

/* Misc */
void usbd_devinfo(usbd_device_handle dev, int_t showclass, char *cp);
const struct usbd_quirks *usbd_get_quirks(usbd_device_handle dev);
result_t usbd_reload_device_desc(usbd_device_handle dev);
result_t usbd_get_frame_number(usbd_device_handle dev, uint16_t *frame_number);
#define USBD_FRAME_MASK 0x7ff

struct usb_devno {
    uint16_t ud_vendor;
    uint16_t ud_product;
};
const struct usb_devno *usb_match_device(const struct usb_devno *tbl,
    uint_t nentries, uint_t sz, uint16_t vendor, uint16_t product);

#define USB_PRODUCT_ANY         0xffff

/* Attach data */
struct usb_attach_arg {
    uint8_t                     port;
    int_t                       configno; /* negative for invalid */
    int_t                       ifaceno;  /* negative for invalid */
    
    int_t                       vendor;
    int_t                       product;
    int_t                       release;
    
    usbd_device_handle          device;  /* current device */

    usbd_interface_handle       iface;   /* current interface */
    int_t                       nifaces; /* number of interfaces */

    usbd_iad_handle             iad;     /* current IAD */

    jdevice_t                    parent;

    int_t                       requested_configno;    
};

#define USBD_SHOW_DEVICE_CLASS          0x1
#define USBD_SHOW_INTERFACE_CLASS       0x2

jmsleep_h usbd_xfer_get_sleep_h(usbd_xfer_handle xfer);

#define IPL_USB IPL_BIO

#endif

