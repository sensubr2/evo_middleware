/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"
#include "port_net_dev.h"
#include "jos.h"
#ifdef CONFIG_JHOST_WIFI
#include "wifi_scan_app.h"
#endif

#include <TYPE.H>
//#include <../core_4_0/treck/code/trsocket.h>
//#include <../core_4_0/treck/code/trmacro.h>
//#include <../core_4_0/treck/code/trtype.h>
//#include <../core_4_0/treck/code/trmacro.h>

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trmacro.h"


#define NOT_IMPLEMENTED(name) \
    DBG_E(DPORT_NET, ("%s: Not implemented\n", (name)))

#ifdef DEBUG
#define TM_ERROR2STR(err) \
    (err == TM_EINPROGRESS) ? "TM_EINPROGRESS" : \
    (err == TM_EAGAIN) ? "TM_EAGAIN" : \
    (err == TM_EPERM) ? "TM_EPERM" : \
    (err == TM_ENOENT) ? "TM_ENOENT" : \
    (err == TM_EIO) ? "TM_EIO" : \
    (err == TM_ENXIO) ? "TM_ENXIO" : \
    (err == TM_ENOMEM) ? "TM_ENOMEM" : \
    (err == TM_EACCES) ? "TM_EACCES" : \
    (err == TM_ENOBUFS) ? "TM_ENOBUFS" : \
    (err == TM_ETIMEDOUT) ? "TM_ETIMEDOUT" : \
    (err == TM_EADDRINUSE) ? "TM_EADDRINUSE" : \
    (err == TM_EALREADY) ? "TM_EALREADY" : \
    (err == TM_ENOERROR) ? "TM_ENOERROR" : "UNKNOWN Error"

#define DUMP_BUFF(header, len, data) \
    do { \
        int i = 0; \
        uint8_t *buf = (uint8_t *)data; \
        os_printf("%s: len %ld, buffer:", header, len); \
        while (i < len) \
        { \
            os_printf("%s%x ", (i % 16) ? "" : "\n", buf[i]); \
            i++; \
        } \
        os_printf("%s", ((i % 16) == 1) ? "" : "\n"); \
    } while (0)
#endif

#define NETDEV_ATTACHED         (0)
#define NETDEV_OPENNING         (1)
#define NETDEV_OPENED           (2)
#define NETDEV_CLOSED           (3)
#define NETDEV_DETACHED         (4)

/************************************************/
/* Net Dev Structures                           */         
/************************************************/
enum os_net_stats {
    NET_STATS_RX_PACKETS,
    NET_STATS_RX_BYTES,
    NET_STATS_RX_ERRORS,
    NET_STATS_TX_PACKETS,
    NET_STATS_TX_BYTES,
    NET_STATS_TX_ERRORS
};

enum os_net_dev_type {
    NET_DEV_ETHER = 0,
    NET_DEV_WIFI
};

typedef struct {
    bool_t completed;
    uint32_t len;
    char *buf;
    ttUserBuffer tt_buf;
} rx_t;

typedef struct {
    rx_t comp_rx;
    char macaddr[UW_MAC_ADDR_LEN];

    /* lower layer */
    app_ctx_h app_ctx;
    net_callbacks_t app_cbs;
    enum os_net_dev_type type;

    /* TODO - Check status upon receiving / transferring frames */
    uint8_t status;
} net_ctx_t;

typedef struct {
    uint32_t len;
    mem_desc_t memdesc;
    /* TODO - flag is received as TX param, check if needed */
    int flag;
    net_ctx_t *net_ctx;
} tx_t;

/* OS layer - need to be initialized only once */
static ttUserInterface tr_iface = TM_DEV_NULL_PTR;
static ttUserLinkLayer link_layer;

/* Protect from multiple attaches */
static bool_t netdev_attached = 0;

/* Forward Declerations */
static tx_t *alloc_tx(net_ctx_t *ctx, char *data, int len, int flag);
static void free_tx(tx_t *tx);
/************************************************/
/* OS -> Net Dev APIs                           */         
/************************************************/

static int net_dev_open(ttUserInterface iface_handle)
{
    DBG_V(DPORT_NET, ("net_dev_open: Entered\n"));

    return TM_DEV_OKAY;
}

static int net_dev_close(ttUserInterface iface_handle)
{
    net_ctx_t *net_ctx;
    DECLARE_FNAME("net_dev_close");

    /* Retrieve device net_ctx_t */
    net_ctx = (net_ctx_t *)tfDeviceGetPointer(iface_handle);

    DBG_V(DPORT_NET, ("%s: Entered, ctx %p\n", fname, net_ctx));

    /* TODO - Disable Class Driver */
    /* TODO - Free transfer structures */

    return TM_DEV_OKAY;
}

/* Transmit Ethernet frame */
static int net_dev_send(ttUserInterface iface_handle, char *data, int len, 
    int flag)
{
    int err;
    result_t rc;
    net_ctx_t *net_ctx;
    tx_t *new_tx;
    DECLARE_FNAME("net_dev_send");

    DBG_V(DPORT_NET, ("%s: Entered, data %p, len %ld, flag 0x%x\n", fname, 
        data, len, flag));
    DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF(fname, len, data));

    net_ctx = (net_ctx_t *)tfDeviceGetPointer(iface_handle);

    new_tx = alloc_tx(net_ctx, data, len, flag);
    if (!new_tx)
    {
        err = TM_ENOMEM;
        goto Error;
    }

    rc = net_ctx->app_cbs.tx(net_ctx->app_ctx, &new_tx->memdesc, len, new_tx);
    if (rc)
    {
        DBG_E(DPORT_NET, ("%s: App failed to transfer Ethernet frame - %s\n",
            fname, uwe_str(rc)));
        err = (rc == UWE_NXIO) ? TM_ENXIO : TM_EIO;
        goto Error;
    }

    return TM_DEV_OKAY;

Error:
    if (new_tx)
        free_tx(new_tx);
    return err;
}

static int net_dev_recv(ttUserInterface iface_handle, char **data, int *len, 
    ttUserBufferPtr buf_handle)
{
    net_ctx_t *ctx = (net_ctx_t *)tfDeviceGetPointer(iface_handle);

    KASSERT(ctx->comp_rx.completed, ("net_dev_recv: RX not completed!!!\n"));

    DBG_V(DPORT_NET, ("net_dev_recv: Entered, completed RX size %ld\n", 
        ctx->comp_rx.len));

    /* Fill in the received frame info */
    *data = ctx->comp_rx.buf;
    *len = ctx->comp_rx.len;
    *buf_handle = ctx->comp_rx.tt_buf;

    ctx->comp_rx.completed = 0;

    DBG_V(DPORT_NET, ("net_dev_recv: Finished\n"));

    return TM_DEV_OKAY;
}

static int net_dev_ioctl(ttUserInterface iface_handle, int flag, void *cmd, 
    int cmd_len)
{
    NOT_IMPLEMENTED("net_dev_ioctl");

    return TM_DEV_OKAY;
}

static int net_dev_get_phy_addr(ttUserInterface iface_handle, 
    char *physicalAddress)
{
    net_ctx_t *net_ctx;

    net_ctx = (net_ctx_t *)tfDeviceGetPointer(iface_handle);

    DBG_V(DPORT_NET, ("net_dev_get_phy_addr: Entered\n"));

    os_memcpy(physicalAddress, net_ctx->macaddr, UW_MAC_ADDR_LEN);

    DBG_RUN(DPORT_NET, DL_ERROR, DUMP_BUFF("MAC Address", UW_MAC_ADDR_LEN,
        physicalAddress));

    return TM_DEV_OKAY;
}

/************************************************/
/* Net Application -> Net Dev APIs              */         
/************************************************/
uint32_t net_get_stats(netdev_h dev, enum os_net_stats stat)
{
    NOT_IMPLEMENTED("net_get_stats");

    switch(stat)
    {
    case NET_STATS_RX_PACKETS:
    case NET_STATS_RX_BYTES:
    case NET_STATS_RX_ERRORS:
    case NET_STATS_TX_PACKETS:
    case NET_STATS_TX_BYTES:
    case NET_STATS_TX_ERRORS:
    default:
        return 0;
    }
}

result_t net_rx_complete(netdev_h dev, mem_desc_h membuf, uint32_t size, 
    rx_complete_cb_t cb, void *priv)
{
    int err;
    net_ctx_t *ctx = (net_ctx_t *)dev;
    DECLARE_FNAME("net_rx_complete");

    DBG_V(DPORT_NET, ("%s: Entered, size %ld\n", fname, size));
    DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF(fname, size, membuf->vaddr));

    /* Temp */
    ctx->comp_rx.buf = tfGetEthernetBuffer(&ctx->comp_rx.tt_buf);
    if (!ctx->comp_rx.buf)
    {
        DBG_E(DPORT_NET, ("%s: Failed allocating ETHER buffer\n", fname));
        return UWE_NOMEM;
    }

    /* Save RX */
    os_memcpy(ctx->comp_rx.buf, membuf->vaddr, size);
    DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF("RX", size, ctx->comp_rx.buf));
    ctx->comp_rx.len = size;
    ctx->comp_rx.completed = 1;

    /* Notify Treck, net_dev_recv is called within this context */
    if(tr_iface != TM_DEV_NULL_PTR)
	{
		err = tfRecvInterface(tr_iface);
	    DBG_X(DPORT_NET, ("%s: tfRecvInterface %s %s\n", fname, err ? "Failed" : 
        "Succeeded", err ? TM_ERROR2STR(err) : ""));
	}
    if (cb)
        cb(ctx->app_ctx, membuf, size, priv);

    DBG_V(DPORT_NET, ("%s: Finished\n", fname));

    return UWE_OK;
}

void net_tx_complete(netdev_h dev, void *net_priv, mem_desc_h membuf)
{
    net_ctx_t *net_ctx;
    tx_t *tx = (tx_t *)net_priv;
    DECLARE_FNAME("net_tx_complete");

    KASSERT(tx, ("%s: Null Param\n", fname));

    net_ctx = tx->net_ctx;

    DBG_V(DPORT_NET, ("%s: Entered, ctx %p, data %p\n", fname, net_ctx, 
        membuf->vaddr));

    /* Notify Treck Stack */
    tfSendCompleteInterface(tr_iface, TM_DEV_SEND_COMPLETE_DRIVER);
    /* Free TX, zero buffer */
    free_tx(tx);
}

result_t net_enable(netdev_h dev)
{
    result_t rc;
    int res;
    ttUser32Bit ip = 0, mask = 0;
    net_ctx_t *net_ctx = (net_ctx_t *)dev;
    DECLARE_FNAME("net_enable");

    DBG_V(DPORT_NET, ("%s: Entered\n", fname));

    KASSERT(net_ctx, ("%s: Null dev\n", fname));

    net_ctx->status = NETDEV_OPENNING;

    /* Open Interface - when completed, dhcp_notify_func should be called */
    res = tfOpenInterface(tr_iface, ip, mask, 
        TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB, 1);

    if (res && res != TM_EINPROGRESS)
    {
        DBG_E(DPORT_NET, ("%s: Failed to open DHCP - %s\n", fname,
            TM_ERROR2STR(res)));
        rc = UWE_NXIO;
        goto Error;
    }

    net_ctx->status = NETDEV_OPENED;

    DBG_V(DPORT_NET, ("%s: Completed successful\n", fname));

#ifdef CONFIG_JHOST_WIFI
    if (net_ctx->type == NET_DEV_WIFI)
    {
        /* Notify WiFi scan application that association comleted */
        wifi_scan_app_assoc_completed(net_ctx->app_ctx);
    }
#endif

	MHCMWIF_NotifyUsbEthDeviceStatus(net_ctx->status);

    return UWE_OK;

Error:
    net_disable(net_ctx);
    return rc;
}

void net_disable(netdev_h dev)
{
    net_ctx_t *ctx = (net_ctx_t *)dev;

    DBG_V(DPORT_NET, ("net_disable: Entered\n"));

    if (ctx->status == NETDEV_OPENED)
        tfCloseInterface(tr_iface);

    ctx->status = NETDEV_ATTACHED;
}

void net_detach(netdev_h dev)
{
    net_ctx_t *net_ctx = (net_ctx_t *)dev;

    KASSERT(dev, ("Null param - dev\n"));
    DBG_V(DPORT_NET, ("net_detach: Entered\n"));

#ifdef CONFIG_JHOST_WIFI
    if (net_ctx->type == NET_DEV_WIFI)
        wifi_scan_app_detach(net_ctx->app_ctx);
#endif

    netdev_attached = 0;

    tfDeviceStorePointer(tr_iface, NULL);
    net_ctx->status = NETDEV_DETACHED;

	MHCMWIF_NotifyUsbEthDeviceStatus(net_ctx->status);

    jsafe_enter();
    jfree(net_ctx);
    jsafe_leave();
}


/* Success/failure function for DHCP */
static void dhcp_notify_func(ttUserInterface iface_handle, int err_code)
{
    net_ctx_t *net_ctx;

    net_ctx = (net_ctx_t *)tfDeviceGetPointer(iface_handle);

    if (err_code != TM_ENOERROR)
    {
        /* Error handling - Disable */
        net_disable(net_ctx);

        DBG_E(DPORT_NET, ("dhcp_notify_func: Error %s\n", 
            TM_ERROR2STR(err_code)));

        if (net_ctx->app_cbs.suspend)
            net_ctx->app_cbs.suspend(net_ctx->app_ctx);

        /* Wait for detach to close Treck Interface */
    }
    else
    {
#ifdef DEBUG
        uint8_t ip_address[4];
        ttUserBtEntryPtr boot_entry = tfConfGetBootEntry(iface_handle, 0);

        j_memcpy(ip_address, &boot_entry->btuYiaddr, 4);

        os_printf("dhcp_notify_func: DHCP Successfull, IP: %d.%d.%d.%d\n",
            ip_address[0], ip_address[1], ip_address[2], ip_address[3]);
#endif
        net_ctx->status = NETDEV_OPENED;
    }
}

static result_t Usb_Ethernet_Init(BOOLEAN dhcp_enable)
{
    int os_rc;
    DECLARE_FNAME("Usb_Ethernet_Init");
    /* Treck structure initializations */
    link_layer = tfUseEthernet();
    if (!link_layer)
    {
        DBG_E(DPORT_NET, ("%s: Error initializing Link Layer\n", fname));
        goto Error;
    }

    tr_iface = tfAddInterface("uw_net_dev", link_layer,       
        /* Callbacks */
        net_dev_open, net_dev_close, net_dev_send, net_dev_recv,               
        (ttDevFreeRecvFuncPtr)NULL, net_dev_ioctl, net_dev_get_phy_addr,
        &os_rc);   
    if (os_rc)
    {
        DBG_E(DPORT_NET, ("%s: Failed to add Treck interface - %s\n", fname,
            TM_ERROR2STR(os_rc)));
        goto Error;
    }

    /* Start DHCP */
    if(dhcp_enable == TRUE)
    {
	    os_rc = tfUseDhcp(tr_iface, dhcp_notify_func);
    	if (os_rc)
	    {
    	    DBG_E(DPORT_NET, ("%s: Failed initializing DHCP client %s\n", fname,
            TM_ERROR2STR(os_rc)));
        	goto Error;
	    }
	}
    return UWE_OK;

Error:
    return UWE_NOTSTARTED;
}

result_t net_attach(app_ctx_h app_ctx, net_callbacks_t *callbacks, 
    net_macaddr_t *mac_address, netdev_h *dev)
{
    result_t rc;
    net_ctx_t *net_ctx = NULL;
    DECLARE_FNAME("net_attach");
	DBG_V(DPORT_NET, ("%s: Entered\n", fname));
   /* Initialize Track network stack only on first device attach */

    if (netdev_attached)
    {
        DBG_E(DPORT_NET, ("%s: Trying to attach networking device while one"
            "is already attached\n", fname));
        return UWE_BUSY;
    }

    /* Allocate net_dev softc */
    jsafe_enter();
    net_ctx = jmalloc(sizeof(net_ctx_t), M_ZERO);
    jsafe_leave();
    if (!net_ctx)
    {
        DBG_E(DPORT_NET, ("%s: Failed to allocate net_ctx\n", fname));
        return UWE_NOMEM;
    }

    netdev_attached = 1;
    net_ctx->status = NETDEV_ATTACHED;

    if (!callbacks || !callbacks->tx)
    {
        DBG_E(DPORT_NET, ("%s: Invalid operations structure\n", fname));
        rc = UWE_INVAL;
        goto Error;
    }

    /* Initialize net_ctx */
    net_ctx->app_ctx = app_ctx;
    os_memcpy(&net_ctx->app_cbs, callbacks, sizeof(callbacks));
    os_memcpy(net_ctx->macaddr, mac_address, sizeof(net_macaddr_t));

    /* Store netdev context in iface */
    tfDeviceStorePointer(tr_iface, net_ctx);

    *dev = net_ctx;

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

    return UWE_OK;

Error:
    net_detach(net_ctx);
    return rc;
}

result_t net_dev_init(void)
{
    return UWE_OK;
}

void net_dev_uninit(void)
{  
}

static tx_t *alloc_tx(net_ctx_t *ctx, char *data, int len, int flag)
{
    tx_t *tx;

    jsafe_enter();
    tx = jmalloc(sizeof(tx_t), M_ZERO);
    jsafe_leave();
    
    if (!tx)
    {
        DBG_E(DPORT_NET, ("alloc_tx: Failed to allocate TX structure\n"));
        goto Exit;
    }

    MEM_DESC_SET(&tx->memdesc , data, 0, NULL);
    tx->len = len;
    tx->flag = flag;
    tx->net_ctx = ctx;

Exit:
    return tx;
}

static void free_tx(tx_t *tx)
{
    jsafe_enter();

    jfree((void *)tx);

    jsafe_leave();
}

void net_disable_tx(netdev_h dev)
{
    NOT_IMPLEMENTED("net_disable_tx");
}

int UsbEhernetOpenDevice(BOOLEAN dhcp_enable)
{
	result_t rc;
    DECLARE_FNAME("UsbEhernetOpenDevice");
    if (tr_iface == TM_DEV_NULL_PTR)
    {
        rc = Usb_Ethernet_Init(dhcp_enable);
        if (rc)
        {
            DBG_E(DPORT_NET, ("%s: Failed to initialize Treck network "
                "stack\n", fname));
            return (int)rc;
        }
    }
}

void UsbEhernetCloseDevice(void)
{
	tfCloseInterface(tr_iface);
}

