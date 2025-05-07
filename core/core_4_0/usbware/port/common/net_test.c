/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"
#include <include/port/os/port_net_dev.h>
#include <jos.h>
#ifdef CONFIG_JHOST_WIFI
#include "wifi_scan_app.h"
#endif

/******************************************************************************/
/* Internal data                                                              */
/******************************************************************************/

#define ETHERNET_MAX_FRAME_SIZE 1500

#define PROTO_IP                0x0800
#define PROTO_ARP               0x0806

#define PROTO_IP_ICMP           0x01

#define ARP_OPCODE_REQUEST      0x0001
#define ARP_OPCODE_REPLY        0x0002

#define ICMP_TYPE_PING_REQUEST  0x08
#define ICMP_TYPE_PING_REPLY    0x00

typedef enum {
    NET_DEV_ETH = 0,
    NET_DEV_WIFI
} net_dev_type_t;

typedef struct {
    uint8_t     type;
    uint8_t     code;
    uint16_t    chk;
    uint16_t    ident;
    uint16_t    seq;
} icmp_header_t;

typedef struct {
    icmp_header_t   hdr;
    uint8_t         data[1];
} icmp_t;

typedef struct {
    uint8_t     version;
    uint8_t     dsf;
    uint16_t    length;
    uint16_t    ident;
    uint16_t    flags_frag_offset;
    uint8_t     ttl;
    uint8_t     proto;
    uint16_t    chk;
    uint8_t     sa[4];
    uint8_t     da[4];
} ip_header_t;

typedef union {
    uint8_t raw_data[1];
    icmp_t  icmp;
} ip_data_t;

typedef struct {
    ip_header_t hdr;
    ip_data_t   data;
} ip_t;

typedef struct {
    uint16_t    hw_type;
    uint16_t    pr_type;
    uint8_t     hw_size;
    uint8_t     pr_size;
    uint16_t    opcode;
    uint8_t     sma[UW_MAC_ADDR_LEN];
    uint8_t     sia[4];
    uint8_t     dma[UW_MAC_ADDR_LEN];
    uint8_t     dia[4];
    uint8_t     padding[18];
} arp_t;

typedef union {
    uint8_t raw_data[1];
    arp_t   arp;
    ip_t    ip;
} eth_data_t;

typedef struct {
    uint8_t     da[UW_MAC_ADDR_LEN];
    uint8_t     sa[UW_MAC_ADDR_LEN];
    uint16_t    type;
} eth_header_t;

typedef struct {
    eth_header_t  hdr;
    eth_data_t    packet;
} eth_frame_t;

typedef union
{
    uint8_t         raw_data[ETHERNET_MAX_FRAME_SIZE];
    eth_frame_t     frame;
} net_buffer_t;

typedef struct {
    mem_desc_t      mem_desc;
    net_buffer_t    buff;
} tx_context_t;

typedef struct
{
    app_ctx_h       drv_ctx;
    net_callbacks_t   drv_ops;
    net_dev_type_t  type;
    uint8_t         mac_addr[UW_MAC_ADDR_LEN];
    uint8_t         ip_addr[4];
    bool_t          attached;
    bool_t          link_up;
} net_context_t;

static uint16_t in_cksum(uint16_t *addr, int_t len)
{
    int_t nleft = len;
    uint16_t *w = addr;
    int_t sum = 0;
    uint16_t answer = 0;

    /*
     * Our algorithm is simple, using a 32 bit accumulator (sum), we add
     * sequential 16 bit words to it, and at the end, fold back all the
     * carry bits from the top 16 bits into the lower 16 bits.
     */
    
    while (nleft > 1)
    {
        sum += *w++;
        nleft -= 2;
    }

    /* mop up an odd byte, if necessary */
    
    if (nleft == 1)
    {
        *(uint8_t *)(&answer) = *(uint8_t *)w;
        sum += answer;
    }

    /* add back carry outs from top 16 bits to low 16 bits */
    
    sum = (sum >> 16) + (sum & 0xffff);     /* add hi 16 to low 16 */
    sum += (sum >> 16);                     /* add carry */
    answer = (uint16_t)(~sum);              /* truncate to 16 bits */
    
    return answer;
}

static uint32_t process_icmp(net_context_t *net_ctx, uint16_t len,
    icmp_t *s_icmp, icmp_t *d_icmp)
{
    DBG_I(DPORT_NET, ("ICMP Packet received: seq %04X len %d\n",
        uw_letoh16(s_icmp->hdr.seq), len - sizeof(icmp_header_t)));

    j_memcpy(d_icmp, s_icmp, len);
    d_icmp->hdr.type = ICMP_TYPE_PING_REPLY;
    d_icmp->hdr.chk = 0;
    d_icmp->hdr.chk = in_cksum((uint16_t *)d_icmp, len);

    return len;
}

static uint32_t process_ip(net_context_t *net_ctx, ip_t *s_ip, ip_t *d_ip)
{
    uint32_t o_len = 0;

    s_ip->hdr.length = uw_betoh16(s_ip->hdr.length);

    DBG_I(DPORT_NET, ("IP Packet received:\n"));
    DBG_I(DPORT_NET, ("src: %d.%d.%d.%d dst: %d.%d.%d.%d "
        "proto: %02X len: %02X\n",
        s_ip->hdr.sa[0], s_ip->hdr.sa[1], s_ip->hdr.sa[2], s_ip->hdr.sa[3],
        s_ip->hdr.da[0], s_ip->hdr.da[1], s_ip->hdr.da[2], s_ip->hdr.da[3],
        s_ip->hdr.proto, s_ip->hdr.length));

    j_memcpy(&d_ip->hdr, &s_ip->hdr, sizeof(ip_header_t));
    j_memcpy(d_ip->hdr.sa, net_ctx->ip_addr, 4);
    j_memcpy(d_ip->hdr.da, s_ip->hdr.sa, 4);
    d_ip->hdr.length = uw_htobe16(d_ip->hdr.length);

    switch (s_ip->hdr.proto)
    {
    case PROTO_IP_ICMP:

        o_len = process_icmp(net_ctx, s_ip->hdr.length - sizeof(ip_header_t),
            &s_ip->data.icmp, &d_ip->data.icmp);

        break;

    default:
        DBG_E(DPORT_NET, ("Unsupported IP protocol\n"));
        break;
    }

    if (o_len)
        o_len += sizeof(ip_header_t);

    return o_len;
}

static uint32_t process_arp(net_context_t *net_ctx, arp_t *s_arp, arp_t *d_arp)
{
    DBG_I(DPORT_NET, ("ARP Packet received:\n"));
    DBG_I(DPORT_NET, ("  opcode: %04X\n", s_arp->opcode));
    DBG_I(DPORT_NET, ("  sender MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
        s_arp->sma[0], s_arp->sma[1], s_arp->sma[2],
        s_arp->sma[3], s_arp->sma[4], s_arp->sma[5]));
    DBG_I(DPORT_NET, ("  sender IP:  %d.%d.%d.%d\n",
        s_arp->sia[0], s_arp->sia[1], s_arp->sia[2], s_arp->sia[3]));
    DBG_I(DPORT_NET, ("  target MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
        s_arp->dma[0], s_arp->dma[1], s_arp->dma[2],
        s_arp->dma[3], s_arp->dma[4], s_arp->dma[5]));
    DBG_I(DPORT_NET, ("  target IP:  %d.%d.%d.%d\n",
        s_arp->dia[0], s_arp->dia[1], s_arp->dia[2], s_arp->dia[3]));

    if (j_memcmp(net_ctx->ip_addr, s_arp->dia, 4))
        return 0;

    j_memset(d_arp, 0, sizeof(arp_t));

    d_arp->hw_type = s_arp->hw_type;
    d_arp->pr_type = s_arp->pr_type;
    d_arp->hw_size = s_arp->hw_size;
    d_arp->pr_size = s_arp->pr_size;
    d_arp->opcode = uw_htobe16(ARP_OPCODE_REPLY);
    j_memcpy(d_arp->sma, net_ctx->mac_addr, UW_MAC_ADDR_LEN);
    j_memcpy(d_arp->sia, net_ctx->ip_addr, 4);
    j_memcpy(d_arp->dma, s_arp->sma, UW_MAC_ADDR_LEN);
    j_memcpy(d_arp->dia, s_arp->sia, 4);

    return sizeof(arp_t);
}

result_t net_rx_complete(netdev_h dev, mem_desc_h membuf, uint32_t size, 
    rx_complete_cb_t cb, void *priv)
{
    result_t rc;
    net_context_t *net_ctx = (net_context_t *)dev;
    net_buffer_t *buff = (net_buffer_t *)membuf->vaddr;
    net_buffer_t *o_buff;
    tx_context_t *tx;
    uint32_t o_len = 0;

    DECLARE_FNAME("net_rx_complete");

    DBG_V(DPORT_NET, ("%s: Enter, size %ld\n", fname, size));

    tx = (tx_context_t *)jmalloc(sizeof(tx_context_t), M_ZERO);

    if (!tx)
    {
        DBG_E(DPORT_NET, ("%s: No memory to create frame\n", fname));
        rc = UWE_NOMEM;
        goto Exit;
    }

    MEM_DESC_SET(&tx->mem_desc , &tx->buff, 0, NULL);

    o_buff = &tx->buff;

    buff->frame.hdr.type = uw_betoh16(buff->frame.hdr.type);

    DBG_I(DPORT_NET, ("IN: src: %02X:%02X:%02X:%02X:%02X:%02X "
        "dst: %02X:%02X:%02X:%02X:%02X:%02X type: %04X\n",
        buff->frame.hdr.da[0], buff->frame.hdr.da[1], buff->frame.hdr.da[2],
        buff->frame.hdr.da[3], buff->frame.hdr.da[4], buff->frame.hdr.da[5],
        buff->frame.hdr.sa[0], buff->frame.hdr.sa[1], buff->frame.hdr.sa[2],
        buff->frame.hdr.sa[3], buff->frame.hdr.sa[4], buff->frame.hdr.sa[5],
        buff->frame.hdr.type));
 
    j_memcpy(o_buff->frame.hdr.da, buff->frame.hdr.sa, UW_MAC_ADDR_LEN);
    j_memcpy(o_buff->frame.hdr.sa, net_ctx->mac_addr, UW_MAC_ADDR_LEN);
    o_buff->frame.hdr.type = uw_htobe16(buff->frame.hdr.type);

    switch (buff->frame.hdr.type)
    {
    case PROTO_ARP:

        o_len = process_arp(net_ctx, &buff->frame.packet.arp,
            &o_buff->frame.packet.arp);

        break;

    case PROTO_IP:
        
        o_len = process_ip(net_ctx, &buff->frame.packet.ip,
            &o_buff->frame.packet.ip);

        break;

    default:
        DBG_I(DPORT_NET, ("(Unsupported protocol %04X size %d bytes)\n",
            buff->frame.hdr.type, size));

        break;
    }

    if (!o_len)
    {
        rc = UWE_OK;
        goto Exit;
    }

    o_len += sizeof(eth_header_t);

    rc = net_ctx->drv_ops.tx(net_ctx->drv_ctx, &tx->mem_desc, o_len, tx);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_NET, ("%s: Failed to transfer Ethernet frame - %s\n",
            fname, uwe_str(rc)));
        goto Exit;
    }

    DBG_V(DPORT_NET, ("%s: Ok\n", fname));

    return UWE_OK;

Exit:

    if (tx)
        jfree(tx);

    return rc;
}

void net_tx_complete(netdev_h dev, void *net_priv, mem_desc_h membuf)
{
    if (net_priv)
        jfree(net_priv);
}

result_t net_attach(app_ctx_h app_ctx, net_callbacks_t *callbacks, 
    net_macaddr_t *mac_address, netdev_h *dev)
{
    result_t rc;
    net_context_t *net_ctx = NULL;
#ifdef CONFIG_TEST_NET_IP
    uint8_t ip[] = { CONFIG_TEST_NET_IP };
#endif

    DECLARE_FNAME("net_attach");

    DBG_V(DPORT_NET, ("%s: Enter\n", fname));

    /* Allocate net softc */

    jsafe_enter();
    net_ctx = jmalloc(sizeof(net_context_t), M_ZERO);
    jsafe_leave();

    if (!net_ctx)
    {
        DBG_E(DPORT_NET, ("%s: Failed to allocate net_ctx\n", fname));
        return UWE_NOMEM;
    }

    net_ctx->attached = 1;

    /* Initialize net_ctx */

    net_ctx->drv_ctx = app_ctx;
    os_memcpy(&net_ctx->drv_ops, callbacks, sizeof(net_callbacks_t));

    os_memcpy(net_ctx->mac_addr, mac_addr, sizeof(net_macaddr_t));

    jprintf("net_test: mac address: %02X:%02X:%02X:%02X:%02X:%02X\n",
        net_ctx->mac_addr[0], net_ctx->mac_addr[1], net_ctx->mac_addr[2],
        net_ctx->mac_addr[3], net_ctx->mac_addr[4], net_ctx->mac_addr[5]);
    
    jprintf("net_test: ip address:  ");
#ifdef CONFIG_TEST_NET_IP
    j_memcpy(net_ctx->ip_addr, ip, 4);
    
    jprintf("%d.%d.%d.%d\n", net_ctx->ip_addr[0], net_ctx->ip_addr[1],
        net_ctx->ip_addr[2], net_ctx->ip_addr[3]);
#else
    jprintf("not set\n");
#endif

#ifdef CONFIG_JHOST_WIFI
    /*
     * This is a hack to demonstrate how to select and connect to a wireless
     * network.
     * It is based on provisional APIs which WILL be changed in the near future.
     */
    if (callbacks->wifi_ext)
    {
        net_ctx->type = NET_DEV_WIFI;

        rc = wifi_scan_app_attach(app_ctx, callbacks->wifi_ext);
        if (rc)
        {
            DBG_E(DPORT_NET, ("%s: Failed to attach to WiFi scanning "
                "application\n"));
            goto Error;
        }
    }
#endif

    *dev = net_ctx;

    DBG_V(DPORT_NET, ("%s: Ok\n", fname));

    return UWE_OK;

Error:

    net_detach(net_ctx);
    return rc;
}

void net_detach(netdev_h dev)
{
    net_context_t *net_ctx = (net_context_t *)dev;

    DECLARE_FNAME("net_detach");

    DBG_V(DPORT_NET, ("%s: Entered\n", fname));

#ifdef CONFIG_JHOST_WIFI
    if (net_ctx->type == NET_DEV_WIFI)
        wifi_scan_app_detach(net_ctx->drv_ctx);
#endif

    if (net_ctx)
    {
        jsafe_enter();
        jfree(net_ctx);
        jsafe_leave();
    }

    DBG_V(DPORT_NET, ("%s: Ok\n", fname));
}

result_t net_enable(netdev_h dev)
{
    net_context_t *net_ctx = (net_context_t *)dev;

    DECLARE_FNAME("net_enable");

    DBG_V(DPORT_NET, ("%s: Enter\n", fname));

    net_ctx->link_up = 1;

#ifdef CONFIG_JHOST_WIFI
    if (net_ctx->type == NET_DEV_WIFI)
    {
        /* Notify WiFi scan application that association comleted */
        wifi_scan_app_assoc_completed(net_ctx->drv_ctx);
    }
#endif

    DBG_V(DPORT_NET, ("%s: Ok\n", fname));

    return UWE_OK;
}

void net_disable(netdev_h dev)
{
    net_context_t *net_ctx = (net_context_t *)dev;

    DECLARE_FNAME("net_disable");

    DBG_V(DPORT_NET, ("%s: Enter\n", fname));

    net_ctx->link_up = 0;

    DBG_V(DPORT_NET, ("%s: Ok\n", fname));
}

void net_enable_tx(netdev_h dev)
{
}

void net_disable_tx(netdev_h dev)
{
}

result_t net_dev_init(void)
{
    return UWE_OK;
}

void net_dev_uninit(void)
{  
}
