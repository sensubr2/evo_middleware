/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jeth_hw_generic.h"

/*****************************************************************************/
/* Private methods callbacks & handlers                                      */
/*****************************************************************************/

static void rx_cb(jeth_hw_t *hw, result_t status, mem_desc_h buffer,
    uint32_t length, uint32_t actlen, void *priv)
{
    DBG_V(DHOST_ETH, ("rx_cb: Enter\n"));

    if (!hw->attached || !hw->up || !hw->connected)
        return;

    if (status != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("rx_cb: Exited with status %d\n", status));
        return;
    }

    jeth_iface_rx_complete(hw->iface, buffer, actlen);

    hw->ad->hw_rx(hw);

    DBG_V(DHOST_ETH, ("rx_cb: OK\n"));
}

static void tx_cb(jeth_hw_t *hw, result_t status, mem_desc_h buffer,
    uint32_t length, uint32_t actlen, void *priv)
{
    DBG_V(DHOST_ETH, ("tx_cb: Enter\n"));

    jeth_iface_tx_complete(hw->iface, buffer, priv);

    DBG_V(DHOST_ETH, ("tx_cb: OK\n"));
}

/*****************************************************************************/
/* Internal methods                                                          */
/*****************************************************************************/

result_t jeth_hw_generic_alloc_txrx_context(jeth_hw_t *hw,
    jeth_hw_generic_txrx_context_t **ctx)
{
    result_t rc = UWE_OK;
    jdma_handle dma_handle = NULL;
    void *vaddr;
    
    *ctx = (jeth_hw_generic_txrx_context_t *)jmalloc(
        sizeof(jeth_hw_generic_txrx_context_t), M_ZERO);

    if (!*ctx)
        return UWE_NOMEM;

    rc = jdma_alloc(hw->ad->max_transfer_length, sizeof(void *), &vaddr, NULL,
        0, &dma_handle);

    if (rc != UWE_OK)
        goto Exit;

    (*ctx)->hw = hw;
    (*ctx)->dma_handle = dma_handle;
    (*ctx)->buffer = jdma_buffer_get(dma_handle);

Exit:
    
    if (rc != UWE_OK)
        jeth_hw_generic_free_txrx_context(*ctx);

    return rc;
}

void jeth_hw_generic_free_txrx_context(jeth_hw_generic_txrx_context_t *ctx)
{
    if (!ctx)
        return;

    if (ctx->dma_handle)
        jdma_free(ctx->dma_handle);

    jfree(ctx);
}

/*****************************************************************************/
/* Virtual methods                                                           */
/*****************************************************************************/

result_t jeth_hw_generic_attach(jeth_adapter_t *ad, jeth_usb_t *usb,
    jeth_hw_t **hwh)
{
    result_t rc;
    jeth_hw_t *hw;

    DBG_V(DHOST_ETH, ("jeth_hw_generic_attach: Enter\n"));

    if (!*hwh)
    {
        hw = (jeth_hw_t *)jmalloc(sizeof(jeth_hw_t), M_ZERO);

        if (!hw)
        {
            DBG_E(DHOST_ETH, ("jeth_hw_generic_attach: Allocation hw "
                "failed\n"));
            return UWE_NOMEM;
        }

        hw->ad = ad;
        hw->usb = usb;

        *hwh = hw;
    }
    else
    {
        hw = *hwh;
    }

    rc = jeth_iface_attach(hw->ad, hw, &hw->iface);

    if (rc != UWE_OK)
        return rc;

    rc = jeth_hw_generic_alloc_txrx_context(hw, &hw->rx_ctx);

    if (rc != UWE_OK)
        return rc;

    hw->rx_ctx->cb = rx_cb;
    hw->attached = 1;
    hw->up = 1;

    DBG_V(DHOST_ETH, ("jeth_hw_generic_attach: OK\n"));

    return UWE_OK;
}

void jeth_hw_generic_detach(jeth_hw_t *hw)
{
    DBG_V(DHOST_ETH, ("jeth_hw_generic_detach: Enter\n"));

    if (!hw)
    {
        DBG_E(DHOST_ETH, ("jeth_hw_generic_detach: Invalid context\n"));
        return;
    }

    hw->attached = 0;
    hw->up = 0;

    jeth_iface_detach(hw->iface);

    if (hw->rx_ctx)
    {
        jeth_hw_generic_free_txrx_context(hw->rx_ctx);
        hw->rx_ctx = NULL;
    }

    jfree(hw);

    DBG_V(DHOST_ETH, ("jeth_hw_generic_detach: OK\n"));
}

result_t jeth_hw_generic_resume(jeth_hw_t *hw)
{
    result_t rc = UWE_OK;

    DBG_V(DHOST_ETH, ("jeth_hw_generic_resume: Enter\n"));

    if (!hw->attached)
    {
        rc = UWE_NODEV;
        goto Exit;
    }

    if (hw->up)
    {
        DBG_W(DHOST_ETH, ("jeth_hw_generic_resume: Device already active\n"));
        goto Exit;
    }

    if (hw->ad->usb_resume)
    {
        rc = hw->ad->usb_resume(hw->usb);

        if (rc != UWE_OK)
            goto Exit;
    }

    rc = jeth_hw_generic_alloc_txrx_context(hw, &hw->rx_ctx);

    if (rc != UWE_OK)
        goto Exit;

    hw->rx_ctx->cb = rx_cb;
    hw->up = 1;

    DBG_V(DHOST_ETH, ("jeth_hw_generic_resume: OK\n"));

Exit:

    return rc;
}

result_t jeth_hw_generic_suspend(jeth_hw_t *hw)
{
    result_t rc;

    DBG_V(DHOST_ETH, ("jeth_hw_generic_suspend: Enter\n"));

    if (!hw->attached)
        return UWE_NODEV;

    if (!hw->up)
    {
        DBG_W(DHOST_ETH, ("jeth_hw_generic_resume: "
            "Device already suspended\n"));
        return UWE_OK;
    }

    hw->up = 0;

    if (hw->ad->usb_suspend)
    {
        rc = hw->ad->usb_suspend(hw->usb);

        if (rc != UWE_OK)
            return rc;
    }

    if (hw->rx_ctx)
    {
        jeth_hw_generic_free_txrx_context(hw->rx_ctx);
        hw->rx_ctx = NULL;
    }

    DBG_V(DHOST_ETH, ("jeth_hw_generic_suspend: OK\n"));

    return UWE_OK;
}

result_t jeth_hw_generic_rx(jeth_hw_t *hw)
{
    result_t rc;
    
    DBG_V(DHOST_ETH, ("jeth_hw_generic_rx: Enter\n"));

    if ((!hw) || (!hw->rx_ctx) || (!hw->ad->usb_receive_data))
    {
        DBG_E(DHOST_ETH, ("jeth_hw_generic_rx: Invalid context\n"));
        return UWE_INVAL;
    }
        
    if((!hw->attached) || (!hw->up) || (!hw->connected))
    {
        DBG_E(DHOST_ETH, ("jeth_hw_generic_rx: No device\n"));
        return UWE_NODEV;
    }

    rc = hw->ad->usb_receive_data(hw->usb, hw->rx_ctx->buffer,
        hw->ad->max_transfer_length, (void *)hw->rx_ctx, hw->rx_ctx->cb);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("jeth_hw_generic_rx: Transfer failed %d\n", rc));
        return rc;
    }
    
    DBG_V(DHOST_ETH, ("jeth_hw_generic_rx: OK\n"));

    return UWE_OK;
}

result_t jeth_hw_generic_tx(jeth_hw_t *hw, mem_desc_h data, uint32_t length,
    void *priv)
{
    result_t rc;

    DBG_V(DHOST_ETH, ("jeth_hw_generic_tx: Enter size = %d\n", length));

    if (!hw)
    {
        DBG_E(DHOST_ETH, ("jeth_hw_generic_tx: Invalid hw context\n"));
        rc = UWE_INVAL;
        goto Error;
    }

    if (!hw->ad->usb_send_data)
    {
        DBG_E(DHOST_ETH, ("jeth_hw_generic_tx: Invalid usb send method\n"));
        rc = UWE_NOTSUP;
        goto Error;
    }

    if ((!data) || (length < 14) || (length > hw->ad->max_transfer_length))
    {
        DBG_E(DHOST_ETH, ("jeth_hw_generic_tx: Invalid packet = %d\n", length));
        rc = UWE_INVAL;
        goto Error;
    }

    if ((!hw->attached) || (!hw->up) || (!hw->connected))
    {
        rc = UWE_NODEV;
        goto Error;
    }

    rc = hw->ad->usb_send_data(hw->usb, data, length, priv, tx_cb);

    if (rc != UWE_OK)
        goto Error;

    DBG_V(DHOST_ETH, ("jeth_hw_generic_tx: OK\n"));

    return UWE_OK;
    
Error:

    jeth_iface_tx_complete(hw->iface, data, priv);

    DBG_W(DHOST_ETH, ("jeth_hw_generic_tx: Error %d\n", rc));

    return UWE_OK;
}
