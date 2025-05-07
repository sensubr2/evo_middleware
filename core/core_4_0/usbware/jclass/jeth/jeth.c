/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jeth.h"
#include "jeth_adapter.h"

static jeth_adapter_t   *g_adapters = NULL;

static umatch_t jeth_probe(jdevice_t self)
{
    jeth_adapter_t *ad;

    DBG_V(DHOST_ETH, ("jeth_probe: Entered\n"));
    
    for (ad = g_adapters; ad; ad = ad->next)
    {
        if (!ad->usb_probe)
            continue;

        if (ad->usb_probe(ad, self))
        {
            DBG_I(DHOST_ETH, ("jeth_probe: OK, vendor and product match\n"));
            return UMATCH_VENDOR_PRODUCT;
        }
    }

    DBG_W(DHOST_ETH, ("jeth_probe: Finished without match\n"));

    return UMATCH_NONE;
}

static result_t jeth_attach(jdevice_t self)
{
    jeth_adapter_t *ad;
    jeth_softc_t *sc;
    result_t rc = UWE_OK;

    DBG_V(DHOST_ETH, ("jeth_attach: Enter\n"));

    for (ad = g_adapters; ad; ad = ad->next)
    {
        if (!ad->usb_probe)
            continue;

        if (ad->usb_probe(ad, self))
            break;
    }

    if (!ad)
    {
        DBG_E(DHOST_ETH, ("jeth_attach: Device not found\n"));
        return UWE_NODEV;
    }

    sc = (jeth_softc_t *)(j_device_get_softc(self));
    sc->ad = ad;

    if (!ad->usb_attach)
    {
        DBG_E(DHOST_ETH, ("jeth_attach: Method attach not found\n"));
        return UWE_INVAL;
    }

    rc = ad->usb_attach(ad, self, &sc->usb);

    if (rc != UWE_OK)
        return rc;

    DBG_V(DHOST_ETH, ("jeth_attach: OK\n"));

    return UWE_OK;
}    
    
static result_t jeth_detach(jdevice_t self)
{
    jeth_softc_t *sc = (jeth_softc_t *)(j_device_get_softc(self));
    
    DBG_V(DHOST_ETH, ("jeth_detach: Enter\n"));

    if (sc->ad->usb_detach)
        sc->ad->usb_detach(sc->usb);

    DBG_V(DHOST_ETH, ("jeth_detach: OK\n"));

    return UWE_OK;
}

static result_t jeth_suspend(jdevice_t self)
{
    return UWE_OK;
}

static result_t jeth_resume(jdevice_t self)
{
    return UWE_OK;
}

static result_t jeth_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg)
{
    return UWE_INVAL;
}

#include "asix/jeth_asix8817x.h"
#include "asix/jeth_asix88772.h"
#include "pegasus/jeth_pegasus.h"

static result_t jeth_init_construct(void)
{
    jeth_adapter_t *ad;

    ad = jeth_asix8817x_init(NULL);

    ad->next = g_adapters;
    g_adapters = ad;

    ad = jeth_asix88772_init(NULL);

    ad->next = g_adapters;
    g_adapters = ad;

#ifdef CONFIG_JHOST_ETH_PEGASUS_SUPPORT
    ad = jeth_pegasus_init(NULL);

    ad->next = g_adapters;
    g_adapters = ad;
#endif

    return UWE_OK;
}

static result_t jeth_final_destruct(void)
{
    while (g_adapters)
    {
        jeth_adapter_t *ad;

        ad = g_adapters;
        g_adapters = ad->next;

        ad->uninit(ad);
    }

    return UWE_OK;
}

/* Register the class driver in Core */
DRIVER_USB_DECLARE_CUSTOM_INIT(jeth, jeth_init_construct, jeth_final_destruct)
