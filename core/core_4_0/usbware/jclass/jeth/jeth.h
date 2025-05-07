/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JETH_H_INCLUDED_
#define _JETH_H_INCLUDED_

#include <include/port/os/port_net_dev.h>

/* Length definitions */
#define MAC_ADDR_LEN            6

struct jeth_adapter_info_s;
struct jeth_adapter_s;
struct jeth_usb_s;
struct jeth_hw_s;

typedef struct jeth_adapter_info_s  jeth_adapter_info_t;
typedef struct jeth_adapter_s       jeth_adapter_t;
typedef struct jeth_usb_s           jeth_usb_t;
typedef struct jeth_hw_s            jeth_hw_t;

typedef struct jeth_iface_s {
    jeth_adapter_t          *ad;
    jeth_hw_t               *hw;
    uint8_t                 dev_addr[MAC_ADDR_LEN];
    bool_t                  dev_attached;
    bool_t                  dev_connected;
    netdev_h                dev_ctx;
} jeth_iface_t;

/* jeth driver software context */

typedef struct jeth_softc   {
    jeth_adapter_t          *ad;
    jeth_usb_t              *usb;
} jeth_softc_t;

result_t jeth_iface_attach(jeth_adapter_t *ad, jeth_hw_t *hw,
    jeth_iface_t **ifaceh);
void jeth_iface_detach(jeth_iface_t *iface);

void jeth_iface_link_up(jeth_iface_t *iface);
void jeth_iface_link_down(jeth_iface_t *iface);

void jeth_iface_rx_complete(jeth_iface_t *iface, mem_desc_h data,
    uint16_t length);
void jeth_iface_tx_complete(jeth_iface_t *iface, mem_desc_h data, void *priv);

#endif

