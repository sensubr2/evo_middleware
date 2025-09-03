/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>
#include "uw_host_wifi.h"

#include "jrt.h"
#include "jrt_usb.h"
#include "jrt_adapter.h"
#include "jwifi_bss_table.h"
#include "jrt_mlme.h"
#include "jwifi_stm.h"
#include "jwifi_tx.h"
#include "jrt_rx.h"
#include "jrt_init.h"
#include "jwifi_arcfour.h"
#include "jwifi_wpa.h"
#include "jwifi_wep.h"
#include "jwifi_service_task.h"

/* Vendor ID & Product ID to match to the specific WIFI device */
/* Asus Dongle */
#define ASUS_VENDOR_ID          0x0B05
#define ASUS_WIFI_PRODUCT_ID    0x1723
/* Cisco Dongle */
#define CISCO_VENDOR_ID          0x13B1
#define CISCO_WIFI_PRODUCT_ID    0x0020

/********************* USB Core <=> Class driver functions ********************/
 
/**
 * Function name: jwifi_probe
 * Description: This callback called by USB Core to match new attached device
 *              with this class driver. 
 * Parameters: 
 *     @self: (IN) - device private data 
 *
 * Return value: Match level UMATCH_NONE for none and etc.
 * Scope: local,  callback function
 **/
static umatch_t jrt_probe(jdevice_t self)
{
    struct usb_attach_arg *uaa = j_device_get_ivars(self);
    usb_device_descriptor_t *dev_d;

    DBG_V(DHOST_WIFI, ("wifi probe : entered\n"));
    
    /* Get device descriptor */
    dev_d = usbd_get_device_descriptor(uaa->device);
    
    /* identify this wifi device by checking Vendor and Product ID */
    if (dev_d && ((UGETW(dev_d->idVendor) == ASUS_VENDOR_ID && 
        UGETW(dev_d->idProduct) == ASUS_WIFI_PRODUCT_ID) ||  
        (UGETW(dev_d->idVendor) == CISCO_VENDOR_ID && 
        UGETW(dev_d->idProduct) == CISCO_WIFI_PRODUCT_ID)))
    {
        DBG_I(DHOST_WIFI, ("wifi probe : finished vendor and product match\n"));
        return UMATCH_VENDOR_PRODUCT; /* found it by Vendor & Product */
    }
    else
    {
        DBG_X(DHOST_WIFI, ("wifi probe : Trying to match to an unknown device: "
            "Vendor = 0x%x Product = 0x%x\n", UGETW(dev_d->idVendor), 
            UGETW(dev_d->idProduct)));
    }

    DBG_I(DHOST_WIFI, ("wifi probe : finished without match\n"));

    return UMATCH_NONE;
}

/**
 * Function name:  jwifi_attach
 * Description: This callback called by USB Core after successful match of the
 *              new attached device with current class driver.
 *              This callback will create new wifi instance 
 * Parameters: 
 *     @self: (IN) - device private data
 *
 * Return value: 0 on success, otherwise an error code
 * Scope: local, callback function
 **/
static result_t jrt_attach(jdevice_t self)
{
    jrt_softc_t *sc = (jrt_softc_t *)(j_device_get_softc(self));
    uwh_wifi_app_context_t *os_ctx = NULL;
    result_t err = UWE_NXIO;

    DBG_V(DHOST_WIFI, ("jrt_attach: Enter\n"));

    sc->dev_attached = 1;

    err = jwifi_usb_attach(self);
    if (err)
	goto Error;

    /* Initialize BSS table */
    jwifi_bss_table_init(&sc->scan_table);

    /* Init receive */
    err = jwifi_rx_init(sc);
    if (err)
	goto Error;

    /* Initialize MLME */
    err = jwifi_mlme_init(sc, &sc->mlme);
    if (err)
	goto Error;

    /* Initialize WPA */
    sc->wpa = jmalloc(sizeof(jwifi_wpa_t), M_ZERO);
    if (!sc->wpa)
    {
        err = UWE_NOMEM;
	goto Error;
    }

    err = jwifi_wpa_init((jwifi_wpa_t *)sc->wpa, sc);
    if (err)
	goto Error;

    /* Initialize WEP */
    sc->wep = jmalloc(sizeof(jwifi_wep_t), M_ZERO);
    if (!sc->wep)
    {
        err = UWE_NOMEM;
	goto Error;
    }

    err = jwifi_wep_init((jwifi_wep_t *)sc->wep, sc);
    if (err)
	goto Error;

    sc->sec_ctx.pair_cipher = JWIFI_ENCRYPTION_NONE;
    sc->sec_ctx.group_cipher = JWIFI_ENCRYPTION_NONE;
    sc->sec_ctx.ready = 0;

    err = jrt_init_init(sc);
    if (err)
	goto Error;

    err = jwifi_service_task_init(sc);
    if (err)
	goto Error;

    os_ctx = (uwh_wifi_app_context_t *)jmalloc(sizeof(uwh_wifi_app_context_t),
	    M_ZERO);
    if (!os_ctx)
    {
	err = UWE_NOMEM;
	goto Error;
    }

    os_ctx->drv_h = (uwh_wifi_drv_h)sc;
    sc->os_ctx = os_ctx;

    /* Starting device */
    sc->dev_up = 1;
    
    err = jwifi_mlme_start(sc->mlme);
    if (err)
	goto Error;

    jrt_rx(sc);

    jwifi_adapter_radio_on(sc);
    jwifi_asic_switch_channel(sc, sc->link.channel);

    err = jwifi_service_task_start(sc);
    if (err)
	goto Error;

    if (os_cbs && os_cbs->attach)
    {
	err = os_cbs->attach(os_ctx);

	if (err)
	    goto Error;
    }

    DBG_I(DHOST_WIFI, ("jwifi: Device attached successfuly\n"));
    
    return UWE_OK;

Error:

    DBG_E(DHOST_WIFI, ("jrt_attach: Finished with error %d\n",err));

    sc->dev_attached = 0;

    return err;
}    
    
/**
 * Function name:  jwifi_detach
 * Description: This callback called by USB Core when detach event recognized
 *              This calback have to clear all allocated resources.
 * Parameters: 
 *     @self: (IN) - device private data
 *
 * Return value: 0 on success, otherwise an error code
 * Scope: local, callback function
 **/
static result_t jrt_detach(jdevice_t self)
{
    jrt_softc_t *sc = (jrt_softc_t *)(j_device_get_softc(self));
    uwh_wifi_app_context_t *os_ctx = (uwh_wifi_app_context_t *)sc->os_ctx;
    
    DBG_V(DHOST_WIFI, ("jrt_detach: Enter\n"));

    if (os_cbs && os_cbs->detach)
	os_cbs->detach(os_ctx);

    if (os_ctx)
    {
	jfree(os_ctx);
	sc->os_ctx = NULL;
    }

    /* Stopping device */
    sc->dev_up = 0;
    jwifi_service_task_stop(sc);
    jwifi_service_task_uninit(sc);
    jwifi_mlme_stop(sc->mlme);

    /* Detaching device */
    sc->dev_attached = 0;
    jwifi_usb_detach(self);

    /* Uninitialize WEP */
    if (sc->wep)
    {
	jwifi_wep_uninit((jwifi_wep_t *)sc->wep);
	jfree(sc->wep);
    }
    
    /* Uninitialize WPA */
    if (sc->wpa)
    {
	jwifi_wpa_uninit((jwifi_wpa_t *)sc->wpa);
	jfree(sc->wpa);
    }
    
    /* Uninitialize MLME */
    jwifi_mlme_uninit(sc->mlme);
    
    /* Uninit receive */
    jwifi_rx_uninit(sc);

    /* Uninitialize BSS table */
    jwifi_bss_table_uninit(&sc->scan_table);

    /* Uninitialize tx rx pool */
    jwifi_usb_free_txrx_pool(sc);

    DBG_I(DHOST_WIFI, ("jwifi: Device detached successfuly\n"));

    return UWE_OK;
}

/**
 * Function name:  jwifi_suspend
 * Description: This callback called by USB Core during enter in suspend mode.
 * Parameters: 
 *     @self: (IN) - device private data
 *
 * Return value: 0 on success, otherwise an error code
 * Scope: local, callback function
 **/
static result_t jrt_suspend(jdevice_t self)
{
    return UWE_OK;
}

/**
 * Function name:  jwifi_resume
 * Description: This callback called by USB Core during resume.
 * Parameters: 
 *     @self: (IN) - device private data
 *
 * Return value: 0 on success, otherwise an error code
 * Scope: local, callback function
 **/
static result_t jrt_resume(jdevice_t self)
{
    return UWE_OK;
}

/**
 * Function name:  jwifi_ioctl
 * Description: IOCTL Callback 
 * Parameters: 
 *     @self: (IN) - device private data 
 *     @ioctl: (IN) - IOCTL code
 *     @arg: (IN) - IOCTL parameter
 *
 * Return value: 0 on success, otherwise an error code
 * Scope: local
 **/
static result_t jrt_ioctl(jdevice_t self, drv_ioctl_t ioctl, void *arg)
{
    return UWE_INVAL;
}

/* Register the class driver in Core */
DRIVER_USB_DECLARE(jrt)
