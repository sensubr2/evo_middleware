/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>

#include "jeth_usb_generic.h"

#define JRT_VENDOR_REQUEST_IN   (UT_READ  | UT_VENDOR | UT_STANDARD)
#define JRT_VENDOR_REQUEST_OUT  (UT_WRITE | UT_VENDOR | UT_STANDARD)

/*****************************************************************************/
/* Private data                                                              */
/*****************************************************************************/

typedef struct txrx_context_s {
    jeth_usb_t                      *usb;
    usbd_xfer_handle                xfer;
    mem_desc_h                      buffer;
    uint32_t                        length;
    void                            *priv;
    jeth_usb_transfer_complete_cb_t cb;
} txrx_context_t;

static void free_txrx_context(txrx_context_t *ctx);

/*****************************************************************************/
/* Private methods callbacks & handlers                                      */
/*****************************************************************************/

static void local_interrupt_handler(usbd_xfer_handle xfer,
    usbd_private_handle priv, result_t status)
{
    jeth_usb_t *usb = (jeth_usb_t *)priv;
    DECLARE_FNAME("local_interrupt_handler");

    DBG_V(DHOST_ETH, ("%s: Enter\n", fname));

    if ((!usb) || (!usb->attached))
        return;

    if (!xfer || !xfer->class_buffer || !xfer->class_buffer->vaddr)
    {
        DBG_E(DHOST_ETH, ("%s: Null xfer or xfer buffer\n", fname));
        return;
    }

    DBG_I(DHOST_ETH, ("%s: len = %d, status = %d\n", fname, xfer->actlen,
        status));

    if ((status != UWE_OK) ||
        (xfer->actlen != usb->intr_buff_size))
    {
        DBG_W(DHOST_ETH, ("%s: Error ==> status = %d, len = %d, actlen = %d\n",
            fname, status, usb->intr_buff_size, xfer->actlen));
        return;
    }

    usb->ad->hw_interrupt_handler(usb->hw, &usb->interrupt_buffer);

    DBG_V(DHOST_ETH, ("%s: OK\n", fname));
}

static void cb_txrx(usbd_xfer_handle xfer, usbd_private_handle priv,
    result_t status)
{
    txrx_context_t *ctx = (txrx_context_t *)priv;

    if (!ctx)
        return;

    if (ctx->cb)
    {
        ctx->cb(ctx->usb->hw, status, ctx->buffer, ctx->length, xfer->actlen,
            ctx->priv);
    }
}

static void cb_release(usbd_xfer_handle xfer, usbd_private_handle priv)
{
    txrx_context_t *ctx = (txrx_context_t *)priv;

    if (!ctx)
        return;

    free_txrx_context(ctx);
}

/*****************************************************************************/
/* Private methods                                                           */
/*****************************************************************************/

static result_t vendor_request(jeth_usb_t *usb, uint8_t request_type,
    uint8_t request, uint16_t value, uint16_t index, uint32_t length,
    void *buffer)
{
    usb_device_request_t ureq;

    if ((!usb) || (!usb->attached))
        return UWE_NODEV;

    ureq.bmRequestType = request_type;
    ureq.bRequest = request;
    USETW(ureq.wValue, value);
    USETW(ureq.wIndex, index);
    USETW(ureq.wLength, length);

    return usbd_do_request(usb->dev, &ureq, buffer);
}

static void close_pipes(jeth_usb_t *usb)
{
    DBG_V(DHOST_ETH, ("close_pipes: Enter\n"));

    if (usb->intr_pipe)
    {
        usbd_abort_pipe(usb->intr_pipe);
        usbd_close_pipe(usb->intr_pipe);
        usb->intr_pipe = NULL;
        jfree(usb->interrupt_buffer.vaddr);
    }

    if (usb->bulk_pipe_out)
    {
        usbd_abort_pipe(usb->bulk_pipe_out);
        usbd_close_pipe(usb->bulk_pipe_out);
        usb->bulk_pipe_out = NULL;
    }

    if (usb->bulk_pipe_in)
    {
        usbd_abort_pipe(usb->bulk_pipe_in);
        usbd_close_pipe(usb->bulk_pipe_in);
        usb->bulk_pipe_in = NULL;
    }

    DBG_V(DHOST_ETH, ("close_pipes: Ok\n"));
}

static result_t open_intr_pipe(jeth_usb_t *usb)
{
    uint8_t *interrupt_buff;
    result_t rc;

    DBG_V(DHOST_ETH, ("open_intr_pipe: Enter, intr pipe = %d\n",
        usb->intr_pipe_address));

    if ((!usb->ad->hw_interrupt_handler) || (usb->intr_pipe))
        return UWE_OK;

    interrupt_buff = (uint8_t *)jmalloc(usb->intr_buff_size, M_ZERO);
    if (!interrupt_buff)
    {
        DBG_E(DHOST_ETH, ("open_intr_pipe: Can not allocate interrupt "
            "buffer\n"));
        return UWE_NOMEM;
    }

    MEM_DESC_SET(&usb->interrupt_buffer, interrupt_buff, 0, NULL);

    rc = usbd_open_pipe_intr(usb->iface, usb->intr_pipe_address,
        USBD_SHORT_XFER_OK, &usb->intr_pipe, (void *)usb,
        &usb->interrupt_buffer, usb->intr_buff_size,
        local_interrupt_handler, USBD_DEFAULT_INTERVAL);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("open_intr_pipe: Open pipe failed %d\n", rc));
        jfree(interrupt_buff);
        return rc;
    }

   DBG_V(DHOST_ETH, ("open_intr_pipe: OK\n"));

   return UWE_OK;
}

static result_t open_bulk_pipe(jeth_usb_t *usb,
    usb_endpoint_descriptor_t *ep_desc)
{
    result_t rc;
    usbd_pipe_handle *pipe;

    DBG_V(DHOST_ETH, ("open_bulk_pipe: Enter\n"));

    switch (UE_GET_DIR(ep_desc->bEndpointAddress))
    {
    case UE_DIR_IN:
        DBG_I(DHOST_ETH, ("open_bulk_pipe: bulk pipe in = %d\n",
            ep_desc->bEndpointAddress));

        if (usb->bulk_pipe_in)
            return UWE_OK;

        pipe = &usb->bulk_pipe_in;

        break;

    case UE_DIR_OUT:
        DBG_I(DHOST_ETH, ("open_bulk_pipe: bulk pipe out = %d\n",
            ep_desc->bEndpointAddress));

        if (usb->bulk_pipe_out)
            return UWE_OK;

        pipe = &usb->bulk_pipe_out;

        break;

    default:
        DBG_E(DHOST_ETH, ("open_bulk_pipe: bulk pipe - unknown direction\n"));
        return UWE_INVAL;
    }

    rc = usbd_open_pipe(usb->iface, ep_desc->bEndpointAddress,
        USBD_EXCLUSIVE_USE, pipe);

    DBG_V(DHOST_ETH, ("open_bulk_pipe: Done (%d)\n", rc));

    return rc;
}

static result_t open_pipes(jeth_usb_t *usb)
{
    result_t rc = UWE_OK;
    uint8_t ep_count = 0;
    int8_t ep_index;
    int16_t ep_mps;
    usb_endpoint_descriptor_t *ep_desc;

    DBG_V(DHOST_ETH, ("open_pipes: Enter\n"));

    rc = usbd_endpoint_count(usb->iface, &ep_count);

    if (rc != UWE_OK)
        return UWE_INVAL;

    for (ep_index = 0; ep_index < ep_count; ep_index++)
    {
        ep_desc = usbd_interface2endpoint_descriptor(usb->iface, ep_index);
        ep_mps = ua_get_le16(&ep_desc->wMaxPacketSize) & UE_SIZE_VALID;

        if (!ep_desc)
        {
            rc = UWE_INVAL;
            goto Error;
        }

        switch (UE_GET_XFERTYPE(ep_desc->bmAttributes))
        {
        case UE_INTERRUPT:
            usb->intr_pipe_address = ep_desc->bEndpointAddress;
            usb->intr_buff_size =
                ETH_NOTIF_BUF_SIZE(ep_mps, usb->ad->interrupt_transfer_length);
            break;

        case UE_BULK:
            if (usb->ad->max_transfer_length % ep_mps)
            {
                DBG_W(DHOST_ETH, ("open_pipes: transfer buffer is not a "
                    " multiple of max_packet_size [%u/%u]\n",
                    usb->ad->max_transfer_length, ep_mps));
            }

            rc = open_bulk_pipe(usb, ep_desc);

            if (rc != UWE_OK)
                goto Error;

            break;

        default:
            DBG_E(DHOST_ETH, ("open_pipes: unsupported pipe = %d\n",
                ep_desc->bEndpointAddress));

            break;
        }
    }

    if ((!usb->bulk_pipe_out) || (!usb->bulk_pipe_in))
    {
        rc = UWE_INVAL;
        goto Error;
    }

    DBG_V(DHOST_ETH, ("open_pipes: Ok\n"));

    return UWE_OK;

Error:

    DBG_E(DHOST_ETH, ("open_pipes: exited with error %d\n", rc));
    close_pipes(usb);

    return rc;
}

static void free_txrx_context(txrx_context_t *ctx)
{
    if (!ctx)
        return;

    if (ctx->xfer)
        usbd_free_xfer(ctx->xfer);

    jfree(ctx);
}

static result_t alloc_txrx_context(jeth_usb_t *usb,
    txrx_context_t **ctx)
{
    result_t rc = UWE_OK;
    usbd_xfer_handle xfer = NULL;

    *ctx = (txrx_context_t *)jmalloc(sizeof(txrx_context_t), M_ZERO);

    if (!*ctx)
        return UWE_NOMEM;

    xfer = usbd_alloc_xfer(usb->dev);

    if (!xfer)
    {
        rc = UWE_NOMEM;
        goto Exit;
    }

    (*ctx)->usb = usb;
    (*ctx)->xfer = xfer;

Exit:

    if (rc != UWE_OK)
        free_txrx_context(*ctx);

    return rc;
}

/*****************************************************************************/
/* USB related virtual methods                                               */
/*****************************************************************************/

bool_t jeth_usb_generic_probe(jeth_adapter_t *ad, jdevice_t self)
{
    struct usb_attach_arg *uaa = j_device_get_ivars(self);
    usb_device_descriptor_t *dev_d;
    int_t i;

    DBG_V(DHOST_ETH, ("jeth_usb_generic_probe: Enter\n"));

    dev_d = usbd_get_device_descriptor(uaa->device);

    if (!dev_d)
    {
        DBG_W(DHOST_ETH, ("jeth_usb_generic_probe: Can not get descriptor\n"));
        return 0;
    }

    for (i = 0; i < ad->vendor_info_size; i++)
    {
        if ((ad->vendor_info[i].vendor_id == UGETW(dev_d->idVendor)) &&
            (ad->vendor_info[i].product_id == UGETW(dev_d->idProduct)))
        {
            DBG_I(DHOST_ETH, ("jeth_usb_generic_probe: OK, vendor and product "
                "match\n"));
            return 1;
        }
    }

    DBG_W(DHOST_ETH, ("jeth_usb_generic_probe: Finished without match\n"));

    return 0;
}

result_t jeth_usb_generic_attach(jeth_adapter_t *ad, jdevice_t self,
    jeth_usb_t **usbh)
{
    jeth_usb_t *usb;
    struct usb_attach_arg *uaa;
    result_t rc = UWE_OK;

    DBG_V(DHOST_ETH, ("jeth_usb_generic_attach: Enter\n"));

    usb = (jeth_usb_t *)jmalloc(sizeof(jeth_usb_t), M_ZERO);

    if (!usb)
    {
        DBG_E(DHOST_ETH, ("jeth_usb_generic_attach: Allocation usb failed\n"));
        return UWE_NOMEM;
    }

    usb->sc = self;
    usb->ad = ad;

    uaa = j_device_get_ivars(self);

    usb->dev = uaa->device;

    if (!usb->dev->config)
    {
        rc = usbd_set_config_index(usb->dev, USB_UNCONFIG_NO, 1);
        if (rc != UWE_OK)
            goto Error;
    }

    rc = usbd_device2interface_handle(usb->dev, 0, &usb->iface);

    if (rc != UWE_OK)
        goto Error;

    rc = open_pipes(usb);

    if (rc != UWE_OK)
        goto Error;

    usb->attached = 1;

    if (usb->ad->hw_attach)
    {
        rc = usb->ad->hw_attach(usb->ad, usb, &usb->hw);

        if (rc != UWE_OK)
            goto Error;
    }

    if (usb->intr_pipe_address)
    {
        rc = open_intr_pipe(usb);

        if (rc != UWE_OK)
        {
            DBG_E(DHOST_ETH, ("jeth_usb_generic_attach: Can not enable "
                "interrupt pipe %d", rc));

            goto Error;
        }
    }

    *usbh = usb;

    DBG_V(DHOST_ETH, ("jeth_usb_generic_attach: Ok\n"));

    return UWE_OK;

Error:

    DBG_E(DHOST_ETH, ("jeth_usb_generic_attach: Finished with error %d\n", rc));

    jeth_usb_generic_detach(usb);

    return rc;
}

void jeth_usb_generic_detach(jeth_usb_t *usb)
{
    DBG_V(DHOST_ETH, ("jeth_usb_generic_detach: Enter\n"));

    if (!usb)
    {
        DBG_E(DHOST_ETH, ("jeth_usb_generic_detach: Invalid context\n"));
        return;
    }

    /* Close USB layer to prevent transfers from upper layer */

    usb->attached = 0;

    /* Release all transfers before detach upper layers */

    if (usb->bulk_pipe_out)
        usbd_abort_pipe(usb->bulk_pipe_out);

    if (usb->bulk_pipe_in)
        usbd_abort_pipe(usb->bulk_pipe_in);

    if (usb->ad->hw_detach)
        usb->ad->hw_detach(usb->hw);

    close_pipes(usb);

    usb->sc = NULL;
    usb->ad = NULL;
    usb->dev = NULL;
    usb->iface = NULL;

    jfree(usb);

    DBG_V(DHOST_ETH, ("jeth_usb_generic_detach: Ok\n"));
}

result_t jeth_usb_generic_resume(jeth_usb_t *usb)
{
    result_t rc;

    DBG_V(DHOST_ETH, ("jeth_usb_generic_resume: Enter\n"));

    if ((!usb) || (!usb->attached))
        return UWE_NODEV;

    rc = j_device_ioctl(j_device_get_parent(usb->sc),
        DRV_IOCTL_PWR_CHILD_RESUME, (void *)usb->sc);

    if (rc != UWE_OK)
    {
        DBG_E(DHOST_ETH, ("jeth_usb_generic_resume: Can not enable "
            "parent %d", rc));

        goto Error;
    }

    if (usb->intr_pipe_address)
    {
        rc = open_intr_pipe(usb);

        if (rc != UWE_OK)
        {
            DBG_E(DHOST_ETH, ("jeth_usb_generic_resume: Can not enable "
                "interrupt pipe %d", rc));

            goto Error;
        }
    }

    DBG_V(DHOST_ETH, ("jeth_usb_generic_resume: Ok\n"));

    return UWE_OK;

Error:

    return rc;
}

result_t jeth_usb_generic_suspend(jeth_usb_t *usb)
{
    DBG_V(DHOST_ETH, ("jeth_usb_generic_suspend: Enter\n"));

    if ((!usb) || (!usb->attached))
        return UWE_NODEV;

    if (usb->intr_pipe)
    {
        usbd_abort_pipe(usb->intr_pipe);
        usbd_close_pipe(usb->intr_pipe);
        usb->intr_pipe = NULL;
        jfree(usb->interrupt_buffer.vaddr);
    }

    if (usb->bulk_pipe_in)
        usbd_abort_pipe(usb->bulk_pipe_in);

    if (usb->bulk_pipe_out)
        usbd_abort_pipe(usb->bulk_pipe_out);

    j_device_ioctl(j_device_get_parent(usb->sc),
        DRV_IOCTL_PWR_CHILD_SUSPEND, (void *)usb->sc);

    DBG_V(DHOST_ETH, ("jeth_usb_generic_suspend: Ok\n"));

    return UWE_OK;
}

result_t jeth_usb_generic_read_cmd(jeth_usb_t *usb, uint8_t cmd,
    uint16_t value, uint16_t index, uint32_t length, void *buffer,
    uint32_t *actlen)
{
    if ((!usb) || (!usb->attached))
        return UWE_NODEV;

    return vendor_request(usb, JRT_VENDOR_REQUEST_IN, cmd, value, index, length,
        buffer);
}

result_t jeth_usb_generic_write_cmd(jeth_usb_t *usb, uint8_t cmd,
    uint16_t value, uint16_t index, uint32_t length, void *buffer)
{
    if ((!usb) || (!usb->attached))
        return UWE_NODEV;

    return vendor_request(usb, JRT_VENDOR_REQUEST_OUT, cmd, value, index,
        length, buffer);
}

result_t jeth_usb_generic_receive_data(jeth_usb_t *usb, mem_desc_h buffer,
    uint32_t length, void *priv, jeth_usb_transfer_complete_cb_t cb)
{
    result_t rc;
    txrx_context_t *ctx;

    if ((!usb) || (!usb->attached))
        return UWE_NODEV;

    rc = alloc_txrx_context(usb, &ctx);

    if (rc != UWE_OK)
        return rc;

    ctx->buffer = buffer;
    ctx->length = length;
    ctx->priv = priv;
    ctx->cb = cb;

    usbd_setup_xfer(ctx->xfer, usb->bulk_pipe_in, ctx, ctx->buffer, ctx->length,
        USBD_SHORT_XFER_OK, USBD_NO_TIMEOUT, cb_txrx);

    ctx->xfer->release = cb_release;

    rc = usbd_transfer(ctx->xfer);

    if ((rc != UWE_OK) && (rc != UWE_INPROGRESS))
    {
        free_txrx_context(ctx);
        return rc;
    }

    return UWE_OK;
}

result_t jeth_usb_generic_send_data(jeth_usb_t *usb, mem_desc_h buffer,
    uint32_t length, void *priv, jeth_usb_transfer_complete_cb_t cb)
{
    result_t rc;
    txrx_context_t *ctx;

    if ((!usb) || (!usb->attached))
        return UWE_NODEV;

    rc = alloc_txrx_context(usb, &ctx);

    if (rc != UWE_OK)
        return rc;

    ctx->buffer = buffer;
    ctx->length = length;
    ctx->priv = priv;
    ctx->cb = cb;

    usbd_setup_xfer(ctx->xfer, usb->bulk_pipe_out, ctx, ctx->buffer,
        ctx->length, USBD_SHORT_XFER_OK, USBD_DEFAULT_TIMEOUT, cb_txrx);

    ctx->xfer->release = cb_release;

    rc = usbd_transfer(ctx->xfer);

    if ((rc != UWE_OK) && (rc != UWE_INPROGRESS))
    {
        free_txrx_context(ctx);
        return rc;
    }

    return UWE_OK;
}
