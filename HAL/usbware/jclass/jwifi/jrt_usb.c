/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jrt_usb.h"

#define JRT_VENDOR_REQUEST_IN	(UT_READ  | UT_VENDOR | UT_STANDARD)
#define JRT_VENDOR_REQUEST_OUT	(UT_WRITE | UT_VENDOR | UT_STANDARD)

#define NUM_OF_EP			2

#define JRT_VENDOR_RESET		0x01
#define JRT_VENDOR_WRITE_4		0x06
#define JRT_VENDOR_READ_4		0x07
#define JRT_VENDOR_EEPROM_READ		0x09
#define JRT_VENDOR_SET_LED		0x0a

static void cb_txrx(usbd_xfer_handle xfer, usbd_private_handle priv,
    result_t status)
{
    jwifi_usb_txrx_context_t *ctx = (jwifi_usb_txrx_context_t *)priv;

    if (!ctx)
	return;
    
    ctx->status = status;

    if (ctx->cb)
	ctx->cb(ctx);
}

static result_t vendor_request(jrt_softc_t *sc, uint8_t request_type,
    uint8_t request, uint16_t value, uint16_t index, uint32_t length,
    void *buffer)
{
    usb_device_request_t ureq;

    ureq.bmRequestType 	= request_type;
    ureq.bRequest 	= request;
    USETW(ureq.wValue, 	value);
    USETW(ureq.wIndex, 	index);
    USETW(ureq.wLength, length);

    return usbd_do_request(sc->dev, &ureq, buffer);
}

static void close_pipes(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("close_pipes: Enter\n"));
    
    if (sc->bulk_pipe_out)
    {
        usbd_abort_pipe(sc->bulk_pipe_out);
        usbd_close_pipe(sc->bulk_pipe_out);
        sc->bulk_pipe_out = NULL;
    }
    
    if (sc->bulk_pipe_in)
    {
        usbd_abort_pipe(sc->bulk_pipe_in);
        usbd_close_pipe(sc->bulk_pipe_in);
        sc->bulk_pipe_in = NULL;
    }
    
    DBG_V(DHOST_WIFI, ("close_pipes: OK\n"));
}

static result_t open_pipes(jrt_softc_t *sc)
{
    uint8_t num_of_ep = 0;
    int8_t ep_index;
    usb_endpoint_descriptor_t *ep_desc; 
    uint8_t bulk_in_ep_address = 0;
    uint8_t bulk_out_ep_address = 0;
    result_t err = UWE_INVAL;

    DBG_V(DHOST_WIFI, ("open_pipes: Enter\n"));
    
    if (sc->bulk_pipe_out && sc->bulk_pipe_in)
    {
	DBG_W(DHOST_WIFI, ("open_pipes: Pipes opened\n"));
	return UWE_OK;
    }
    
    err = usbd_endpoint_count(sc->iface, &num_of_ep);
    
    if (err || num_of_ep != NUM_OF_EP)
    {
	err = UWE_INVAL;
        goto Error;
    }
 
    for (ep_index = 0; ep_index < num_of_ep; ep_index++)
    {
	ep_desc = usbd_interface2endpoint_descriptor(sc->iface, ep_index);

	if (!ep_desc)
	{
	    err = UWE_INVAL;
	    goto Error;
	}

	if (UE_GET_XFERTYPE(ep_desc->bmAttributes) != UE_BULK)
	{
	    err = UWE_INVAL;
	    goto Error;
	}

	if (UE_GET_DIR(ep_desc->bEndpointAddress) == UE_DIR_IN)
	    bulk_in_ep_address = ep_desc->bEndpointAddress;     
	else if (UE_GET_DIR(ep_desc->bEndpointAddress) == UE_DIR_OUT)
	    bulk_out_ep_address = ep_desc->bEndpointAddress; 
	else
	{
	    err = UWE_INVAL;
	    goto Error;
	}
    }

    if (!bulk_in_ep_address || !bulk_out_ep_address)
    {
	err = UWE_INVAL;
	goto Error;
    }

    err = usbd_open_pipe(sc->iface, bulk_in_ep_address, USBD_EXCLUSIVE_USE, 
        &sc->bulk_pipe_in);
    if (err)
        goto Error;
 
    err = usbd_open_pipe(sc->iface, bulk_out_ep_address, 
            USBD_EXCLUSIVE_USE, &sc->bulk_pipe_out);
    if (err)
        goto Error;
    
    DBG_V(DHOST_WIFI, ("open_pipes: OK\n"));

    return UWE_OK;

Error:

    DBG_E(DHOST_WIFI, ("open_pipes: exited with error %d\n", err));
    close_pipes(sc);

    return err; 
}    

result_t jwifi_usb_attach(jdevice_t self)
{
    jrt_softc_t *sc = (jrt_softc_t *)(j_device_get_softc(self));
    struct usb_attach_arg *uaa = j_device_get_ivars(self);
    result_t err = UWE_NXIO;

    DBG_V(DHOST_WIFI, ("jwifi_usb_attach: Enter\n"));

    sc->dev = uaa->device;
    sc->sc_dev = self;

    if (!sc->dev->config)
    {
        err = usbd_set_config_index(sc->dev, USB_UNCONFIG_NO, 1);
        if (err)
            goto Error;
    }
   
    err = usbd_device2interface_handle(sc->dev, 0, &(sc->iface));
    
    if (err)
        goto Error;

    err = open_pipes(sc);

    if (err)
	goto Error;

    sc->suspended = 0;

    DBG_V(DHOST_WIFI, ("jwifi_usb_attach: OK\n"));
    
    return UWE_OK;

Error:
    
    DBG_E(DHOST_WIFI, ("jwifi_usb_attach: Finished with error %d\n",err));
    jwifi_usb_detach(self);
    
    return err;
}    

void jwifi_usb_detach(jdevice_t self)
{
    jrt_softc_t *sc = (jrt_softc_t *)j_device_get_softc(self);

    DBG_V(DHOST_WIFI, ("jwifi_usb_detach: Enter\n"));
    
    close_pipes(sc);

    DBG_V(DHOST_WIFI, ("jwifi_usb_detach: OK\n"));
}

result_t jrt_usb_firmware_run(jrt_softc_t *sc)
{
    return vendor_request(sc, JRT_VENDOR_REQUEST_OUT, JRT_VENDOR_RESET, 0x08, 0,
        0, NULL);
}

result_t jrt_usb_read_eeprom(jrt_softc_t *sc, uint16_t address, uint16_t size,
    uint8_t *buffer)
{
    return vendor_request(sc, JRT_VENDOR_REQUEST_IN, JRT_VENDOR_EEPROM_READ, 0,
        address, size, (void *)buffer);
}

result_t jrt_usb_set_led(jrt_softc_t *sc, uint16_t status, uint16_t strenght)
{
    return vendor_request(sc, JRT_VENDOR_REQUEST_OUT, JRT_VENDOR_SET_LED, 
        status, strenght, 0, NULL);
}

result_t jrt_usb_reg_read_4(jrt_softc_t *sc, uint16_t reg, uint32_t *value)
{
    result_t rc;
    
    rc = vendor_request(sc, JRT_VENDOR_REQUEST_IN, JRT_VENDOR_READ_4, 0, reg, 4,
	(void *)value);

    *value = uw_letoh32(*value);

    return rc;
}

result_t jrt_usb_reg_write_4(jrt_softc_t *sc, uint16_t reg, uint32_t value)
{
    value = uw_htole32(value);
    
    return vendor_request(sc, JRT_VENDOR_REQUEST_OUT, JRT_VENDOR_WRITE_4, 0, 
        reg, 4, (void *)&value);
}

result_t jrt_usb_mult_write(jrt_softc_t *sc, uint16_t address, void *buffer, 
    uint16_t size)
{
    return vendor_request(sc, JRT_VENDOR_REQUEST_OUT, JRT_VENDOR_WRITE_4, 0, 
        address, size, (void *)buffer);
}

result_t jwifi_usb_alloc_txrx_context(jrt_softc_t *sc, uint32_t max_size, 
    jwifi_usb_txrx_context_t **ctx, void **vaddr)
{
    result_t rc = UWE_OK;
    jdma_handle dma_handle = NULL;
    usbd_xfer_handle xfer = NULL;
    jwifi_usb_txrx_context_t *txrx_pool;
    
    txrx_pool = (jwifi_usb_txrx_context_t *)sc->txrx_pool;

    if (txrx_pool)
    {
        *ctx = txrx_pool;
        *vaddr = (*ctx)->buffer->vaddr;

        txrx_pool = (*ctx)->next;
        (*ctx)->next = NULL;

	sc->txrx_pool_in_use++;
	sc->txrx_pool = (void *)txrx_pool;

        return UWE_OK;
    }

    *ctx = (jwifi_usb_txrx_context_t *)jmalloc(sizeof(jwifi_usb_txrx_context_t),
        M_ZERO);
    if (!*ctx)
    {
        rc = UWE_NOMEM;
        goto Exit;
    }

    (*ctx)->sc = (void *)sc;
    
    rc = jdma_alloc(max_size, sizeof(void *), vaddr, NULL, 0, &dma_handle);
    if (rc)
        goto Exit;
    
    (*ctx)->dma_handle = dma_handle;
    (*ctx)->buffer = jdma_buffer_get(dma_handle);
    
    xfer = usbd_alloc_xfer(sc->dev);
    if (!xfer)
    {
        rc = UWE_NOMEM;
        goto Exit;
    }

    (*ctx)->xfer = xfer;

    sc->txrx_pool_size++;
    sc->txrx_pool_in_use++;

    DBG_I(DHOST_WIFI, ("jwifi_usb_alloc_txrx_context: Pool size = %d\n", 
        sc->txrx_pool_size));

Exit:
    
    if (rc)
        jwifi_usb_free_txrx_context(*ctx);
    
    return rc;
}

void jwifi_usb_free_txrx_context(jwifi_usb_txrx_context_t *ctx)
{
    jrt_softc_t *sc;

    if (!ctx)
        return;

    sc = (jrt_softc_t *)ctx->sc;
    ctx->next = (jwifi_usb_txrx_context_t *)sc->txrx_pool;
    sc->txrx_pool = (void *)ctx;

    sc->txrx_pool_in_use--;
}

void jwifi_usb_free_txrx_pool(jrt_softc_t *sc)
{
    jwifi_usb_txrx_context_t *txrx_pool;
    jwifi_usb_txrx_context_t *ctx;
    int_t i;
    
    txrx_pool = (jwifi_usb_txrx_context_t *)sc->txrx_pool;

    if (!txrx_pool)
	return;

    for (i = 0; sc->txrx_pool_in_use && i < 10; i++)
	os_delay_ms(1000);

    while (txrx_pool)
    {
	ctx = txrx_pool;
	txrx_pool = ctx->next;

	if (ctx->xfer)
	    usbd_free_xfer(ctx->xfer);

	if (ctx->dma_handle)
	    jdma_free(ctx->dma_handle);

	jfree(ctx);
    }
}

result_t jwifi_usb_bulk_receive(jwifi_usb_txrx_context_t *ctx)
{
    jrt_softc_t *sc = (jrt_softc_t *)ctx->sc;
    
    usbd_setup_xfer(ctx->xfer, sc->bulk_pipe_in, ctx, ctx->buffer, ctx->size,
	USBD_SHORT_XFER_OK, USBD_NO_TIMEOUT, cb_txrx);

    return usbd_transfer(ctx->xfer);
}

result_t jwifi_usb_bulk_send(jwifi_usb_txrx_context_t *ctx)
{
    jrt_softc_t *sc = (jrt_softc_t *)ctx->sc;

    if (!(ctx->size % 16))
    {
	ctx->size += 2;

	DBG_I(DHOST_WIFI, ("jwifi_usb_bulk_send: Enter size + 2 = %d\n", 
            ctx->size));
    }
    
    usbd_setup_xfer(ctx->xfer, sc->bulk_pipe_out, ctx, ctx->buffer, ctx->size,
	USBD_SHORT_XFER_OK, USBD_DEFAULT_TIMEOUT, cb_txrx);

    return  usbd_transfer(ctx->xfer);
}

