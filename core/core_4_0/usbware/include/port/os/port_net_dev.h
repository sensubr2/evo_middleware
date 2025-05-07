/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_NET_DEV_H_
#define _PORT_NET_DEV_H_

#include <uw_types.h>

/* Net-Dev Driver Context */
typedef void *netdev_h;
/* Customer Network Driver Context */
typedef void *app_ctx_h;

#ifdef CONFIG_JHOST_WIFI
#include "port_net_wifi.h"
#endif

#define UW_MAX_ETHER_SIZE   1514
#define UW_MAC_ADDR_LEN     6

/* MAC Address */
typedef uint8_t net_macaddr_t[UW_MAC_ADDR_LEN];

/* Network Packets Receive Modes */
typedef enum net_rx_mode_e {
    NET_RX_MODE_NONE = 0,
    NET_RX_MODE_PROMISCUOUS,
    NET_RX_MODE_ACCEPT_MCAST,
    NET_RX_MODE_FILTER_MCAST
} net_rx_mode_t;

/* MAC Address List Item */
typedef struct net_mcast_node_s {
    net_macaddr_t mac_address;
    struct net_mcast_node_s *next;
} net_mcast_node_t;

/* Network Packets Receive Mode Information */
typedef struct net_rx_info_s {
    net_rx_mode_t mode;
    uint16_t         mcast_list_count;
    net_mcast_node_t *mcast_list;
} net_rx_info_t;

typedef enum {
    NET_DEV_ETHER = 0,
    NET_DEV_WIFI,
    NET_DEV_GSM,
    NET_DEV_ECM
} net_dev_type_t;

/* Data processing completed notification callback */
typedef void (*rx_complete_cb_t)(app_ctx_h app_ctx, mem_desc_h membuf,
    uint32_t size, void *priv);

/* Custom Network Driver Callback Functions */
typedef struct {
    /* Packet transmission callback */
    result_t (*tx)(app_ctx_h app_ctx, mem_desc_h membuf, uint32_t size,
        void *net_priv);
    /* Device suspend callback */
    void (*suspend)(app_ctx_h app_ctx);
    /* Device resume callback */
    result_t (*resume)(app_ctx_h app_ctx);
    /* Network transmission abort callback */
    void (*abort_tx)(app_ctx_h app_ctx);
    /* Set MAC address callback */
    result_t (*set_mac_address)(app_ctx_h app_ctx, net_macaddr_t mac_address);
    /* Set network packets receive mode callback */
    result_t (*set_rx_mode)(app_ctx_h app_ctx, net_rx_info_t *mode);
#ifdef CONFIG_JHOST_WIFI
    uwh_wifi_extension_cb_t *wifi_ext;
#endif
} net_callbacks_t;

/* "Network packet received" notification function */
result_t net_rx_complete(netdev_h dev, mem_desc_h membuf, uint32_t size,
    rx_complete_cb_t cb, void *priv);
/* Network packet transmission completion function */
void net_tx_complete(netdev_h dev, void *net_priv, mem_desc_h membuf);

/* "Network device attached" notification function */
/* device type is added as param */
result_t net_attach(app_ctx_h app_ctx, net_callbacks_t *callbacks,
    net_macaddr_t *mac_address, netdev_h *dev, net_dev_type_t net_dev_type);
/* "Network device detached" notification function */
void net_detach(netdev_h dev);

/* "Network functionality enabled" ("link up") notification function */
result_t net_enable(netdev_h dev);
/* "Network functionality disabled" ("link down") notification function */
void net_disable(netdev_h dev);

/* "Network packets transmission enabled" notification function */
void net_enable_tx(netdev_h dev);
/* "Network packets transmission disabled" notification function */
void net_disable_tx(netdev_h dev);

/* "Net-Dev functionality required" notification function */
result_t net_dev_init(void);
/* "Net-Dev functionality not required" notification function */
void net_dev_uninit(void);

#endif /*_PORT_NET_DEV_H_*/
