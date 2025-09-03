/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <port/nds/includes.h>
#include <include/port/os/port_net_dev.h>
#include "jos.h"
#include <protocols/qmi/include/qmi_kernel_api.h>
#include <jclass/jcdc/jcdc_general.h>
#include <uw_host_cdc_qmi.h>
#include <qmi_defs.h>
#include <qmi_internal.h>

#ifdef CONFIG_JHOST_WIFI
#include "wifi_scan_app.h"
#endif

#include <type.h>
#include "ucos.h"

#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"


#include <ucos.h>
#include <include/uw_osw_pnp.h>

#define NOT_IMPLEMENTED(name) \
    DBG_E(DPORT_NET, ("%s: Not implemented\n", (name)))

#ifdef DEBUG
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


typedef void *desc_h;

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
    void *tt_buf;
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

static net_ctx_t *f_current_device = NULL;

/* Protect from multiple attaches */
static bool_t netdev_attached = 0;

/* Forward Declerations */
static tx_t *alloc_tx(net_ctx_t *ctx, char *data, int len, int flag);
static void free_tx(tx_t *tx);

result_t FillCoreDeviceDesc(desc_h dev_h, OSW_PNP_DEV_INFO *pnp_dev);

extern char * MHCMWIF_GetEthernetBuffer(void **userBufferPtr);

/* Transmit Ethernet frame */
int net_dev_send(char *data, int len,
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

    net_ctx = f_current_device;

    if (net_ctx)
    {
        new_tx = alloc_tx(net_ctx, data, len, flag);
        if (!new_tx)
        {
            err = UWE_NOMEM;

            goto Error;
        }

        rc = net_ctx->app_cbs.tx(net_ctx->app_ctx, &new_tx->memdesc, len, new_tx);
        if (rc)
        {
            DBG_E(DPORT_NET, ("%s: App failed to transfer Ethernet frame - %s\n",
                fname, uwe_str(rc)));
            err = (rc == UWE_NXIO) ? UWE_NXIO : UWE_IO;
            goto Error;
        }

        return UWE_OK;
    }


Error:
    if (new_tx)
        free_tx(new_tx);
    return err;
}

int net_dev_recv(char **data, int *len,
    void ** buf_handle)
{
    net_ctx_t *net_ctx;
    net_ctx = f_current_device;
    if (net_ctx)
    {
        KASSERT(net_ctx->comp_rx.completed, ("net_dev_recv: RX not completed!!!\n"));

        DBG_V(DPORT_NET, ("net_dev_recv: Entered, completed RX size %ld\n",
            net_ctx->comp_rx.len));
        
        /* Fill in the received frame info */
        *data = net_ctx->comp_rx.buf;
        *len = net_ctx->comp_rx.len;
        *buf_handle = net_ctx->comp_rx.tt_buf; /* * buf_handle = net_ctx->comp_rx.tt_buf;*/

        net_ctx->comp_rx.completed = 0;

        DBG_V(DPORT_NET, ("net_dev_recv: Finished\n"));
    }
    return UWE_OK;
}

int net_dev_ioctl(int flag, void *cmd,
    int cmd_len)
{
    NOT_IMPLEMENTED("net_dev_ioctl");

    return UWE_OK;
}

int net_dev_get_phy_addr(char *physicalAddress)
{
    net_ctx_t *net_ctx;

    net_ctx = f_current_device;
    if (net_ctx)
    {
        DBG_V(DPORT_NET, ("net_dev_get_phy_addr: Entered\n"));

        os_memcpy(physicalAddress, net_ctx->macaddr, UW_MAC_ADDR_LEN);

        DBG_RUN(DPORT_NET, DL_ERROR, DUMP_BUFF("MAC Address", UW_MAC_ADDR_LEN,
            physicalAddress));
    }
    return UWE_OK;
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
    //DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF(fname, size, membuf->vaddr));

    /* Temp */    
    ctx->comp_rx.buf = MHCMWIF_GetEthernetBuffer(&ctx->comp_rx.tt_buf);
    if (!ctx->comp_rx.buf)
    {
        DBG_E(DPORT_NET, ("%s: Failed allocating ETHER buffer\n", fname));
        return UWE_NOMEM;
    }

    /* Save RX */
    os_memcpy(ctx->comp_rx.buf, membuf->vaddr, size);
    //DBG_RUN(DPORT_NET, DL_EX_VERBOSE, DUMP_BUFF("RX", size, ctx->comp_rx.buf));
    ctx->comp_rx.len = size;
    ctx->comp_rx.completed = 1;

    /* Notify Treck, net_dev_recv is called within this context */
    err = MHCMWIF_NotifyRecvCompleteInterface();
    DBG_V(DPORT_NET, ("%s: Notified treck and status:%d \n", fname,err));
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
    MHCMWIF_NotifySendCompleteInterface();    
    /* Free TX, zero buffer */
    free_tx(tx);
}

result_t net_enable(netdev_h dev)
{
    result_t rc;
    int res;
    net_ctx_t *net_ctx = (net_ctx_t *)dev;
    DECLARE_FNAME("net_enable");

    DBG_V(DPORT_NET, ("%s: Entered\n", fname));

    KASSERT(net_ctx, ("%s: Null dev\n", fname));

    net_ctx->status = NETDEV_OPENNING;

    net_ctx->status = NETDEV_OPENED;

    DBG_V(DPORT_NET, ("%s: Completed successful\n", fname));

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

    DBG_V(DPORT_NET, ("net_disable: Entered\n"));

    MHCMWIF_CloseInterface();
   
    DBG_V(DPORT_NET, ("net_disable: Done\n"));

    ctx->status = NETDEV_ATTACHED;
}

void net_detach(netdev_h dev)
{
    net_ctx_t *net_ctx = (net_ctx_t *)dev;
    QMI_APP_CONTEXT * qmi_ctx = ( QMI_APP_CONTEXT *)(net_ctx->app_ctx);    
    jcdc_dev_softc_t * dev_softc_t = (jcdc_dev_softc_t *)(qmi_ctx->dev_ctx);
    devmon_dev_desc_t  desc;
    OSW_PNP_DEV_INFO core_device_desc = {0};
    UBYTE device_name[] = "eth1";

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
        DBG_V(DPORT_NET, ("USB_ETHERNET_DEVICE IS DETACHED"));

        MHCMWIF_NotifyUsbEthDeviceStatus(net_ctx->status);
        
        /* TODO For USB ethernet we should find proper jungo interfaces 
        Till then used hard coded parameters */
        
        core_device_desc.bus_type  = OSW_BUS_TYPE_USB;
        core_device_desc.bus.usb.device_class = 0xFF;
        core_device_desc.bus.usb.vendor_id = 0x0B95;
        core_device_desc.bus.usb.product_id = 0x7720;
        core_device_desc.bus.usb.device_name = &device_name[0];
        core_device_desc.bus.usb.device_name_length = sizeof(device_name); 
        core_device_desc.bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_NETWORK;  /* Ethernet device */
        MHCMWIF_NotifyPnPDeviceStatus(0, OSW_PNP_DEV_UNPLUGGED,&core_device_desc);

    }
    else
    {
        if(NULL != dev_softc_t)
        {
            if(UWE_OK == QMI_APP_GetDeviceDescriptor(dev_softc_t->device,&desc))
            {
                if(OK == FillCoreDeviceDesc(&desc,&core_device_desc))
                {        
                    if((0x12d1 == core_device_desc.bus.usb.vendor_id) &&
                       (0x140c == core_device_desc.bus.usb.product_id))
                    {
                        /* For GSM dongle, the values from the descriptors may be vendor specific,
                         * give proper values to core 
                         */
                        core_device_desc.bus.usb.device_class = 0x02;  /* Communications Interface Class */
                        core_device_desc.bus.usb.sub_class    = 0x06;  /* Ethernet Networking Control Model */
                        core_device_desc.bus.usb.protocol     = 0x04;  /* GSM 7.07 */
                        core_device_desc.bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_MODEM;  /* Modem device */
                    }
                    MHCMWIF_NotifyPnPDeviceStatus(0, OSW_PNP_DEV_UNPLUGGED,&core_device_desc);
                }
            }
        }
    }
    f_current_device = NULL;

    jsafe_enter();
    jfree(net_ctx);
    jsafe_leave();
}

result_t net_attach(app_ctx_h app_ctx, net_callbacks_t *callbacks,
    net_macaddr_t *mac_address, netdev_h *dev, net_dev_type_t net_dev_type)
{
    result_t rc;
    net_ctx_t *net_ctx = NULL;
    int RetVal = NOT_OK;
    QMI_APP_CONTEXT * qmi_ctx = ( QMI_APP_CONTEXT *)app_ctx;    
    jcdc_dev_softc_t * dev_softc_t = (jcdc_dev_softc_t *)(qmi_ctx->dev_ctx);
    devmon_dev_desc_t  desc;
    OSW_PNP_DEV_INFO core_device_desc = {0};
    UBYTE device_name[] = "eth1";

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
        DBG_V(DPORT_NET, ("USB_ETHERNET_DEVICE IS ATTACHED"));

         /* TODO For USB ethernet we should find proper jungo interfaces 
        Till then used hard coded parameters */
        core_device_desc.bus_type  = OSW_BUS_TYPE_USB;
        core_device_desc.bus.usb.device_class = 0xFF;
        core_device_desc.bus.usb.vendor_id = 0x0B95;
        core_device_desc.bus.usb.product_id = 0x7720; 
        core_device_desc.bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_NETWORK;  /* Ethernet device */
        core_device_desc.bus.usb.device_name = &device_name[0]; 
        core_device_desc.bus.usb.device_name_length = sizeof(device_name); 
        MHCMWIF_NotifyPnPDeviceStatus(0, OSW_PNP_DEV_PLUGGED,&core_device_desc);
     

   }
   else
   {
        DBG_V(DPORT_NET, ("USB_GSM_DEVICE IS ATTACHED"));
        if(NULL != dev_softc_t)
        {
            if(UWE_OK == QMI_APP_GetDeviceDescriptor(dev_softc_t->device,&desc))
            {
               if(OK == FillCoreDeviceDesc(&desc,&core_device_desc))
               {
                   if((0x12d1 == core_device_desc.bus.usb.vendor_id) &&
                      (0x140c == core_device_desc.bus.usb.product_id))
                   {
                       /* For GSM dongle, the values from the descriptors may be vendor specific,
                        * give proper values to core 
                        */
                       core_device_desc.bus.usb.device_class = 0x02;  /* Communications Interface Class */
                       core_device_desc.bus.usb.sub_class    = 0x06;  /* Ethernet Networking Control Model */
                       core_device_desc.bus.usb.protocol     = 0x04;  /* GSM 7.07 */
                       core_device_desc.bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_MODEM;  /* Modem device */
                   }
                    MHCMWIF_NotifyPnPDeviceStatus(0, OSW_PNP_DEV_PLUGGED,&core_device_desc);
                }
            }
        }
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

/**********************************************************************************
 *  Function Name      :  FillCoreDeviceDesc
 *  Description        :  Convert the device descriptor in terms of core device descriptor
 *                  
 *  Arguments          :  Device handle

 *  Modifies           :  pnp_dev
 *  Returns            :  status
 ***********************************************************************************/
result_t FillCoreDeviceDesc(desc_h dev_h, OSW_PNP_DEV_INFO *pnp_dev)
{
    result_t status = NOT_OK;
    devmon_dev_desc_t * dev = (devmon_dev_desc_t *)dev_h;
        
    if (pnp_dev != NULL)
    {

        pnp_dev->bus_type = OSW_BUS_TYPE_USB;

	/*  ULive02085797--[TataSky Glass EPG]Product/Vendor IDs values are not getting updated  */
        pnp_dev->bus.usb.device_name = (UBYTE *)dev->name;
        pnp_dev->bus.usb.device_name_length = sizeof(pnp_dev->bus.usb.device_name);	
		

        /* For the complete list of device classes you can refer the USB specification */
        pnp_dev->bus.usb.device_class = dev->dev_class;
        pnp_dev->bus.usb.sub_class = dev->subclass;
        pnp_dev->bus.usb.product_id = dev->product;
        pnp_dev->bus.usb.vendor_id = dev->vendor;
        pnp_dev->bus.usb.protocol = dev->protocol;
         /*pnp_dev->bus.usb.serial_number_length = strlen(dev->serialNumber);Yet to find out */

        if (dev->speed== USB_SPEED_LOW)
            pnp_dev->bus.usb.busSpeed = OSW_USB_BUS_SPEED_LOW;
        else if (dev->speed == USB_SPEED_FULL)
            pnp_dev->bus.usb.busSpeed = OSW_USB_BUS_SPEED_FULL;
        else if (dev->speed == USB_SPEED_HIGH)
            pnp_dev->bus.usb.busSpeed = OSW_USB_BUS_SPEED_HIGH;

        status = OK;
    }
    
  return status;
}
/**********************************************************************************
 *  Function Name      :  net_get_current_device_app_ctx_h
 *  Description        :  Returns the current device's app_ctx handle
 *                  
 *  Arguments          :  none

 *  Modifies           :  none
 *  Returns            :  app_ctx_h
 ***********************************************************************************/
app_ctx_h net_get_current_device_app_ctx_h()
{
    app_ctx_h current_device_app_ctx = NULL;
        
    if(f_current_device != NULL)
    {
        current_device_app_ctx = f_current_device->app_ctx;
    }
    
    return(current_device_app_ctx);
}
/**********************************************************************************
 *  Function Name      :  net_dhcp_status
 *  Description        :  Update the status as device opened
 *                  
 *  Arguments          :  none

 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void net_dhcp_status(void)
{
    net_ctx_t *net_ctx;

    net_ctx = f_current_device;
    net_ctx->status = NETDEV_OPENED;
}

