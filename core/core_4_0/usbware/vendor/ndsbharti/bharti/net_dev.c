/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <port/nds/includes.h>
#include <include/port/os/port_net_dev.h>
#include "jos.h"
#ifdef CONFIG_JHOST_WIFI
#include "wifi_scan_app.h"
#endif
#include <TYPE.H>

#include "type.h"
#include "ucos.h"

/* PORTING */
#include "device.h"

/* PORTING */
#include "xtvtypes.h"

#include "apitype.h"
#include "apiofs.h"
/* PORTING */
#include "apisvm.h"

#include "coretask.h"

#include <ucos.h>
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trmacro.h"
#include "netutils.h"
#include "ipevent.h"
#include "ip_util.h"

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


/* 4 bytes of trailer included for CRC
    NOTE !!! - EthernetSend doesn't work without this.. */
#define ETHERNET_SEND_TRAILER_SIZE 4


/* Send & Recieve Buffers */
#define NUM_FULL_ETH_RECV_BUF   96
#define NUM_SMALL_ETH_RECV_BUF  32
#define ETH_SMALL_BUFFER_SIZE   256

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


typedef struct
{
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
    net_dev_type_t type;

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

typedef struct tagQmiSetting
{
    char ip_addr[20];
    char gateway[20];
    char subnet_mask[20];
    char primary_dns[20];
    char secondary_dns[20];

}QMI_SETTINGS;


typedef struct tagGSMConnParam
{
    char *apn_name;
    char *user_name;
    char *password;
    char *dial_string;
}GSM_CONN_PARAM;

STATUS USBGSM_ConnectNetwork(GSM_CONN_PARAM *config_param);
STATUS USBGSM_CloseNetwork(void);

extern STATUS MHCMWIF_NotifyUsbEthDeviceStatus(unsigned char UsbEthDeviceStatus);
extern int QMI_APP_StartNetwork (app_ctx_h app_ctx, GSM_CONN_PARAM *config_param);
extern int QMI_APP_StopNetwork(app_ctx_h app_ctx);


OS_EVENT    *dhcp_sem = NULL;

/* OS layer - need to be initialized only once */
static ttUserInterface tr_iface = TM_DEV_NULL_PTR;
static ttUserLinkLayer link_layer;
static net_ctx_t *f_current_device = NULL;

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
    /* DBG_V(DPORT_NET, ("net_dev_open: Entered\n")); */

    return TM_DEV_OKAY;
}

static int net_dev_close(ttUserInterface iface_handle)
{
    net_ctx_t *net_ctx;
    DECLARE_FNAME("net_dev_close");

    net_ctx = f_current_device;

    /* DBG_V(DPORT_NET, ("%s: Entered, ctx %p\n", fname, net_ctx)); */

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

    /* DBG_V(DPORT_NET, ("%s: Entered, data %p, len %ld, flag 0x%x\n", fname,data, len, flag)); */
    /* DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF(fname, len, data)); */

    net_ctx = f_current_device;

    if (net_ctx)
    {
    new_tx = alloc_tx(net_ctx, data, len, flag);
    if (!new_tx)
    {
        err = TM_ENOMEM;

        goto Error;
    }

    rc = net_ctx->app_cbs.tx(net_ctx->app_ctx, &new_tx->memdesc, len, new_tx);
    if (rc)
    {
        /* DBG_E(DPORT_NET, ("%s: App failed to transfer Ethernet frame - %s\n",fname, uwe_str(rc))); */
        err = (rc == UWE_NXIO) ? TM_ENXIO : TM_EIO;
        goto Error;
    }

    return TM_DEV_OKAY;
    }


Error:
    if (new_tx)
        free_tx(new_tx);
    return err;
}

static int net_dev_recv(ttUserInterface iface_handle, char **data, int *len,
    ttUserBufferPtr buf_handle)
{

    net_ctx_t *net_ctx;
    net_ctx = f_current_device;
	if (net_ctx)
	{
	    KASSERT(net_ctx->comp_rx.completed, ("net_dev_recv: RX not completed!!!\n"));

    /*DBG_V(DPORT_NET, ("net_dev_recv: Entered, completed RX size %ld\n",net_ctx->comp_rx.len)); */


    /* Fill in the received frame info */
	    *data = net_ctx->comp_rx.buf;
	    *len = net_ctx->comp_rx.len;
	    *buf_handle = net_ctx->comp_rx.tt_buf;

	    net_ctx->comp_rx.completed = 0;

    /* DBG_V(DPORT_NET, ("net_dev_recv: Finished\n")); */
	}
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

    net_ctx = f_current_device;

	if (net_ctx)
	{
    /* DBG_V(DPORT_NET, ("net_dev_get_phy_addr: Entered\n")); */

    os_memcpy(physicalAddress, net_ctx->macaddr, UW_MAC_ADDR_LEN);

    /* DBG_RUN(DPORT_NET, DL_ERROR, DUMP_BUFF("MAC Address", UW_MAC_ADDR_LEN,physicalAddress)); */
	}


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

    /* DBG_V(DPORT_NET, ("%s: Entered, size %ld\n", fname, size)); */
    /* DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF(fname, size, membuf->vaddr)); */

    /* Temp */
    ctx->comp_rx.buf = tfGetEthernetBuffer(&ctx->comp_rx.tt_buf);
    if (!ctx->comp_rx.buf)
    {
        /* DBG_E(DPORT_NET, ("%s: Failed allocating ETHER buffer\n", fname)); */
        return UWE_NOMEM;
    }

    /* Save RX */
    os_memcpy(ctx->comp_rx.buf, membuf->vaddr, size);
    /* DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF("RX", size, ctx->comp_rx.buf)); */
    ctx->comp_rx.len = size;
    ctx->comp_rx.completed = 1;

    /* Notify Treck, net_dev_recv is called within this context */
    if(tr_iface != TM_DEV_NULL_PTR)
	{
		err = tfRecvInterface(tr_iface);
	    /* DBG_X(DPORT_NET, ("%s: tfRecvInterface %s %s\n", fname, err ? "Failed" : "Succeeded", err ? TM_ERROR2STR(err) : "")); */
	}
    if (cb)
        cb(ctx->app_ctx, membuf, size, priv);

    /* DBG_V(DPORT_NET, ("%s: Finished\n", fname)); */

    return UWE_OK;
}

void net_tx_complete(netdev_h dev, void *net_priv, mem_desc_h membuf)
{
    net_ctx_t *net_ctx;
    tx_t *tx = (tx_t *)net_priv;
    DECLARE_FNAME("net_tx_complete");

    KASSERT(tx, ("%s: Null Param\n", fname));

    net_ctx = tx->net_ctx;

    /* DBG_V(DPORT_NET, ("%s: Entered, ctx %p, data %p\n", fname, net_ctx,membuf->vaddr)); */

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

    /* DBG_V(DPORT_NET, ("%s: Entered\n", fname)); */

    KASSERT(net_ctx, ("%s: Null dev\n", fname));

    net_ctx->status = NETDEV_OPENNING;

    net_ctx->status = NETDEV_OPENED;

    /* DBG_V(DPORT_NET, ("%s: Completed successful\n", fname)); */

#ifdef CONFIG_JHOST_WIFI
    if (net_ctx->type == NET_DEV_WIFI)
    {
        /* Notify WiFi scan application that association comleted */
        wifi_scan_app_assoc_completed(net_ctx->app_ctx);
    }
#endif


    return UWE_OK;

Error:
    net_disable(net_ctx);
    return rc;
}

void net_disable(netdev_h dev)
{
    net_ctx_t *ctx = (net_ctx_t *)dev;

    /* DBG_V(DPORT_NET, ("net_disable: Entered\n")); */

    if (tr_iface != TM_DEV_NULL_PTR)
        {
        tfCloseInterface(tr_iface);
        }
    /* DBG_V(DPORT_NET, ("net_disable: Done\n")); */

    ctx->status = NETDEV_ATTACHED;
}

void net_detach(netdev_h dev)
{
    net_ctx_t *net_ctx = (net_ctx_t *)dev;
    IP_PL_INTERFACE_STATUS pl;

    KASSERT(dev, ("Null param - dev\n"));
    DBG_V(DPORT_NET, ("net_detach: Entered\n"));

#ifdef CONFIG_JHOST_WIFI
    if (net_ctx->type == NET_DEV_WIFI)
        wifi_scan_app_detach(net_ctx->app_ctx);
#endif

    netdev_attached = 0;

    net_ctx->status = NETDEV_DETACHED;

	if(NET_DEV_ETHER == net_ctx->type)
	{
            pl.ifType = IP_IF_ETHERNET;
            pl.operStatus = IP_IF_DOWN;

            DBG_V(DPORT_NET, ("USB_ETHERNET_DEVICE IS DETACHED"));

            OSQEasyPostDlyLoop(&pl, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE,
                           IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);
    }
	MHCMWIF_NotifyUsbEthDeviceStatus(net_ctx->status);
    f_current_device = NULL;

    jsafe_enter();
    jfree(net_ctx);
    jsafe_leave();
}


/* Success/failure function for DHCP */
static void dhcp_notify_func(ttUserInterface iface_handle, int err_code)
{
    net_ctx_t *net_ctx;

    net_ctx = f_current_device;

    if (err_code != TM_ENOERROR)
    {
        /* Error handling - Disable */
        net_disable(net_ctx);

        DBG_E(DPORT_NET, ("dhcp_notify_func: Error %s\n",TM_ERROR2STR(err_code)));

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
        OSSemPost(dhcp_sem);
    }
}

static result_t Usb_Ethernet_Init(BOOLEAN dhcp_enable)
{
    int os_rc;
    DECLARE_FNAME("Usb_Ethernet_Init");

    if (tr_iface == TM_DEV_NULL_PTR)
    {

        dhcp_sem    = OSSemCreate(0);

    /* Treck structure initializations */
    link_layer = tfUseEthernet();
    if (!link_layer)
    {
        DBG_E(DPORT_NET, ("%s: Error initializing Link Layer\n", fname));
        goto Error;
    }

        tr_iface = tfAddInterface(
                            "uw_net_dev",
                            link_layer,
        /* Callbacks */
                            net_dev_open,
                            net_dev_close,
                            net_dev_send,
                            net_dev_recv,
                            (ttDevFreeRecvFuncPtr)NULL,
                            net_dev_ioctl,
                            net_dev_get_phy_addr,
        &os_rc);
    if (os_rc)
    {
        DBG_E(DPORT_NET, ("%s: Failed to add Treck interface - %s\n", fname,
            TM_ERROR2STR(os_rc)));
        goto Error;
    }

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
    net_macaddr_t *mac_address, netdev_h *dev, net_dev_type_t net_dev_type)
{
    result_t rc;
    net_ctx_t *net_ctx = NULL;
    IP_PL_INTERFACE_STATUS pl;
    int RetVal = NOT_OK;

    DECLARE_FNAME("\n net_attach \n");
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
    net_ctx = (net_ctx_t *)jmalloc(sizeof(net_ctx_t), M_ZERO);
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
    net_ctx->type = net_dev_type;

    /* Store netdev context in iface */
    f_current_device    = net_ctx;

    *dev = net_ctx;


   /* Identify the device type and act accordingly */
   if(NET_DEV_ETHER == net_dev_type)
   {
        pl.ifType = IP_IF_ETHERNET;
        pl.operStatus = IP_IF_UP;
        DBG_V(DPORT_NET, ("USB_ETHERNET_DEVICE IS ATTACHED"));

        OSQEasyPostDlyLoop(&pl, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE,
                           IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);

   }
   else
   {
        DBG_V(DPORT_NET, ("USB_GSM_DEVICE IS ATTACHED"));
   }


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
            DBG_E(DPORT_NET, ("%s: Failed to attach to WiFi scanning ""application\n"));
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
        /* DBG_E(DPORT_NET, ("alloc_tx: Failed to allocate TX structure\n")); */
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
    STATUS status = NOT_OK;
    result_t eth_res = UWE_OK;
    ULONG error_code = TM_ENOERROR;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    UBYTE sem_err;

    do
    {

        if((NULL == f_current_device) || (NET_DEV_ETHER != f_current_device->type))
        {
            /* NO USB ETHERNET Device Attached !*/
            break;
        }

        eth_res = Usb_Ethernet_Init(FALSE);

        if (eth_res != UWE_OK)
        {
            break;
        }

        tfPoolCreate(tr_iface,
                    NUM_FULL_ETH_RECV_BUF,
                    NUM_SMALL_ETH_RECV_BUF,
                    TM_ETHER_MAX_PACKET_CRC,
                    ETH_SMALL_BUFFER_SIZE,
                    0,
                    TM_POOL_REFILL_IN_LINE);


        /* 4 bytes of trailer for Ethernet packet CRC */
        tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE,
                        (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);

        tfSetIfMtu(tr_iface, 1500);


        tfUseDhcp(tr_iface, dhcp_notify_func);

        error_code = tfOpenInterface(tr_iface,
                                      0,
                                      0,
                                      TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                      1);

        if ((error_code != TM_EINPROGRESS) && (error_code != TM_ENOERROR))
        {
            break;
        }

        OSSemPend(dhcp_sem, (300 * 100), &sem_err);

        if (sem_err == OS_NO_ERR)
        {
            status = OK;
            ip_status = NU_IP_EV_IPADDR_ACQUIRED;
        }

    }while(FALSE);

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_1, ip_status);
    DBG_V(DPORT_NET, ("UsbEhernetOpenDevice : Status : %d\n",status));
    return status;
}

void UsbEhernetCloseDevice(void)
    {
    tfCloseInterface(tr_iface);
}



/******************************************************************************
 *
 *  Function Name : USBGSM_ConnectNetwork
 *  Description   : This function is for starting the network over USB GSM.
 *
 *  Input Params  : configuration parameters
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS USBGSM_ConnectNetwork(GSM_CONN_PARAM *config_param)
{
    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    ULONG error_code = TM_ENOERROR;
    result_t    eth_res;
    UBYTE sem_err;


    do
    {

        if((NULL == f_current_device) || (NET_DEV_ETHER == f_current_device->type))
        {
            /* NO USB GSM Device Attached !*/
            break;
        }

        /* Start the network */
        eth_res = QMI_APP_StartNetwork(
                        f_current_device->app_ctx,
                        config_param);

        if (eth_res != UWE_OK)
        {
            break;
        }

        eth_res = Usb_Ethernet_Init(FALSE);

        if (eth_res != UWE_OK)
        {
            break;
        }

        tfPoolCreate(tr_iface,
                    NUM_FULL_ETH_RECV_BUF,
                    NUM_SMALL_ETH_RECV_BUF,
                    TM_ETHER_MAX_PACKET_CRC,
                    ETH_SMALL_BUFFER_SIZE,
                    0,
                    TM_POOL_REFILL_IN_LINE);


        /* 4 bytes of trailer for Ethernet packet CRC */
        tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE,
                        (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);

        tfSetIfMtu(tr_iface, 1500);


        tfUseDhcp(tr_iface, dhcp_notify_func);

        error_code = tfOpenInterface(tr_iface,
                                      0,
                                      0,
                                      TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                      1);

        OSSemPend(dhcp_sem, (300 * 100), &sem_err);

        if (sem_err == OS_NO_ERR)
        {
            status= OK;
            ip_status = NU_IP_EV_IPADDR_ACQUIRED;
        }


    }while(FALSE);

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_1, ip_status);
    DBG_V(DPORT_NET, ("USBGSM_ConnectNetwork : Status : %d\n",status));
    return status;
}

STATUS USBGSM_CloseNetwork (void)
{
    /* Close the inteface */
    if (tr_iface != TM_DEV_NULL_PTR)
{
	tfCloseInterface(tr_iface);
    }

    if (f_current_device != NULL)
    {
        /* stop the GSM network */
        QMI_APP_StopNetwork(f_current_device->app_ctx);
    }

    return OK;
}

