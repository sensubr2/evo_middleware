/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jeth.h"
#include "jeth_adapter.h"
#include "jeth_mii.h"

#ifdef CONFIG_NET_TX_SAFE
#define TX_SAFE_ENTER
#define TX_SAFE_LEAVE
#else
#define TX_SAFE_ENTER   jsafe_enter()
#define TX_SAFE_LEAVE   jsafe_leave()
#endif

/***************************************************************************/
/* Standard net interface                                                  */
/***************************************************************************/

static result_t tx(app_ctx_h app_ctx, mem_desc_h data, uint32_t length, 
    void *net_priv)
{
    jeth_iface_t *iface = (jeth_iface_t *)app_ctx;
    result_t rc;
    
    DBG_V(DHOST_ETH, ("tx: Enter\n"));

    TX_SAFE_ENTER;

    if (!iface)
    {
        DBG_E(DHOST_ETH, ("tx: Invalid iface context\n"));
        rc = UWE_INVAL;
        goto Exit;
    }

    if (!data)
    {
        DBG_E(DHOST_ETH, ("tx: Invalid buffer\n"));
        rc = UWE_INVAL;
        goto Exit;
    }

    if (!iface->ad->hw_tx)
    {
        DBG_E(DHOST_ETH, ("tx: No transfer method\n"));
        rc = UWE_NOTSUP;
        goto Exit;
    }

    if (!iface->dev_attached)
    {
        DBG_E(DHOST_ETH, ("tx: No device\n"));
        rc = UWE_NODEV;
        goto Exit;
    }

    rc = iface->ad->hw_tx(iface->hw, data, length, net_priv);

    DBG_IF(rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("tx: transmit failed (%d)\n", rc));
    }

 Exit:

    TX_SAFE_LEAVE;

    DBG_V(DHOST_ETH, ("tx: Done %d\n", rc));
    
    return rc;
}

static void abort_tx(app_ctx_h app_ctx)
{
    DBG_V(DHOST_ETH, ("abort_tx: Enter\n"));
    DBG_V(DHOST_ETH, ("abort_tx: Ok\n"));
}

static void suspend(app_ctx_h app_ctx)
{
    jeth_iface_t *iface = (jeth_iface_t *)app_ctx;
    result_t rc;

    DBG_V(DHOST_ETH, ("suspend: Enter\n"));

    jsafe_enter();

    if (!iface)
    {
        DBG_E(DHOST_ETH, ("suspend: Invalid iface context\n"));
        rc = UWE_INVAL;
        goto Exit;
    }

    if (!iface->ad->hw_suspend)
    {
        DBG_E(DHOST_ETH, ("suspend: No 'suspend' method\n"));
        rc = UWE_NOTSUP;
        goto Exit;
    }

    if (!iface->dev_attached)
    {
        DBG_E(DHOST_ETH, ("suspend: No device\n"));
        rc = UWE_NODEV;
        goto Exit;
    }

    rc = iface->ad->hw_suspend(iface->hw);

    DBG_IF(rc != UWE_OK)
        DBG_E(DHOST_ETH, ("suspend: HW layer failed (%d)\n", rc));

 Exit:

    jsafe_leave();

    DBG_V(DHOST_ETH, ("suspend: Done %d\n", rc));
}

static result_t resume(app_ctx_h app_ctx)
{
    jeth_iface_t *iface = (jeth_iface_t *)app_ctx;
    result_t rc;

    DBG_V(DHOST_ETH, ("resume: Enter\n"));

    jsafe_enter();

    if (!iface)
    {
        DBG_E(DHOST_ETH, ("resume: Invalid iface context\n"));
        rc = UWE_INVAL;
        goto Exit;
    }

    if (!iface->ad->hw_resume)
    {
        DBG_E(DHOST_ETH, ("resume: No 'resume' method\n"));
        rc = UWE_NOTSUP;
        goto Exit;
    }

    if (!iface->dev_attached)
    {
        DBG_E(DHOST_ETH, ("resume: No device\n"));
        rc = UWE_NODEV;
        goto Exit;
    }

    rc = iface->ad->hw_resume(iface->hw);

    DBG_IF(rc != UWE_OK)
        DBG_E(DHOST_ETH, ("resume: HW layer failed (%d)\n", rc));

 Exit:

    jsafe_leave();

    DBG_V(DHOST_ETH, ("resume: Done %d\n", rc));
   
    return UWE_OK;
}

static result_t set_mac_address(app_ctx_h app_ctx, net_macaddr_t mac_address)
{
    jeth_iface_t *iface = (jeth_iface_t *)app_ctx;
    result_t rc;

    DBG_V(DHOST_ETH, ("set_mac_address: Enter\n"));

    jsafe_enter();

    if (!iface)
    {
        DBG_E(DHOST_ETH, ("set_mac_address: Invalid iface context\n"));
        rc = UWE_INVAL;
        goto Exit;
    }

    if (!iface->ad->hw_set_mac_address)
    {
        DBG_W(DHOST_ETH, ("set_mac_address: Not supported by hardware\n"));
        rc = UWE_NOTSUP;
        goto Exit;
    }

    if (!iface->dev_attached)
    {
        DBG_E(DHOST_ETH, ("set_mac_address: No device\n"));
        rc = UWE_NODEV;
        goto Exit;
    }

    rc = iface->ad->hw_set_mac_address(iface->hw, mac_address);

    DBG_IF(rc != UWE_OK)
        DBG_E(DHOST_ETH, ("set_mac_address: HW layer failed (%d)\n", rc));

 Exit:

    jsafe_leave();

    DBG_V(DHOST_ETH, ("set_mac_address: Ok\n"));
    
    return rc;
}

static result_t set_mcast_mode(app_ctx_h app_ctx, net_rx_info_t *mode)
{
    jeth_iface_t *iface = (jeth_iface_t *)app_ctx;
    result_t rc;

    DBG_V(DHOST_ETH, ("set_mcast_mode: Enter\n"));

    jsafe_enter();

    if (!iface)
    {
        DBG_E(DHOST_ETH, ("set_mcast_mode: Invalid iface context\n"));
        rc = UWE_INVAL;
        goto Exit;
    }

    if (!mode)
    {
        DBG_E(DHOST_ETH, ("set_mcast_mode: Invalid mode\n"));
        rc = UWE_INVAL;
        goto Exit;
    }

    if (!iface->ad->hw_set_mcast_mode)
    {
        DBG_E(DHOST_ETH, ("set_mcast_mode: No 'set mcast mode' method\n"));
        rc = UWE_NOTSUP;
        goto Exit;
    }

    if (!iface->dev_attached)
    {
        DBG_E(DHOST_ETH, ("set_mcast_mode: No device\n"));
        rc = UWE_NODEV;
        goto Exit;
    }

    rc = iface->ad->hw_set_mcast_mode(iface->hw, mode);

    DBG_IF(rc != UWE_OK)
        DBG_E(DHOST_ETH, ("set_mcast_mode: HW layer failed (%d)\n", rc));

 Exit:

    jsafe_leave();

    DBG_V(DHOST_ETH, ("set_mcast_mode: Done %d\n", rc));
    
    return rc;
}

static net_callbacks_t net_ops = {
    tx, 
    suspend,
    resume,
    abort_tx,
    set_mac_address,
    set_mcast_mode
};

/***************************************************************************/
/* HW Layer interface                                                      */
/***************************************************************************/

result_t jeth_iface_attach(jeth_adapter_t *ad, jeth_hw_t *hw,
    jeth_iface_t **ifaceh)
{
    result_t rc = UWE_OK;
    jeth_iface_t *iface;
    
    DBG_V(DHOST_ETH, ("jeth_iface_attach: Enter\n"));

    iface = (jeth_iface_t *)jmalloc(sizeof(jeth_iface_t), M_ZERO);

    if (!iface)
        return UWE_NOMEM;

    iface->ad = ad;
    iface->hw = hw;

    if (!ad->hw_get_mac_address)
    {
        DBG_E(DHOST_ETH, ("jeth_iface_attach: hw_get_mac_address - "
            "not found\n"));
        rc = UWE_INVAL;
        goto Error;
    }

    rc = ad->hw_get_mac_address(hw, iface->dev_addr);

    if (rc != UWE_OK)
        goto Error;
    
    DBG_I(DHOST_ETH, ("jeth_iface_attach: Device attached, mac: "
        "%02X:%02X:%02X:%02X:%02X:%02X\n", iface->dev_addr[0],
        iface->dev_addr[1], iface->dev_addr[2], iface->dev_addr[3],
        iface->dev_addr[4], iface->dev_addr[5]));

    rc = jeth_mii_init(iface);

    switch (rc)
    {
    case UWE_OK:
        break;

    case UWE_NOTSUP:
        DBG_W(DHOST_ETH, ("jeth_iface_attach: mii not supported\n"));
        rc = UWE_OK;
        break;

    default:
        DBG_E(DHOST_ETH, ("jeth_iface_attach: mii init failed\n"));
        goto Error;
    }

    jsafe_leave();
	/* Added the dev type param */
    rc = net_attach((app_ctx_h)iface, &net_ops,
        (net_macaddr_t *)iface->dev_addr, &iface->dev_ctx, NET_DEV_ETHER);
    jsafe_enter();

    if (rc)
        goto Error;

    iface->dev_attached = 1;

    *ifaceh = iface;

    DBG_V(DHOST_ETH, ("jeth_iface_attach: OK\n"));

    return UWE_OK;

Error:

    DBG_E(DHOST_ETH, ("jeth_iface_attach: Fail %d\n", rc));

    jeth_iface_detach(iface);

    return rc;
}

void jeth_iface_detach(jeth_iface_t *iface)
{
    DBG_V(DHOST_ETH, ("jeth_iface_detach: Enter\n"));

    if (!iface)
        return;

    iface->dev_attached = 0;

    jsafe_leave();
    net_disable_tx(iface->dev_ctx);
    net_disable(iface->dev_ctx);
    net_detach(iface->dev_ctx);
    jsafe_enter();

    jfree(iface);

    DBG_V(DHOST_ETH, ("jeth_iface_detach: Ok\n"));
}

void jeth_iface_link_up(jeth_iface_t *iface)
{
    DBG_V(DHOST_ETH, ("jeth_iface_link_up: Enter\n"));

    iface->dev_connected = 1;
    jsafe_leave();
    net_enable(iface->dev_ctx);
    jsafe_enter();

    DBG_V(DHOST_ETH, ("jeth_iface_link_up: Ok\n"));
}

void jeth_iface_link_down(jeth_iface_t *iface)
{
    DBG_V(DHOST_ETH, ("jeth_iface_link_down: Enter\n"));

    iface->dev_connected = 1;
    jsafe_leave();
    net_disable(iface->dev_ctx);
    jsafe_enter();

    DBG_V(DHOST_ETH, ("jeth_iface_link_down: Ok\n"));
}

void jeth_iface_rx_complete(jeth_iface_t *iface, mem_desc_h data,
    uint16_t length)
{
    DBG_V(DHOST_ETH, ("jeth_iface_rx_complete: Enter\n"));
    
    if ((!data) || (!data->vaddr) || (!length))
    {
        DBG_E(DHOST_ETH, ("jeth_iface_rx_complete: Invalid data\n"));
        return;
    }

    jsafe_leave();
    net_rx_complete(iface->dev_ctx, data, length, NULL, NULL);
    jsafe_enter();
    
    DBG_V(DHOST_ETH, ("jeth_iface_rx_complete: Ok\n"));
}

void jeth_iface_tx_complete(jeth_iface_t *iface, mem_desc_h data, void *priv)
{
    DBG_V(DHOST_ETH, ("jeth_iface_tx_complete: Enter\n"));
    
    TX_SAFE_LEAVE;
    net_tx_complete(iface->dev_ctx, priv, data);
    TX_SAFE_ENTER;
    
    DBG_V(DHOST_ETH, ("jeth_iface_tx_complete: Ok\n"));
}
