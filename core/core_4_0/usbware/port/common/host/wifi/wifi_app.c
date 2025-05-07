/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */

#include <jos.h>
#include <uw_host_wifi.h>
#include <port/include/os/port_net_dev.h>

#ifdef CONFIG_NET_TX_SAFE
#define TX_SAFE_ENTER
#define TX_SAFE_LEAVE
#else
#define TX_SAFE_ENTER   jsafe_enter()
#define TX_SAFE_LEAVE   jsafe_leave()
#endif


/***************************************************************************/
/* Internal data                                                           */
/***************************************************************************/

typedef struct {
    uwh_wifi_app_context_t      *app_ctx;
    uint8_t                     dev_addr[UWH_WIFI_MAC_ADDR_LEN];
    bool_t                      dev_attached;
    bool_t                      dev_connected;
    netdev_h                    dev_ctx;
    mem_desc_t                  up_buff;
} priv_context_t;

typedef struct priv_tx_context_s {
    priv_context_t              *priv_ctx;
    mem_desc_h                  membuf;
    uint32_t                    size;
    void                        *net_priv;
} priv_tx_context_t;

/***************************************************************************/
/* Internal functions                                                      */
/***************************************************************************/

static result_t get_priv_ctx(uwh_wifi_app_context_t *app_ctx,
    priv_context_t **priv_ctx)
{
#ifdef DEBUG
    if (!app_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("get_priv_ctx: app_ctx is NULL\n"));
        return UWE_INVAL;
    }

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("get_priv_ctx: invalid out pointer\n"));
        return UWE_INVAL;
    }

    if (!app_ctx->app_h)
    {
        DBG_E(DHOST_WIFI_APP, ("get_priv_ctx: app_ctx->app_h is NULL\n"));
        return UWE_INVAL;
    }
#endif

    *priv_ctx = (priv_context_t *)app_ctx->app_h;

    return UWE_OK;
}

/***************************************************************************/
/* WiFi interface                                                          */
/***************************************************************************/

static result_t set_phy_mode(app_ctx_h app_ctx, uwh_wifi_phy_mode_t phy_mode,
    uint8_t ch_list_id)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("set_phy_mode: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("set_phy_mode: Invalid context\n"));
        return UWE_INVAL;
    }

    jsafe_enter();
    rc = uwh_wifi_set_phy_mode(priv_ctx->app_ctx, phy_mode, ch_list_id);
    jsafe_leave();
    
    DBG_V(DHOST_WIFI_APP, ("set_phy_mode: Done (%d)\n", rc));

    return rc;
}

static result_t update_assoc_info(app_ctx_h app_ctx, uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("update_assoc_info: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("update_assoc_info: Invalid context\n"));
        return UWE_INVAL;
    }

    jsafe_enter();
    rc = uwh_wifi_update_assoc_info(priv_ctx->app_ctx, bss);
    jsafe_leave();
    
    DBG_V(DHOST_WIFI_APP, ("update_assoc_info: Done (%d)\n", rc));

    return rc;
}

static result_t bssid_list_scan(app_ctx_h app_ctx)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("bssid_list_scan: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("bssid_list_scan: Invalid context\n"));
        return UWE_INVAL;
    }

    jsafe_enter();
    rc = uwh_wifi_bssid_list_scan(priv_ctx->app_ctx);
    jsafe_leave();
    
    DBG_V(DHOST_WIFI_APP, ("bssid_list_scan: Done (%d)\n", rc));

    return rc;
}

static result_t bssid_list_get_first(app_ctx_h app_ctx,
    uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("bssid_list_get_first: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("bssid_list_get_first: Invalid context\n"));
        return UWE_INVAL;
    }

    jsafe_enter();
    rc = uwh_wifi_bssid_list_get_first(priv_ctx->app_ctx, bss);
    jsafe_leave();
    
    DBG_V(DHOST_WIFI_APP, ("bssid_list_get_first: Done (%d)\n", rc));

    return rc;
}

static result_t bssid_list_get_next(app_ctx_h app_ctx,
    uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("bssid_list_get_next: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("bssid_list_get_next: Invalid context\n"));
        return UWE_INVAL;
    }

    jsafe_enter();
    rc = uwh_wifi_bssid_list_get_next(priv_ctx->app_ctx, bss);
    jsafe_leave();
    
    DBG_V(DHOST_WIFI_APP, ("bssid_list_get_next: Done (%d)\n", rc));

    return rc;
}

static result_t associate(app_ctx_h app_ctx, uwh_wifi_bss_info_t *bss)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("associate: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("associate: Invalid context\n"));
        return UWE_INVAL;
    }

    jsafe_enter();
    rc = uwh_wifi_associate(priv_ctx->app_ctx, bss);
    jsafe_leave();
    
    DBG_V(DHOST_WIFI_APP, ("associate: Done (%d)\n", rc));

    return rc;
}

static result_t disassociate(app_ctx_h app_ctx)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("disassociate: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("disassociate: Invalid context\n"));
        return UWE_INVAL;
    }

    jsafe_enter();
    rc = uwh_wifi_disassociate(priv_ctx->app_ctx);
    jsafe_leave();
    
    DBG_V(DHOST_WIFI_APP, ("disassociate: Done (%d)\n", rc));

    return rc;
}

static uwh_wifi_extension_cb_t wifi_ext = {
    set_phy_mode,
    update_assoc_info, 
    bssid_list_scan,
    bssid_list_get_first,
    bssid_list_get_next,
    associate,
    disassociate
};

/***************************************************************************/
/* Standard net interface                                                  */
/***************************************************************************/

static result_t tx(app_ctx_h app_ctx, mem_desc_h membuf, uint32_t size, 
    void *net_priv)
{
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;
    priv_tx_context_t *priv_tx_ctx;
    result_t rc;
    
    DBG_V(DHOST_WIFI_APP, ("tx: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("tx: Invalid context\n"));
        return UWE_INVAL;
    }

    if (!membuf)
    {
        DBG_E(DHOST_WIFI_APP, ("tx: Invalid buffer\n"));
        return UWE_INVAL;
    }

    if (!priv_ctx->dev_attached)
    {
        DBG_E(DHOST_WIFI_APP, ("tx: No device\n"));
        return UWE_NODEV;
    }

    priv_tx_ctx = (priv_tx_context_t *)jmalloc(sizeof(priv_tx_context_t),
        M_ZERO);

    if (!priv_tx_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("tx: No memory\n"));
        return UWE_NOMEM;
    }

    priv_tx_ctx->priv_ctx = priv_ctx;
    priv_tx_ctx->membuf = membuf;
    priv_tx_ctx->size = size;
    priv_tx_ctx->net_priv = net_priv;

    TX_SAFE_ENTER;
    rc = uwh_wifi_start_xmit(priv_ctx->app_ctx, (uint8_t *)membuf->vaddr,
        size, (uwh_wifi_tx_h)priv_tx_ctx);
    TX_SAFE_LEAVE;

    if (rc)
    {
        DBG_E(DHOST_WIFI_APP, ("tx: transmit failed (%d)\n", rc));
        goto Error;
    }
    
    DBG_V(DHOST_WIFI_APP, ("tx: Ok\n"));
    
    return UWE_OK;

Error:
    
    if (priv_tx_ctx)
        jfree(priv_tx_ctx);

    return rc;
}

static void abort_tx(app_ctx_h app_ctx)
{
    DBG_V(DHOST_WIFI_APP, ("abort_tx: Enter\n"));
    DBG_V(DHOST_WIFI_APP, ("abort_tx: Ok\n"));
}

static void suspend(app_ctx_h app_ctx)
{
    DBG_V(DHOST_WIFI_APP, ("suspend: Enter\n"));
    DBG_V(DHOST_WIFI_APP, ("suspend: Ok\n"));
}

static result_t resume(app_ctx_h app_ctx)
{
    DBG_V(DHOST_WIFI_APP, ("resume: Enter\n"));
    DBG_V(DHOST_WIFI_APP, ("resume: Ok\n"));
   
    return UWE_OK;
}

static result_t set_mac_address(app_ctx_h app_ctx, net_macaddr_t mac_address)
{
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;
    result_t rc;
    
    DBG_V(DHOST_WIFI_APP, ("set_mac_address: Enter\n"));

    if (!priv_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("set_mac_address: Invalid context\n"));
        return UWE_INVAL;
    }

    if (!mac_address)
    {
        DBG_E(DHOST_WIFI_APP, ("set_mac_address: Invalid mac buffer\n"));
        return UWE_INVAL;
    }

    if (!priv_ctx->dev_attached)
    {
        DBG_E(DHOST_WIFI_APP, ("set_mac_address: No device\n"));
        return UWE_NODEV;
    }

    jsafe_enter();
    rc = uwh_wifi_set_mac_address(priv_ctx->app_ctx, (uint8_t *)mac_address);
    jsafe_leave();

    if (rc)
    {
        DBG_E(DHOST_WIFI_APP, ("set_mac_address: Failed (%d)\n", rc));
        return rc;
    }
    
    DBG_V(DHOST_WIFI_APP, ("set_mac_address: Ok\n"));
    
    return UWE_OK;
}

static result_t set_mcast_mode(app_ctx_h app_ctx, net_rx_info_t *mode)
{
    DBG_V(DHOST_ETH, ("set_mcast_mode: Enter\n"));
    DBG_V(DHOST_ETH, ("set_mcast_mode: OK\n"));

    return UWE_OK;
}

static net_callbacks_t net_ops = {
    tx, 
    suspend,
    resume,
    abort_tx,
    set_mac_address,
    set_mcast_mode,
    &wifi_ext,
};

/***************************************************************************/
/* Class driver callbacks                                                  */
/***************************************************************************/

static result_t cb_attach(uwh_wifi_app_context_t *app_ctx)
{
    result_t rc = UWE_OK;
    priv_context_t *priv_ctx;
    
    DBG_V(DHOST_WIFI_APP, ("cb_attach: Enter\n"));

    priv_ctx = (priv_context_t *)jmalloc(sizeof(priv_context_t), M_ZERO);
    if (!priv_ctx)
    {
        rc = UWE_NOMEM;
        goto Error;
    }

    priv_ctx->app_ctx = app_ctx;
    app_ctx->app_h = (uwh_wifi_app_h)priv_ctx;

    rc = uwh_wifi_get_mac_address(app_ctx, priv_ctx->dev_addr);
    if (rc)
        goto Error;
        
    DBG_I(DHOST_WIFI_APP, ("cb_attach: Device attached, mac: "
        "%02X:%02X:%02X:%02X:%02X:%02X\n", priv_ctx->dev_addr[0],
        priv_ctx->dev_addr[1], priv_ctx->dev_addr[2], priv_ctx->dev_addr[3],
        priv_ctx->dev_addr[4], priv_ctx->dev_addr[5]));

    jsafe_leave();
    rc = net_attach((app_ctx_h)priv_ctx, &net_ops,
        (net_macaddr_t *)priv_ctx->dev_addr, &priv_ctx->dev_ctx);
    jsafe_enter();

    if (rc)
        goto Error;

    priv_ctx->dev_attached = 1;
    priv_ctx->dev_connected = 0;

    DBG_V(DHOST_WIFI_APP, ("cb_attach: OK\n"));

    return UWE_OK;

Error:

    if (priv_ctx)
    {
        if (priv_ctx->dev_attached)
            net_detach(priv_ctx->dev_ctx);

        jfree(priv_ctx);
    }

    DBG_E(DHOST_WIFI_APP, ("cb_attach: Fail %d\n", rc));

    return rc;
}

static void cb_detach(uwh_wifi_app_context_t *app_ctx)
{
    priv_context_t *priv_ctx;

    DBG_V(DHOST_WIFI_APP, ("cb_detach: Enter\n"));

    if (get_priv_ctx(app_ctx, &priv_ctx))
    {
        DBG_E(DHOST_WIFI_APP, ("cb_detach: priv_ctx is invalid\n"));
        goto Exit;
    }
    
    priv_ctx->dev_attached = 0;

    jsafe_leave();
    net_disable_tx(priv_ctx->dev_ctx);
    net_disable(priv_ctx->dev_ctx);
    net_detach(priv_ctx->dev_ctx);
    jsafe_enter();

    jfree(priv_ctx);

Exit:
    
    DBG_V(DHOST_WIFI_APP, ("cb_detach: Ok\n"));
}
   
static void cb_tx_complete(uwh_wifi_app_context_t *app_ctx, uwh_wifi_tx_h tx_h, 
    result_t status)
{
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;
    priv_tx_context_t *priv_tx_ctx = (priv_tx_context_t *)tx_h;
    
    DBG_V(DHOST_WIFI_APP, ("cb_tx_complete: Enter(%d, %p, %p)\n", status,
        priv_ctx, priv_tx_ctx));

    if (!priv_tx_ctx)
    {
        DBG_E(DHOST_WIFI_APP, ("cb_tx_complete: Invalid tx context\n"));
        return;
    }
    
    if (get_priv_ctx(app_ctx, &priv_ctx))
    {
        DBG_E(DHOST_WIFI_APP, ("cb_tx_complete: Invalid context\n"));
        goto Exit;
    }

    jsafe_leave();
    net_tx_complete(priv_ctx->dev_ctx, priv_tx_ctx->net_priv,
        priv_tx_ctx->membuf);
    jsafe_enter();

    if (!priv_ctx->dev_attached)
        goto Exit;

Exit:

    if (priv_tx_ctx)
        jfree(priv_tx_ctx);

    DBG_V(DHOST_WIFI_APP, ("cb_tx_complete: Done(%d)\n", status));
}

static void cb_rx_complete(uwh_wifi_app_context_t *app_ctx, uint8_t *data,
    uint16_t data_len)
{
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;

    DBG_V(DHOST_WIFI_APP, ("cb_rx_complete: Enter\n"));
    
    if (get_priv_ctx(app_ctx, &priv_ctx))
    {
        DBG_E(DHOST_WIFI_APP, ("cb_rx_complete: Invalid context\n"));
        return;
    }

    if ((!data) || (!data_len))
    {
        DBG_E(DHOST_WIFI_APP, ("cb_rx_complete: Invalid data\n"));
        return;
    }

    MEM_DESC_SET(&priv_ctx->up_buff, data, 0, NULL);

    jsafe_leave();
    net_rx_complete(priv_ctx->dev_ctx, &priv_ctx->up_buff, data_len, NULL,
        NULL);
    jsafe_enter();
    
    DBG_V(DHOST_WIFI_APP, ("cb_rx_complete: Ok\n"));
}

static void cb_scan_finished(uwh_wifi_app_context_t *app_ctx, result_t status)
{
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;
    
    DBG_V(DHOST_WIFI_APP, ("cb_scan_finished: Enter(%d)\n", status));

    if (get_priv_ctx(app_ctx, &priv_ctx))
    {
        DBG_E(DHOST_WIFI_APP, ("cb_scan_finished: Invalid context\n"));
        return;
    }

    jsafe_leave();
    net_scan_finished(priv_ctx->dev_ctx, status);
    jsafe_enter();

    DBG_V(DHOST_WIFI_APP, ("cb_scan_finished: Ok\n"));
}

static void cb_association_finished(uwh_wifi_app_context_t *app_ctx,
    result_t status, uint32_t rate)
{
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;
    
    DBG_V(DHOST_WIFI_APP, ("association_finished: Enter(%d) Rate %d mbps\n",
        status, rate / 1000000));

    if (get_priv_ctx(app_ctx, &priv_ctx))
    {
        DBG_E(DHOST_WIFI_APP, ("association_finished: Invalid context\n"));
        return;
    }

    if (!status)
    {
        priv_ctx->dev_connected = 1;
        jsafe_leave();
        net_enable(priv_ctx->dev_ctx);
        jsafe_enter();
    }

    DBG_V(DHOST_WIFI_APP, ("association_finished: Ok\n"));
}

static void cb_disassociation_finished(uwh_wifi_app_context_t *app_ctx,
    result_t status)
{
    priv_context_t *priv_ctx = (priv_context_t *)app_ctx;
    
    DBG_V(DHOST_WIFI_APP, ("disassociation_finished: Enter(%d)\n", status));

    if (get_priv_ctx(app_ctx, &priv_ctx))
    {
        DBG_E(DHOST_WIFI_APP, ("disassociation_finished: Invalid context\n"));
        return;
    }

    priv_ctx->dev_connected = 0;

    jsafe_leave();
    net_disable(priv_ctx->dev_ctx);
    jsafe_enter();

    DBG_V(DHOST_WIFI_APP, ("disassociation_finished: Ok\n"));
}

static uwh_wifi_callbacks_t wifi_app_cbs = {
    cb_attach,
    cb_detach,
    cb_tx_complete,
    cb_rx_complete,
    cb_scan_finished,
    cb_association_finished,
    cb_disassociation_finished
};

/***************************************************************************/
/* Application init / uninit                                               */
/***************************************************************************/

result_t wifi_app_init(void)
{
    DBG_V(DHOST_WIFI_APP, ("wifi_app_init: Enter\n"));

    uwh_wifi_register(&wifi_app_cbs);

    DBG_V(DHOST_WIFI_APP, ("wifi_app_init: Ok\n"));

    return UWE_OK;
}

void wifi_app_uninit(void)
{
    DBG_V(DHOST_WIFI_APP, ("wifi_app_uninit: Enter\n"));

    uwh_wifi_unregister();

    DBG_V(DHOST_WIFI_APP, ("wifi_app_uninit: Ok\n"));
}

