/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_NET_DEV_H_
#define _PORT_NET_DEV_H_

#include <uw_types.h>

typedef void *netdev_h;
typedef void *app_ctx_h;

#ifdef CONFIG_JHOST_WIFI
#include "port_net_wifi.h"
#endif

#define UW_MAX_ETHER_SIZE   1514
#define UW_MAC_ADDR_LEN     6

typedef uint8_t net_macaddr_t[UW_MAC_ADDR_LEN];

typedef enum net_rx_mode_e {
    NET_RX_MODE_NONE = 0,
    NET_RX_MODE_PROMISCUOUS,
    NET_RX_MODE_ACCEPT_MCAST,
    NET_RX_MODE_FILTER_MCAST
} net_rx_mode_t;

typedef struct net_mcast_node_s {
    net_macaddr_t mac_address;
    struct net_mcast_node_s *next;
} net_mcast_node_t;

typedef struct net_rx_info_s {
    net_rx_mode_t mode;
    uint16_t         mcast_list_count;
    net_mcast_node_t *mcast_list;
} net_rx_info_t;

typedef void (*rx_complete_cb_t)(app_ctx_h app_ctx, mem_desc_h membuf, 
    uint32_t size, void *priv);

typedef struct {
    result_t (*tx)(app_ctx_h app_ctx, mem_desc_h membuf, uint32_t size, 
        void *net_priv);
    void (*suspend)(app_ctx_h app_ctx);
    result_t (*resume)(app_ctx_h app_ctx);
    void (*abort_tx)(app_ctx_h app_ctx);
    result_t (*set_mac_address)(app_ctx_h app_ctx, net_macaddr_t mac_address);
    result_t (*set_rx_mode)(app_ctx_h app_ctx, net_rx_info_t *mode);
#ifdef CONFIG_JHOST_WIFI
    uwh_wifi_extension_cb_t *wifi_ext;
#endif
} net_callbacks_t;

result_t net_rx_complete(netdev_h dev, mem_desc_h membuf, uint32_t size, 
    rx_complete_cb_t cb, void *priv);
void net_tx_complete(netdev_h dev, void *net_priv, mem_desc_h membuf);

result_t net_attach(app_ctx_h app_ctx, net_callbacks_t *callbacks, 
    net_macaddr_t *mac_address, netdev_h *dev);
void net_detach(netdev_h dev);

result_t net_enable(netdev_h dev);
void net_disable(netdev_h dev);

void net_enable_tx(netdev_h dev);
void net_disable_tx(netdev_h dev);

result_t net_dev_init(void);
void net_dev_uninit(void);

#endif /*_PORT_NET_DEV_H_*/
