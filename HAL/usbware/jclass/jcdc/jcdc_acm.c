/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */

/********************************************
 * CDC ACM Class Driver implementation
 ********************************************/
#include "jcdc_general.h"
#include <uw_host_cdc_acm.h>
#include <dev/usb/usbdevs.h>
#include "jcdc_acm.h"
#ifdef CONFIG_JHOST_CDC_ACM_PL2303
#include "jcdc_acm_pl2303.h"
#endif

#include "usbdi.h"

/* ACM specific USB codes */
#define ACM_IFACE_SUBCLASS_CODE         0x02

#define ACM_FUNC_DESC_SUBTYPE           0x02    /* Abstract Control Management 
                                                   Functional descriptor 
                                                   subtype */
/* ACM Class Specific Requests codes */
#define ACM_SET_COMM_FEATURE            0x02
#define ACM_GET_COMM_FEATURE            0x03
#define ACM_CLEAR_COMM_FEATURE          0x04
#define ACM_SET_LINE_CODING             0x20
#define ACM_GET_LINE_CODING             0x21
#define ACM_SET_CONTROL_LINE_STATE      0x22
#define ACM_SEND_BREAK                  0x23

#define IS_CDC_ACM_SC_FULL(sc) IS_CDC_SC_FULL(sc)

/* ACM functional descriptor */
typedef __PACKED_PRE__ struct {
    uint8_t     bFunctionLength;
    uint8_t     bDescriptorType;
    uint8_t     bDescriptorSubtype;
    uint8_t     bmCapabilities;
} __PACKED_POST__ acm_function_desc_t;

typedef enum {
    SET_COMM_FEATURE,
    GET_COMM_FEATURE,
    CLEAR_COMM_FEATURE,
    SET_LINE_CODING,
    GET_LINE_CODING,
    SET_CONTROL_LINE_STATE,
    SEND_BREAK
} acm_req_type;

/* ACM request private structure */
typedef struct {
    jcdc_acm_softc_t                         *sc;
    acm_req_type                              req_type;
    cdc_general_command_cb_t                  command_cb;
    uwh_cdc_app_h                             app_ctx;
} acm_req_priv_t;

static struct vendor_info_t {
    uint16_t vendor_id;
    uint16_t product_id;
    bool_t   device_level;
#define ANY_IFACE                       0xFFFF
    uint16_t iface_id;
    uint16_t configuration_id;
#define QUIRK_SET_CONFIG_2              0x0001
#define QUIRK_BAD_DATA_IFACE_SUB_CLASS  0x0002
#define QUIRK_SINGLE_IFACE              0x0004
    uint16_t quirks;
    result_t (*vendor_init)(jcdc_acm_softc_t *sc);
    result_t (*vendor_check_baudrate)(jcdc_acm_softc_t *sc, uint32_t rate);
} vendor_list[] = {
    /* TODO: remove the device-level quirks (UQ_CDC_ONE_IFACE) and use the
     * interface level quirk (QUIRK_SINGLE_IFACE) from the below 3 ifaces.. */
    { USB_VENDOR_QUALCOMM, USB_PRODUCT_QUALCOMM2_CDMA_MSM, 0, ANY_IFACE, 1, 0,
        NULL, NULL },
#ifdef CONFIG_JHOST_CDC_ACM_PL2303
    { USB_VENDOR_PROLIFIC, USB_PRODUCT_PROLIFIC_PL2303, 0, ANY_IFACE, 1, 0,
        jcdc_acm_pl2303_init, jcdc_acm_pl2303_check_baudrate },
    { USB_VENDOR_ATEN, USB_PRODUCT_ATEN_UC232A, 0, ANY_IFACE, 1, 0,
        jcdc_acm_pl2303_init, jcdc_acm_pl2303_check_baudrate },
#endif
    { USB_VENDOR_ELSA, USB_PRODUCT_ELSA_MODEM1, 1, ANY_IFACE, 0,
        QUIRK_SET_CONFIG_2 | QUIRK_BAD_DATA_IFACE_SUB_CLASS,  NULL, NULL },
    { USB_VENDOR_HUAWEI, USB_PRODUCT_HUAWEI_PHOTON_ACM, 0, 0, 1, 
        QUIRK_SINGLE_IFACE, NULL, NULL }, 
    { USB_VENDOR_QUALCOMMINC, USB_PRODUCT_QUALCOMMINC_ZTE_CDMA_MODEM, 0, 0, 1,
        QUIRK_SINGLE_IFACE , NULL, NULL },
    { USB_VENDOR_QUALCOMMINC, USB_PRODUCT_QUALCOMMINC_ZTE_WCDMA_MODEM, 0, 2, 1,
        QUIRK_SINGLE_IFACE , NULL, NULL },
#ifndef CONFIG_HUAWEI_PHOTON_MODEM_ONLY
    { USB_VENDOR_HUAWEI, USB_PRODUCT_HUAWEI_PHOTON_ACM, 0, 1, 1,
        QUIRK_SINGLE_IFACE, NULL, NULL }, 
    { USB_VENDOR_HUAWEI, USB_PRODUCT_HUAWEI_PHOTON_ACM, 0, 2, 1,
        QUIRK_SINGLE_IFACE, NULL, NULL }
#endif
};
#define VENDOR_LIST_SIZE (sizeof(vendor_list)/sizeof(struct vendor_info_t))

static result_t acm_send_request(uwh_cdc_dev_h dev_ctx, uint8_t bm_req_type,
    uint8_t b_req, uint16_t w_val, uint16_t w_len, uint8_t *buffer,
    acm_req_type type, cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx);
static bool_t is_acm_func_desc(usb_descriptor_t *desc, void *arg);
static bool_t is_acm_data_iface_desc(usb_descriptor_t *desc, void *arg);
static bool_t is_acm_comm_iface_desc(usb_descriptor_t *desc, void *arg);
static void acm_interrupt_handler(usbd_xfer_handle xfer, 
    usbd_private_handle priv,result_t status);

/* Application Callbacks Structure */
static uwh_acm_callbacks_t *app_callback_h = NULL;


static void cb_release(usbd_xfer_handle xfer, usbd_private_handle priv)
{
    DBG_V(DHOST_CDC_ACM, ("cb_release: xfer %p\n", xfer));

    if (!xfer)
        return;
    
    usbd_free_xfer(xfer);
}

/**
 * Function name:  uwh_acm_enable
 * Description:    Enables an attached ACM device.    
 * Parameters:
 *     @dev_ctx: (IN) ACM class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_enable(uwh_cdc_dev_h dev_ctx)
{
    result_t rc = UWE_OK;
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_acm_enable");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    if (sc->cdc_sc.state == CDC_DEV_ENABLED)
        goto Exit;

    /* If extra data desc, there is no interrupt pipe */
    if (IS_CDC_ACM_SC_FULL(sc->cdc_sc))
    {
        /* Open interrupt pipe for device notifications */
        MEM_DESC_SET(&sc->notif_membuf, sc->notif_buf, 0, NULL);
        rc = usbd_open_pipe_intr(sc->cdc_sc.c_iface, sc->cdc_sc.intr_ep, 
            USBD_SHORT_XFER_OK, &sc->cdc_sc.intr_pipe_in, sc, &sc->notif_membuf,
            sc->notif_buf_size, acm_interrupt_handler, USBD_DEFAULT_INTERVAL);
        if (rc)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Unable to open interrupt pipe\n",
                fname));
            goto Exit;
        }
    }

    /* Enable successful */
    sc->cdc_sc.state = CDC_DEV_ENABLED;
    DBG_V(DHOST_CDC_ACM, ("%s: ACM device [%p] enabled\n", fname, sc));

Exit:
    return rc;
}

/**
 * Function name:  uwh_acm_disable
 * Description:    Disables an attached ACM device.   
 * Parameters:
 *     @dev_ctx: (IN) ACM class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_disable(uwh_cdc_dev_h dev_ctx)
{
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_acm_disable");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    if (sc->cdc_sc.state < CDC_DEV_ENABLED) /* ACM device not enabled */
        goto Exit;

    if (sc->cdc_sc.intr_pipe_in)
    {
        usbd_abort_pipe(sc->cdc_sc.intr_pipe_in);
        usbd_close_pipe(sc->cdc_sc.intr_pipe_in);
        sc->cdc_sc.intr_pipe_in = NULL;
    }

    if (sc->cdc_sc.bulk_pipe_in)
        usbd_abort_pipe(sc->cdc_sc.bulk_pipe_in);

    if (sc->cdc_sc.bulk_pipe_out)
        usbd_abort_pipe(sc->cdc_sc.bulk_pipe_out);

    /* Disable successful */
    sc->cdc_sc.state = CDC_DEV_ATTACHED;
    DBG_V(DHOST_CDC_ACM, ("%s: ACM device [%p] disabled\n", fname, sc));

Exit:
    return UWE_OK;
}

/**
 * Function name:  acm_single_iface_match
 * Description:    Checks if there is a vendor-specific interface descriptor
 *                 that has all of the required endpoints. 
 * Parameters:
 *     @dev: (IN) Device handle.
 *     @sc:  (IN) Soft ACM device context.
 *
 * Return value:   UMATCH_NONE if no matching interface descriptor was found;
 *                 otherwise UMATCH_IFACECLASS_IFACESUBCLASS_IFACEPROTO.
 * Scope:          Local
 **/
static umatch_t acm_single_iface_match(jdevice_t dev, jcdc_acm_softc_t *sc)
{
    umatch_t match = UMATCH_NONE;
    result_t rc;
    uint8_t ep_intr_addr = 0;
    uint16_t ep_intr_mps = ACM_MAX_NOTIFICATION_SIZE;
    uint8_t ep_bi_addr = 0;
    uint8_t ep_bo_addr = 0;
    usb_config_descriptor_t *conf_d = NULL;
    usb_interface_descriptor_t *iface_d = NULL;
    usbd_interface_handle iface_h;
    usb_endpoint_descriptor_t *ep_d = NULL;
    int_t i;
    struct usb_attach_arg *uaa = 
        (struct usb_attach_arg *)j_device_get_ivars(dev);    
    DECLARE_FNAME("acm_single_iface_match");

    conf_d = uaa->device->default_cdesc;
    rc = usbd_device2interface_handle(uaa->device, uaa->ifaceno,
        &iface_h);
    if (rc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed to retrieve interface "
            "handle\n", fname));
        goto Exit;
    }

    iface_d = usbd_get_interface_descriptor(iface_h);
    if (!iface_d)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed to retrieve interface "
            "descriptor\n", fname));
        goto Exit;
    }

    for (i = 0; i < iface_d->bNumEndpoints; i++)
    {
        ep_d = usbd_find_edesc(conf_d, iface_h->index, 
            iface_d->bAlternateSetting, i);

        if (!ep_d)
            break;

        if (UE_GET_XFERTYPE(ep_d->bmAttributes) == UE_INTERRUPT)
        {
            ep_intr_addr = ep_d->bEndpointAddress;
            ep_intr_mps = ua_get_le16(&ep_d->wMaxPacketSize) & UE_SIZE_VALID;
        }

        else if (UE_GET_XFERTYPE(ep_d->bmAttributes) == UE_BULK)
        {
            if (UE_GET_DIR(ep_d->bEndpointAddress) == UE_DIR_IN)
                ep_bi_addr = ep_d->bEndpointAddress;
            else
                ep_bo_addr = ep_d->bEndpointAddress;
        }
    }

    if (ep_bi_addr && ep_bo_addr)
    {
        /* Found match - fill sc before returning */
        match = UMATCH_IFACECLASS_IFACESUBCLASS_IFACEPROTO;
        sc->cdc_sc.c_iface = sc->cdc_sc.d_iface = iface_h;
        sc->cdc_sc.intr_ep = ep_intr_addr;
        sc->cdc_sc.intr_mps = ep_intr_mps;
        sc->cdc_sc.bulk_ep_in = ep_bi_addr;
        sc->cdc_sc.bulk_ep_out = ep_bo_addr;
    }

Exit:
    return match;
}

/**
 * Function name:  acm_iad_match
 * Description:    Checks a given interface association descriptor for the
 *                 required associated interfaces.   
 * Parameters:
 *     @dev: (IN) Device handle.
 *     @sc:  (IN) Soft ACM device context.
 *
 * Return value:   UMATCH_NONE if no IAD/supported associated ifaces were found;
 *                 otherwise UMATCH_IFACECLASS_IFACESUBCLASS_IFACEPROTO.
 * Scope:          Global
 **/
static umatch_t acm_iad_match(jdevice_t dev, jcdc_acm_softc_t *sc)
{
    /* Match at IAD level - device is configured */
    umatch_t match = UMATCH_NONE;
    result_t rc;
    usbd_interface_handle iface_h;
    usbd_iad_handle iad_h;
    usb_endpoint_descriptor_t *ep_d;
    usb_endpoint_descriptor_t *bi_ep_d = NULL;
    usb_endpoint_descriptor_t *bo_ep_d = NULL;
    uint8_t iface_num, last_iface;

    struct usb_attach_arg *uaa = 
        (struct usb_attach_arg *)j_device_get_ivars(dev);    
    DECLARE_FNAME("acm_iad_match");
    iad_h = uaa->iad;

    /* We go over the associated interfaces in order to find a match with ACM
     * requirements */
    iface_num = iad_h->iaddesc->bFirstInterface;
    last_iface = iface_num + iad_h->iaddesc->bInterfaceCount;

    for(; iface_num < last_iface; iface_num++)
    {
        /* Get the interface */
        rc = usbd_device2interface_handle(uaa->device, iface_num, &iface_h);
        if (rc)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Failed to get interface descriptor %d\n",
                fname, iface_num));
            goto Exit;
        }

        DBG_X(DHOST_CDC_ACM, ("%s: Got iface desc - bInterfaceClass %d, "
            "bInterfaceSubClass %d, bInterfaceProtocol %d\n", fname,
            iface_h->idesc->bInterfaceClass, 
            iface_h->idesc->bInterfaceSubClass,
            iface_h->idesc->bInterfaceProtocol));

        /* Match the interface to the expected ACM types */
        if ((iface_h->idesc->bInterfaceClass == CDC_COMM_IFACE_CLASS_CODE) &&
            (iface_h->idesc->bInterfaceSubClass == ACM_IFACE_SUBCLASS_CODE) &&
            (iface_h->idesc->bInterfaceProtocol == CDC_IFACE_PROTOCOL_AT) &&
            !sc->cdc_sc.c_iface)
        {
            /* Communication Class Interface expects 1 interrupt EP */
            if (iface_h->idesc->bNumEndpoints != 1)
                continue;
            /* Get the relevant EP info */
            ep_d = usbd_interface2endpoint_descriptor(iface_h, 0);
            if (UE_GET_XFERTYPE(ep_d->bmAttributes) != UE_INTERRUPT)
                continue;
            sc->cdc_sc.intr_ep = ep_d->bEndpointAddress;
            sc->cdc_sc.intr_mps = ua_get_le16(&ep_d->wMaxPacketSize) &
                UE_SIZE_VALID;
            sc->cdc_sc.c_iface = iface_h;
        }
        else if ((iface_h->idesc->bInterfaceClass == CDC_DATA_IFACE_CLASS_CODE)
            && (iface_h->idesc->bInterfaceSubClass == 
            CDC_DATA_IFACE_SUBCLASS_CODE) &&
            (iface_h->idesc->bInterfaceProtocol == CDC_IFACE_PROTOCOL_NONE))
        {
            uint8_t  ep_num;
            usb_interface_descriptor_t *idesc;
            usb_config_descriptor_t *cdesc;

            cdesc = usbd_get_config_descriptor(uaa->device);
            idesc = usbd_get_interface_descriptor(iface_h);

            /* Go over the EPs of the Data Interface */
            for (ep_num = 0; ep_num < idesc->bNumEndpoints; ep_num++)
            {
                /* Get the EP descriptor */
                ep_d = usbd_find_edesc(cdesc, iface_h->index, 
                    idesc->bAlternateSetting, ep_num);
                if (ep_d)
                {
                    /* Expect bulk EP */
                    if (UE_GET_XFERTYPE(ep_d->bmAttributes) != UE_BULK)
                    {
                        DBG_W(DHOST_CDC_ACM, ("%s: Data Interface - not bulk EP"
                            " [%d : %d]\n", fname, ep_num, 
                            UE_GET_XFERTYPE(ep_d->bmAttributes)));
                        continue;
                    }
                    /* Save EP address */
                    if (UE_GET_DIR(ep_d->bEndpointAddress) == UE_DIR_IN)
                        bi_ep_d = ep_d;
                    else
                        bo_ep_d = ep_d;
                }
            }

            if (bi_ep_d && bo_ep_d)
            {
                sc->cdc_sc.d_iface = iface_h;
                sc->cdc_sc.bulk_ep_in = bi_ep_d->bEndpointAddress;
                sc->cdc_sc.bulk_ep_out = bo_ep_d->bEndpointAddress;
            }

        }
    }
    /* Check that we got everything */
    if (IS_CDC_ACM_SC_FULL(sc->cdc_sc))
        match = UMATCH_IFACECLASS_IFACESUBCLASS_IFACEPROTO;

Exit:
    DBG_V(DHOST_CDC_ACM,("%s: Finished - match level %d\n", fname, match));
    return match;
}

/**
 * Function name:  jcdc_acm_probe
 * Description:    Checks the device's compatibility level with the driver.
 * Parameters:
 *     @dev: (IN) Device handle.
 *
 * Return value:   UMATCH_NONE if the required interfaces weren't found, or if
 *                 no application is registered with the driver;
 *                 otherwise UMATCH_IFACECLASS_IFACESUBCLASS_IFACEPROTO.
 * Scope:          Global
 **/
static umatch_t jcdc_acm_probe(jdevice_t dev)
{
    umatch_t rc = UMATCH_NONE;
    usb_device_descriptor_t *dev_d;
    usb_config_descriptor_t *conf_d;
    usb_interface_descriptor_t *iface_d;
    jcdc_acm_softc_t *sc;
    int_t i;
    struct usb_attach_arg *uaa = 
        (struct usb_attach_arg *)j_device_get_ivars(dev);    

    DECLARE_FNAME("jcdc_acm_probe");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    sc = (jcdc_acm_softc_t *)j_device_get_softc(dev);

    if (!uaa->device)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Invalid attach argument\n", fname));
        goto Exit;
    }

    /* Get device descriptor */
    dev_d = usbd_get_device_descriptor(uaa->device);
    if (!dev_d)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: NULL device descriptor\n", fname));
        goto Exit;
    }

    /* Check for vendor and product IDs from a static list */
    for (i = 0; i < VENDOR_LIST_SIZE; i++)
    {
        if (UGETW(dev_d->idVendor) != vendor_list[i].vendor_id)
            continue;

        if (UGETW(dev_d->idProduct) != vendor_list[i].product_id)
            continue;

	/* Device level probe */
        if (vendor_list[i].device_level && !uaa->iface)
            rc = UMATCH_VENDOR_PRODUCT;

        /* Interface level probe - check if iface number & configuration number
         * match */
        if (!vendor_list[i].device_level && uaa->iface)
        {
            uint16_t dev_config_id, dev_iface_id;
            uint16_t vendor_config_id, vendor_iface_id;

            dev_config_id = uaa->device->default_cdesc->bConfigurationValue;
            dev_iface_id = uaa->ifaceno;
            vendor_config_id = vendor_list[i].configuration_id;
            vendor_iface_id = vendor_list[i].iface_id;

            if (dev_config_id == vendor_config_id && 
                (vendor_iface_id == ANY_IFACE ||
                vendor_iface_id == dev_iface_id))
            {

                DBG_V(DHOST_CDC_ACM, ("%s: Matched vid [0x%04x], pid [0x%04x], "
                    "conf 0x%d, iface 0x%d\n", fname, 
                    ua_get_le16(dev_d->idVendor), ua_get_le16(dev_d->idProduct),
                    vendor_config_id, vendor_iface_id));
                return UMATCH_VENDOR_PRODUCT_CONF_IFACE;
            }
        }
    }

    /* Probe at device level - device is not configured */
    if (!uaa->iad && !uaa->iface)
    {
        DBG_V(DHOST_CDC_ACM, ("%s: Device level probe\n", fname));

        /* Check device class codes */
        if (dev_d->bDeviceClass != CDC_CLASS_CODE)
            goto Exit;

        /* Device identifies as CDC device; need to check communication
         * interface to determine if ACM device. */
        conf_d = uaa->device->default_cdesc;

        /* Find Communication Class Interface descriptor */
        iface_d = (usb_interface_descriptor_t *)
            cdc_find_desc(conf_d, is_acm_comm_iface_desc, sc);
        if (!iface_d)
        {
            DBG_W(DHOST_CDC_ACM, ("%s: Found CDC device - no ACM "
                "Communication Class Interface descriptor\n", fname));
            goto Exit;
        }

        /* Find Data Class Interface descriptor */
        iface_d = (usb_interface_descriptor_t *)
            cdc_find_desc(conf_d, is_acm_data_iface_desc, sc);
        if (!iface_d)
        {
            DBG_W(DHOST_CDC_ACM, ("%s: Found CDC device - no ACM Data Class"
                " Interface descriptor\n", fname));
            goto Exit;
        }

        /* Found both interfaces descriptors - full ACM match */
        rc = UMATCH_IFACECLASS_IFACESUBCLASS_IFACEPROTO;

        /* End of probe at device level */
        goto Exit;
    }

    /* If not a multi-function device - return */
    if (!uaa->iad)
    {
        DBG_W(DHOST_CDC_ACM, ("%s: No match (device and IAD levels)\n", fname));
        goto Exit;
    }

    /* Probe at IAD level - device is configured */
    rc = acm_iad_match(dev, sc);

Exit:
    if ((rc != UMATCH_NONE) && (!app_callback_h))
    {
        DBG_E(DHOST_CDC_ACM, ("ACM: No application registered with this"
            " driver\n"));
        /* We can't service this device */
        rc = UMATCH_NONE;
    }

    DBG_V(DHOST_CDC_ACM, ("%s: Finished, rc = %d\n", fname, rc));
    return rc;
}

/**
 * Function name:  acm_interrupt_handler
 * Description:    Handles interrupt messages (device notifications) from the
 *                 device.
 * Parameters:
 *     @xfer:   (IN) Transfer handle.
 *     @priv:   (IN) Soft ACM device context.
 *     @status: (IN) Not used, but is part of the function prototype.
 * 
 * Return value:   None
 * Scope:          Local
 **/
static void acm_interrupt_handler(usbd_xfer_handle xfer, 
    usbd_private_handle priv, result_t status)
{
    bool_t con_stat;
    cdc_notification_t *notif;
    uint8_t *notif_data;
    uint16_t serial_state; 
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)priv;
    DECLARE_FNAME("acm_interrupt_handler");

    if (!xfer || !xfer->class_buffer || !xfer->class_buffer->vaddr)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Null xfer or xfer buffer\n", fname));
        return;
    }

    if (status != UWE_OK)
    {
        DBG_W(DHOST_CDC_ACM, ("%s: Notification failed (%u)\n", fname,
            status));
        return;
    }

    if (xfer->actlen < sizeof(cdc_notification_t))
    {
        DBG_W(DHOST_CDC_ACM, ("%s: Invalid notification size\n", fname));
        return;
    }

    notif = (cdc_notification_t *)sc->notif_buf;
    if (!notif)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Null buffer in notification\n", fname));
        return;
    }

    notif_data = (uint8_t*)(notif + 1);

    /* Retrieve notification from xfer */
    switch (notif->bNotification)
    {
    case CDC_NETWORK_CONNECTION:
        /* The connection status is kept in the request's bRequest field */
        con_stat = (ua_le16toh(&notif->wValue)) ? 1 : 0;
        DBG_X(DHOST_CDC_ACM, ("%s: Received NETWORK_CONNECTION, connection "
            "status %d\n", fname, con_stat));
        if (app_callback_h->net_connection)
            app_callback_h->net_connection(sc->cdc_sc.app_ctx, con_stat);
        break;

    case CDC_RESPONSE_AVAILABLE:
        DBG_X(DHOST_CDC_ACM, ("%s: Received RESPONSE_AVAILABLE\n", fname));
        if (app_callback_h->response_available)
            app_callback_h->response_available(sc->cdc_sc.app_ctx); 
        break;

    case CDC_SERIAL_STATE:
        serial_state = ua_le16toh(notif_data);
        DBG_X(DHOST_CDC_ACM, ("%s: Received SERIAL_STATE\n", fname));
        if (app_callback_h->serial_state)
            app_callback_h->serial_state(sc->cdc_sc.app_ctx, serial_state);
        break;

    default:
        DBG_E(DHOST_CDC_ACM, ("ACM Host received unknown notification: %x\n",
            notif->bNotification));
    }
}

/**
 * Function name:  jcdc_acm_detach
 * Description:    ACM device detach driver method callback.
 * Parameters:
 *     @dev: (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_acm_detach(jdevice_t dev)
{
    jcdc_acm_softc_t *sc;
    DECLARE_FNAME("jcdc_acm_detach");

    DBG_V(DHOST_CDC_ACM, ("%s: Detaching ACM device %p\n", fname, dev));
    if (!dev)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Invalid dev\n", fname));
        return UWE_INVAL;
    }
    sc = (jcdc_acm_softc_t *)j_device_get_softc(dev);
    if (!sc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Invalid ctx\n", fname));
        return UWE_INVAL;
    }

    /* Call the application's detach callback */
    if (app_callback_h->detach)
        app_callback_h->detach(sc->cdc_sc.app_ctx);

    /* Check that the application called uwh_acm_disable */
    KASSERT(sc->cdc_sc.state == CDC_DEV_ATTACHED,
        ("CDC ACM was not disabled properly.\n"));

    cdc_close_data_pipes(&sc->cdc_sc);

#ifdef CONFIG_JHOST_CDC_UTILS
    /* Abort pending "safe" transfers */
    cdc_utils_abort(sc);
#endif

    if (sc->cdc_sc.intr_pipe_in)
    {
        usbd_abort_pipe(sc->cdc_sc.intr_pipe_in);
        usbd_close_pipe(sc->cdc_sc.intr_pipe_in);
        sc->cdc_sc.intr_pipe_in = NULL;
    }

    if (sc->notif_buf)
        jfree(sc->notif_buf);

    sc->cdc_sc.state = CDC_DEV_DISCONNECTED;

    return UWE_OK;
}

/**
 * Function name:  jcdc_acm_attach
 * Description:    ACM device detach driver method callback.
 * Parameters:
 *     @dev: (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_acm_attach(jdevice_t dev)
{
    result_t rc;
    uint8_t i;
    jcdc_acm_softc_t *sc;
    struct usb_attach_arg *uaa;
    usb_config_descriptor_t *conf_d = NULL;
    usb_interface_descriptor_t *c_iface_d, *d_iface_d;
    usb_endpoint_descriptor_t *ep_d;
    acm_function_desc_t *func_d = NULL;
    usb_device_descriptor_t *dev_d;

    DECLARE_FNAME("jcdc_acm_attach");
    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    uaa = j_device_get_ivars(dev);    

    /* Build the softc structure */
    sc = j_device_get_softc(dev);
    sc->cdc_sc.dev = dev;
    sc->cdc_sc.device = uaa->device;
    sc->cdc_sc.drv_type = JCDC_ACM;
    sc->cdc_sc.state = CDC_DEV_DISCONNECTED;
    sc->uq_flags = usbd_get_quirks(uaa->device)->uq_flags;
    sc->vendor_init = NULL;

    /* Get device descriptor */
    dev_d = usbd_get_device_descriptor(uaa->device);
    if (!dev_d)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: NULL device descriptor\n", fname));
        rc = UWE_INVAL;
        goto Error;
    }

    /* Check for vendor and product IDs from a static list */
    for (i = 0; i < VENDOR_LIST_SIZE; i++)
    {
        if (UGETW(dev_d->idVendor) != vendor_list[i].vendor_id)
            continue;

        if (UGETW(dev_d->idProduct) != vendor_list[i].product_id)
            continue;

        sc->quirks = vendor_list[i].quirks;
        sc->vendor_init = vendor_list[i].vendor_init;
        sc->vendor_check_baudrate = vendor_list[i].vendor_check_baudrate;
        break;
    }

    if (!uaa->iface)
    {
        /* Device level attach - the device is not yet configured. */
        /* Need to send a Set Configuration request to the device. */
        if (sc->quirks & QUIRK_SET_CONFIG_2)
        {
            rc = usbd_set_config_no(uaa->device, 2, 1);
        }
        else
        {
            rc = usbd_set_config_no(uaa->device, 
                uaa->device->default_cdesc->bConfigurationValue, 1);
        }

        if (rc)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Set configuration failure [%s]\n", 
                fname, uwe_str(rc)));
            goto Error;
        }
        /* Device is configured, get the configuration descriptor */
        conf_d = uaa->device->cdesc;
        if (!conf_d)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Failed to retrieve configuration "
                "descriptor\n", fname));
            rc = UWE_INVAL;
            goto Error;
        }

        /* Find the 2 types of interfaces */
        c_iface_d = (usb_interface_descriptor_t *)
            cdc_find_desc(conf_d, is_acm_comm_iface_desc, sc);
        d_iface_d = (usb_interface_descriptor_t *)
            cdc_find_desc(conf_d, is_acm_data_iface_desc, sc);

        if (!c_iface_d || !d_iface_d )
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Failed to find valid ACM "
                "interfaces\n", fname));
            rc = UWE_NODEV;
            goto Error;
        }

        if (usbd_device2interface_handle(uaa->device, 
            c_iface_d->bInterfaceNumber, &sc->cdc_sc.c_iface) ||
            usbd_device2interface_handle(uaa->device, 
            d_iface_d->bInterfaceNumber, &sc->cdc_sc.d_iface))
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Failed to retrieve interfaces handles"
                "\n", fname));
            rc = UWE_NODEV;
            goto Error;
        }
        /* Check interrupt EP */
        ep_d = usbd_interface2endpoint_descriptor(sc->cdc_sc.c_iface, 0);
        if (!ep_d || UE_GET_XFERTYPE(ep_d->bmAttributes) != UE_INTERRUPT)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Invalid EP in the Communication "
                "Interface\n", fname));
            rc = UWE_NODEV;  
            goto Error;
        }
        sc->cdc_sc.intr_ep = ep_d->bEndpointAddress;
        sc->cdc_sc.intr_mps = ua_get_le16(&ep_d->wMaxPacketSize) &
            UE_SIZE_VALID;

        /* Fill in the EPs addresses*/
        for (i = 0; i < d_iface_d->bNumEndpoints; i++)
        {
            ep_d = usbd_find_edesc(conf_d, sc->cdc_sc.d_iface->index, 
                d_iface_d->bAlternateSetting, i);
            if (!ep_d || UE_GET_XFERTYPE(ep_d->bmAttributes) != UE_BULK)
            {
                DBG_E(DHOST_CDC_ACM, ("%s: Invalid EP in the Data Interface\n",
                    fname));
                rc = UWE_NODEV;  
                goto Error;
            }

            if (UE_GET_DIR(ep_d->bEndpointAddress) == UE_DIR_IN)
                sc->cdc_sc.bulk_ep_in = ep_d->bEndpointAddress;
            else 
                sc->cdc_sc.bulk_ep_out = ep_d->bEndpointAddress;
        }

        /* Check that we got all ifaces & EPs */
        if (!IS_CDC_ACM_SC_FULL(sc->cdc_sc))
        {
            rc = UWE_INVAL;
            goto Error;
        }
    }
    else if (uaa->iad)
    {
        /* Call acm_iad_match to initialize sc relevant info */
        if (!acm_iad_match(dev, sc))
        {
            /* Should not happen - everything was checked during probe */
            DBG_E(DHOST_CDC_ACM, ("%s: Couldn't match the attaching device to "
                "ACM driver\n", fname));
            rc = UWE_UNKNOWN;
            goto Error;
        }
        conf_d = sc->cdc_sc.device->cdesc;
    }
    else if (sc->uq_flags & UQ_CDC_ONE_IFACE || sc->quirks & QUIRK_SINGLE_IFACE)
    {
        umatch_t match;
        match = acm_single_iface_match(dev, sc);
        DBG_IF (match)
        {
            DBG_I(DHOST_CDC_ACM, ("%s: Found custom interface "
                "descriptor\n", fname));
        }
        conf_d = sc->cdc_sc.device->cdesc;
    }

    /* Allocate buffer for notifications */
    if (sc->cdc_sc.intr_ep && sc->cdc_sc.intr_mps)
    {
        if (sc->uq_flags & UQ_CDC_NOTIF_NO_ZLP)
        {
            sc->notif_buf_size = sc->cdc_sc.intr_mps;
        }
        else
        {
            sc->notif_buf_size = CDC_NOTIF_BUF_SIZE(sc->cdc_sc.intr_mps,
                ACM_MAX_NOTIFICATION_SIZE);
        }

        sc->notif_buf = jmalloc(sc->notif_buf_size, 0);
        if (!sc->notif_buf)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Failed to allocate buffer for "
                "notifications\n", fname));
            rc = UWE_NOMEM;
            goto Error;
        }
    }

    rc = cdc_open_data_pipes(&sc->cdc_sc);
    if (rc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Cannot open bulk pipes.\n",
            fname));
        goto Error;
    }

    /* Parse functional descriptors and fill the attach_info structure */
    func_d = (acm_function_desc_t *)cdc_find_desc(conf_d, is_acm_func_desc, sc);
    if (func_d)
    {
        /* Get the capabilities field  */
        sc->capabilities = func_d->bmCapabilities;
        DBG_I(DHOST_CDC_ACM, ("%s: Found functional descriptor "
            "capabilities : %x\n", fname, sc->capabilities));
    }
    else
    {
        sc->capabilities = 0xff;

        DBG_IF(!(sc->uq_flags & UQ_CDC_NO_CAPABILITY_DESC))
        {
            DBG_W(DHOST_CDC_ACM, ("%s: Could not extract necessary information "
                "from the device's functional descriptor\n", fname));
        }
    }

    if (sc->vendor_init)
    {
        rc = sc->vendor_init(sc);
        if (rc)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Failed vendor specific initialization "
                "- %d\n", fname, rc));
            goto Error;
        }
    }
        
    /* Change device state */
    sc->cdc_sc.state = CDC_DEV_ATTACHED;

    /* Report new device to the application and get a context */
    rc = app_callback_h->attach(sc, sc->capabilities, &sc->cdc_sc.app_ctx);
    if (rc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed to attach to application - %d\n",
            fname, rc));
        goto Error;
    }

    DBG_V(DHOST_CDC_ACM, ("%s: Attaching ACM device successful dev=%p app_ctx="
        "%p\n", fname, sc, sc->cdc_sc.app_ctx));

    return UWE_OK;

Error:
    if (sc->cdc_sc.state == CDC_DEV_ATTACHED)
        jcdc_acm_detach(dev);
    else if (sc->notif_buf)
        jfree(sc->notif_buf);

    /* clean pipes */
    cdc_close_data_pipes(&sc->cdc_sc);

    return rc;
}

/**
 * Function name:  jcdc_acm_ioctl
 * Description:    ACM IOCTL handler driver method callback.
 * Parameters:
 *     @dev:   (IN) Device handle.
 *     @ioctl: (IN) IOCTL code.
 *     @arg:   (IN) Pointer to IOCTL arguments (NULL if there are no arguments).
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_acm_ioctl(jdevice_t dev, drv_ioctl_t ioctl, void *arg)
{
    /* Not supported */
    DECLARE_FNAME("jcdc_acm_ioctl");
    DBG_E(DHOST_CDC_ACM, ("%s: Ioctl %d not supported\n", fname, ioctl));

    return UWE_INVAL;
}

/**
 * Function name:  jcdc_acm_suspend
 * Description:    ACM device suspend driver method callback.
 * Parameters:
 *     @dev: (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_acm_suspend(jdevice_t dev)
{
    result_t rc = UWE_OK;
    jcdc_acm_softc_t *sc;
    DECLARE_FNAME("jcdc_acm_suspend");

    sc = j_device_get_softc(dev);

    DBG_V(DHOST_CDC_ACM, ("%s: Suspending ACM device\n", fname));

    if (sc->cdc_sc.state == CDC_DEV_SUSPENDED)
    {
        DBG_W(DHOST_CDC_ACM, ("%s: Device is already suspended\n", fname));
        /* Return with no error code */
        goto Exit;
    }

    /* Disable & close pipes */
    sc->cdc_sc.pre_suspention_state = sc->cdc_sc.state;
    rc = uwh_acm_disable(sc);
    DBG_IF(rc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed disable [%d]\n", fname, rc));
    }

    sc->cdc_sc.state = CDC_DEV_SUSPENDED;

    DBG_V(DHOST_CDC_ACM, ("%s: ACM device suspended [%p]\n", fname, sc));

Exit:
    return rc;
}

/**
 * Function name:  jcdc_acm_resume
 * Description:    ACM device resume driver method callback.
 * Parameters:
 *     @dev: (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_acm_resume(jdevice_t dev)
{
    result_t rc = UWE_OK;
    jcdc_acm_softc_t *sc;
    DECLARE_FNAME("jcdc_acm_resume");

    sc = j_device_get_softc(dev);

    DBG_V(DHOST_CDC_ACM, ("%s: Resuming ACM device\n", fname));

    if (sc->cdc_sc.state != CDC_DEV_SUSPENDED) 
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Device is already active\n", fname));
        goto Exit;
    }

    /* Set state to attached - allowing default pipe communication */
    sc->cdc_sc.state = CDC_DEV_ATTACHED;

    /* Re-enable the device if it was enabled before suspension */
    if (sc->cdc_sc.pre_suspention_state == CDC_DEV_ENABLED)
    {
        rc = uwh_acm_enable(sc);
        /* Even if failed to enable the device - it is still resumed*/
        DBG_IF(rc)
        {
            DBG_E(DHOST_CDC_ACM, ("%s: Failed enabling ACM device [%p]\n", 
                fname, sc));
        }
    }

Exit:
    return rc;
}

/**
 * Function name:  uwh_acm_suspend
 * Description:    Suspends normal operation of an ACM device.
 * Parameters:
 *     @dev_ctx: (IN) ACM class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_suspend(uwh_cdc_dev_h dev_ctx)
{
    result_t rc = UWE_INVAL;
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_acm_suspend");

    if (!sc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Invalid ACM device context\n", fname));
        goto Exit;
    }

    /* Suspending the device using the Core's suspend function */
    rc = jcdc_acm_suspend(sc->cdc_sc.dev);
    if (rc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Error suspending acm device\n", fname));
        goto Exit;
    }

    /* Notify parent that we are inactive and want to suspend */
    rc = j_device_ioctl(j_device_get_parent(sc->cdc_sc.dev), 
        DRV_IOCTL_PWR_CHILD_SUSPEND, (void *)sc->cdc_sc.dev);

Exit:
    return rc;
}

/**
 * Function name:  uwh_acm_resume
 * Description:    Resumes normal operation of a suspended ACM device.
 * Parameters:
 *     @dev_ctx: (IN) ACM class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_resume(uwh_cdc_dev_h dev_ctx)
{
    result_t rc = UWE_INVAL;
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_acm_resume");

    if (!sc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Invalid ACM device context\n", fname));
        goto Exit;
    }

    /* Notify parent that we are trying to resume */
    rc = j_device_ioctl(j_device_get_parent(sc->cdc_sc.dev), 
        DRV_IOCTL_PWR_CHILD_RESUME, (void *)sc->cdc_sc.dev);
    if (rc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Error notifying parrent of resume "
            "state\n", fname));
        goto Exit;
    }

    /* Resuming the device using the Core's resume function */
    rc = jcdc_acm_resume(sc->cdc_sc.dev);

Exit:
    return rc;

}

/**
 * Function name:  uwh_acm_register
 * Description:    Registers an application with the ACM class driver.
 *                 The application uses this function to pass its required
 *                 callback functions to the class driver (@acm_cb).
 * Parameters:
 *     @acm_cb: (IN) Pointer to a structure of required application callbacks.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_register(uwh_acm_callbacks_t *acm_cb)
{
    result_t rc = UWE_INVAL;
    DECLARE_FNAME("uwh_acm_register");

    if (!acm_cb)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Error registering CDC_ACM - NULL attach "
            "callback\n", fname));
        goto Exit;
    }

    if (app_callback_h)
    {
        DBG_E(DHOST_CDC_ACM, ("ACM: Error registering CDC_ACM - application "
            "already registered\n"));
        goto Exit;
    }

    app_callback_h = acm_cb;
    rc = UWE_OK;

    DBG_V(DHOST_CDC_ACM, ("%s: Finished successfully\n", fname));

Exit:
    return rc;
}

/**
 * Function name:  uwh_acm_unregister
 * Description:    Un-registers an application from the ACM class driver.
 * Parameters:     None
 * Return value:   None
 * Scope:          Global
 **/
result_t uwh_acm_unregister(void)
{
    app_callback_h = NULL;
    return UWE_OK;
}

/**
 * Function name:  jacm_init
 * Description:    Optional ACM class driver initialization function.
 *                 The function initializes cdc_utils, which is required when
 *                 the CDC data transfers are called from interrupt context.
 *                 cdc_utils uses the safe-mode version of the data transfer
 *                 functions, which schedule a task that will do the actual
 *                 transfer.
 * Parameters:     None
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jacm_init(void)
{
    result_t rc = UWE_OK;

#ifdef CONFIG_JHOST_CDC_UTILS
    rc = cdc_utils_init();
#endif

    return rc;
}

/**
 * Function name:  jacm_uninit
 * Description:    Optional ACM class driver un-initialization function.
 *                 Un-initializes cdc_utils - see description of jacm_init()
 *                 for more information.
 * Parameters:     None
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jacm_uninit(void)
{
#ifdef CONFIG_JHOST_CDC_UTILS
    cdc_utils_uninit();
#endif

    return UWE_OK;
}

/**
 * Function name:  acm_uninit_request_priv
 * Description:    Frees a transfer request.   
 * Parameters:
 *     @priv: (IN) Pointer to the request to be freed.
 *
 * Return value:   None
 * Scope:          Local
 **/
static void acm_uninit_request_priv(acm_req_priv_t *priv)
{
    jfree(priv);
}

/**
 * Function name:  acm_init_request_priv
 * Description:    Allocates and initializes a new transfer request.   
 * Parameters:
 *     @dev_ctx: (IN) Pointer to an ACM class driver context.
 *     @type:    (IN) Request type.
 *     @app_ctx: (IN) Application context.
 *
 * Return value:   Pointer to the allocated request, or NULL if the allocation
 *                 failed.
 * Scope:          Local
 **/
static acm_req_priv_t *acm_init_request_priv(uwh_cdc_dev_h *dev_ctx,
    acm_req_type type, uwh_cdc_app_h app_ctx)
{
    acm_req_priv_t *priv = (acm_req_priv_t *)jmalloc(sizeof(acm_req_priv_t), 
        M_ZERO);
    if (priv)
    {
        priv->sc = (jcdc_acm_softc_t *)dev_ctx;
        priv->req_type = type;
        priv->app_ctx = app_ctx;
    }

    return priv;
}

/**
 * Function name:  cdc_ep0_xfer_cb
 * Description:    A completion callback for EP0 transfers.
 * Parameters:
 *     @xfer: (IN) Transfer handle.
 *     @priv: (IN) Pointer to a transfer request.
 *     @rc:   (IN) Transfer result.
 *
 * Return value:   None
 * Scope:          Local
 **/
static void cdc_ep0_xfer_cb(usbd_xfer_handle xfer, usbd_private_handle priv,
    result_t rc)
{
    acm_req_priv_t *xfer_priv = (acm_req_priv_t *)priv;

    xfer_priv->command_cb(xfer_priv->app_ctx, NULL, rc);

    /* Buffers for requests that are allocated by the application */
    if (xfer_priv->req_type != SET_LINE_CODING &&
        xfer_priv->req_type != GET_LINE_CODING &&
        xfer_priv->req_type != GET_COMM_FEATURE)
    {
        if (xfer->class_buffer->vaddr)
            jfree(xfer->class_buffer->vaddr);
    }

    /* Free previously allocated buffer */
    if (xfer->class_buffer)
        jfree(xfer->class_buffer);

    /* Uninit private handle */
    acm_uninit_request_priv(xfer_priv);
}

/**
 * Function name:  cdc_ep0_xfer
 * Description:    Handles transfers on EP0.   
 * Parameters:
 *     @priv:        (IN) Pointer to a transfer request.
 *     @bm_req_type: (IN) Request type.
 *     @b_req:       (IN) Request ID.
 *     @w_val:       (IN) Request-specific value (wValue).
 *     @w_len:       (IN) The amount of bytes to transfer if there is a Data
 *                        stage (wLength).
 *     @buffer:      (IN) Pointer to a data buffer for the request.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t cdc_ep0_xfer(acm_req_priv_t *priv, uint8_t bm_req_type, 
    uint8_t b_req, uint16_t w_val, uint16_t w_len, uint8_t *buffer)
{
    result_t rc = UWE_NOMEM;
    uint16_t w_idx;
    uint16_t flag = 0;
    usb_device_request_t req;
    usbd_xfer_handle xfer;
    mem_desc_h membuf_h = NULL;
    DECLARE_FNAME("cdc_ep0_xfer");

    w_idx = priv->sc->cdc_sc.c_iface->index;

    /* Build the request */
    req.bmRequestType = bm_req_type;
    req.bRequest = b_req;
    ua_htole16(req.wValue, w_val);
    ua_htole16(req.wIndex, w_idx);
    ua_htole16(req.wLength, w_len);

    /* Allocate transfer */
    xfer = usbd_alloc_xfer(priv->sc->cdc_sc.device);
    if (!xfer)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed allocating xfer\n", fname));
        goto Exit;
    }

    /* Assigning 0 is necessary since we check buffer in completion callback
     * and free it if != 0 */
    xfer->class_buffer = 0;

    /* Allocate class buffer  */
    membuf_h = (mem_desc_h)jmalloc(sizeof(mem_desc_t), M_ZERO);
    if (!membuf_h)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed allocating buffer\n", fname));
        goto Exit;
    }

    MEM_DESC_SET(membuf_h, buffer, 0, NULL);

    if (!priv->command_cb)
        flag |= USBD_SYNCHRONOUS;

    /* Set up a transfer */
    usbd_setup_default_xfer(xfer, priv->sc->cdc_sc.device, priv, 
        CDC_CONTROL_XFER_TIMEOUT, &req, membuf_h, w_len, flag,
        flag & USBD_SYNCHRONOUS ? NULL : cdc_ep0_xfer_cb);

    xfer->release = ((flag & USBD_SYNCHRONOUS) ? NULL : cb_release);

    /* Send the xfer */
    rc = usbd_transfer(xfer);
    if (rc && rc != UWE_INPROGRESS)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed transfer, status = %s\n", fname,
            uwe_str(rc)));
        goto Exit;
    }

    if (!(flag & USBD_SYNCHRONOUS))
        return UWE_OK;

Exit:
    if (xfer)
        usbd_free_xfer(xfer);
    if (membuf_h)
        jfree(membuf_h);
    return rc;
}

/**
 * Function name:  uwh_acm_set_comm_feature
 * Description:    Handles a Set Communication Feature request from the
 *                 application.
 * Parameters:
 *     @dev_ctx: (IN) ACM class driver context.
 *     @feature: (IN) Communication feature selector code.
 *     @state:   (IN) The communication feature settings to set.
 *     @cb:      (IN) Application completion callback.
 *     @app_ctx: (IN) Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_set_comm_feature(uwh_cdc_dev_h dev_ctx,
    uwh_acm_comm_fs_t feature, uwh_acm_comm_feature_setting_t state,
    cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx)
{ 
    result_t rc = UWE_OK;
    uint16_t *buffer = NULL;
    DECLARE_FNAME("uwh_acm_set_comm_feature");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    buffer = (uint16_t *)jmalloc(sizeof(uint16_t), M_ZERO);
    if (!buffer)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed allocating buffer\n", fname));
        return UWE_NOMEM;
    }
    *buffer = (feature == UWH_ACM_FS_ABSTRACT_STATE ? 
        state.abstract_state : state.country_code);

    rc = acm_send_request(dev_ctx, UT_WRITE_CLASS_INTERFACE,
        ACM_SET_COMM_FEATURE, feature, sizeof(uint16_t), (uint8_t *)buffer,
        SET_COMM_FEATURE, cb, app_ctx);

    if (rc || !cb)
        jfree((void *)buffer);

    return rc;
}

/**
 * Function name:  uwh_acm_get_comm_feature
 * Description:    Handles a Get Communication Feature request from the
 *                 application.
 * Parameters:
 *     @dev_ctx: (IN)  ACM class driver context.
 *     @feature: (IN)  Communication feature selector code.
 *     @state:   (OUT) Pointer to a union to be updated with the device's
 *                     current settings for the specified communication feature.
 *     @cb:      (IN)  Application completion callback.
 *     @app_ctx: (IN)  Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_get_comm_feature(uwh_cdc_dev_h dev_ctx,
    uwh_acm_comm_fs_t feature, uwh_acm_comm_feature_setting_t *state,
    cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx)
{
    DECLARE_FNAME("uwh_acm_get_comm_feature");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    return acm_send_request(dev_ctx, UT_READ_CLASS_INTERFACE, 
        ACM_GET_COMM_FEATURE, feature, sizeof(uint16_t), (uint8_t *)state,
        GET_COMM_FEATURE, cb, app_ctx);
}

/**
 * Function name:  uwh_acm_clear_comm_feature
 * Description:    Handles a Clear Communication Feature request from the
 *                 application.
 * Parameters:
 *     @dev_ctx: (IN) ACM class driver context.
 *     @feature: (IN) Communication feature selector code.
 *     @cb:      (IN) Application completion callback.
 *     @app_ctx: (IN) Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_clear_comm_feature(uwh_cdc_dev_h dev_ctx,
    uwh_acm_comm_fs_t feature, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx)
{
    DECLARE_FNAME("uwh_acm_clear_comm_feature");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    return acm_send_request(dev_ctx, UT_WRITE_CLASS_INTERFACE, 
        ACM_CLEAR_COMM_FEATURE, feature, 0, NULL, CLEAR_COMM_FEATURE,
        cb, app_ctx);

}

/**
 * Function name:  uwh_acm_get_line_coding
 * Description:    Handles a Get Line Coding request from the application.
 * Parameters:
 *     @dev_ctx:     (IN)  ACM class driver context.
 *     @line_coding: (OUT) Pointer to a line coding structure.
 *     @cb:          (IN)  Application completion callback.
 *     @app_ctx:     (IN)  Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_get_line_coding(uwh_cdc_dev_h dev_ctx, 
    uwh_acm_line_coding_t *line_coding, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx)
{
    DECLARE_FNAME("uwh_acm_get_line_coding");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    return acm_send_request(dev_ctx, UT_READ_CLASS_INTERFACE, 
        ACM_GET_LINE_CODING, 0, sizeof(uwh_acm_line_coding_t),
        (uint8_t *)line_coding, GET_LINE_CODING, cb, app_ctx);
}

/**
 * Function name:  uwh_acm_set_line_coding
 * Description:    Handles a Set Line Coding request from the application.
 * Parameters:
 *     @dev_ctx:     (IN) ACM class driver context.
 *     @line_coding: (IN) Pointer to a line coding structure.
 *     @cb:          (IN) Application completion callback.
 *     @app_ctx:     (IN) Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_set_line_coding(uwh_cdc_dev_h dev_ctx,
    uwh_acm_line_coding_t *line_coding, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx)
{
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_acm_set_line_coding");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));
	
    KASSERT(sc, ("%s: Invalid soft context\n", fname));

    if (sc->vendor_check_baudrate) 
    { 
        result_t rc; 
     
        rc = sc->vendor_check_baudrate(sc, line_coding->dte_rate);
        if (rc) 
            return rc; 
    }

    return acm_send_request(dev_ctx, UT_WRITE_CLASS_INTERFACE,
        ACM_SET_LINE_CODING, 0, sizeof(uwh_acm_line_coding_t),
        (void *)line_coding, SET_LINE_CODING, cb, app_ctx);
}

/**
 * Function name:  uwh_acm_set_control_line_state
 * Description:    Handles a Set Control Line State request from the
 *                 application.
 * Parameters:
 *     @dev_ctx:         (IN) ACM class driver context.
 *     @ctrl_sig_bitmap: (IN) A bitmap of the required state - see
 *                            ctrl_sig_bitmap for applicable flags.
 *     @cb:              (IN) Application completion callback.
 *     @app_ctx:         (IN) Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_set_control_line_state(uwh_cdc_dev_h dev_ctx,
    uint16_t ctrl_sig_bitmap, cdc_general_command_cb_t cb,
    uwh_cdc_app_h app_ctx)
{
    DECLARE_FNAME("uwh_acm_set_control_line_state");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    return acm_send_request(dev_ctx, UT_WRITE_CLASS_INTERFACE, 
        ACM_SET_CONTROL_LINE_STATE, ctrl_sig_bitmap, 0, NULL,
        SET_CONTROL_LINE_STATE, cb, app_ctx);
}

/**
 * Function name:  uwh_acm_send_break
 * Description:    Handles a Send Break Line State request from the application.
 * Parameters:
 *     @dev_ctx: (IN) ACM class driver context.
 *     @timeout: (IN) The break duration – i.e. the length of time, in
 *                    milliseconds, of the break signal.
 *                    If this field is set to UWH_ACM_WAIT_FOREVER (0x0000), the
 *                    device will send a break until another SEND_BREAK request
 *                    is received with a break duration (timeout) value of
 *                    UWH_ACM_RESUME_FROM_WAIT (0xFFFF).
 *     @cb:      (IN) Application completion callback.
 *     @app_ctx: (IN) Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_acm_send_break(uwh_cdc_dev_h dev_ctx, uint16_t timeout, 
    cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx)
{
    DECLARE_FNAME("uwh_acm_send_break");

    DBG_V(DHOST_CDC_ACM, ("%s: Entered\n", fname));

    return acm_send_request(dev_ctx, UT_WRITE_CLASS_INTERFACE, 
        ACM_SEND_BREAK, timeout, 0, NULL, SEND_BREAK, cb, app_ctx);
}

/**
 * Function name:  acm_get_feature
 * Description:    Get feature number from request type.
 * Parameters: 
 *     @type: (IN) Request type.
 *
 * Return value:   Defined feature number for the specified request type.
 * Scope:          Local
 **/
static uint8_t acm_get_feature(acm_req_type type)
{
    DECLARE_FNAME("acm_get_feature");

    switch (type) 
    {
    case SET_COMM_FEATURE:
    case GET_COMM_FEATURE:
    case CLEAR_COMM_FEATURE:
        return UWH_ACM_COMM_FEATURE_SUPPORT;
    case SET_LINE_CODING:
    case GET_LINE_CODING:
    case SET_CONTROL_LINE_STATE:
        return UWH_ACM_LINE_CODING_SUPPORT;
    case SEND_BREAK:
        return UWH_ACM_SEND_BREAK_SUPPORT;
    default:
        DBG_E(DHOST_CDC_ACM, ("%s: Unknown feature code\n", fname));
        return UWE_OK;
    }
}

/**
 * Function name:  acm_send_request
 * Description:    Handles ACM-specific transfers on EP0.
 * Parameters: 
 *     @dev_ctx:     (IN) ACM class driver context.
 *     @bm_req_type: (IN) Request type (as defined in the CDC spec)
 *     @b_req:       (IN) Request ID.
 *     @w_val:       (IN) value -  depends on the transfer. 
 *     @w_len:       (IN) The amount of bytes to transfer (wLength).
 *     @buffer:      (IN) Pointer to a data buffer for the transfer.
 *     @type:        (IN) Request type - see the acm_req_type enumeration.
 *     @cb:          (IN) Transfer completion callback.
 *     @app_ctx:     (IN) Application context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t acm_send_request(uwh_cdc_dev_h dev_ctx, uint8_t bm_req_type,
    uint8_t b_req, uint16_t w_val, uint16_t w_len, uint8_t *buffer,
    acm_req_type type, cdc_general_command_cb_t cb, uwh_cdc_app_h app_ctx)
{ 
    result_t rc = UWE_OK;
    acm_req_priv_t *priv = NULL;
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)dev_ctx;
    DECLARE_FNAME("acm_send_request");

    if (!(sc->capabilities & acm_get_feature(type)))
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Feature is not supported\n", fname));
        rc = UWE_NOTSUP;
        goto Exit;
    }

    if (sc->cdc_sc.state == CDC_DEV_SUSPENDED)
    {
        DBG_W(DHOST_CDC_ACM, ("%s: Device is suspended\n", fname));
        rc = UWE_SUSPENDED;
        goto Exit;
    }

    priv = acm_init_request_priv(dev_ctx, type, app_ctx);
    if (!priv)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Failed allocating private handle\n",
            fname));
        rc = UWE_NOMEM; 
        goto Exit;
    }

    priv->command_cb = (cdc_general_command_cb_t)cb;

    rc = cdc_ep0_xfer(priv, bm_req_type, b_req, w_val, w_len, buffer);

Exit:
    if (rc || !cb)
    {
        if (priv)   
            acm_uninit_request_priv(priv);
    }
    return rc;
}

/**
 * Function name:  is_acm_func_desc
 * Description:    Checks if a given descriptor is a functional descriptor.
 * Parameters: 
 *     @desc: (IN) Pointer to a USB descriptor structure.
 *     @arg : (IN) Softc of the device
 *
 * Return value:   1 if the given descriptor is a functional descriptor;
 *                 0 otherwise.
 * Scope:          Local
 **/
static bool_t is_acm_func_desc(usb_descriptor_t *desc, void *arg)
{
    if (desc->bDescriptorType == UDESC_CS_INTERFACE && 
        desc->bDescriptorSubtype == ACM_FUNC_DESC_SUBTYPE)
    {
        return 1;
    }

    return 0;
}

/**
 * Function name:  is_acm_comm_iface_desc
 * Description:    Checks if a given descriptor is a Communication Interface
 *                 descriptor.
 * Parameters: 
 *     @desc: (IN) Pointer to a USB descriptor structure.
 *     @arg : (IN) Softc of the device
 *
 * Return value:   1 if the given descriptor is a Communication Interface
 *                 descriptor; 0 otherwise.
 * Scope:          Local
 **/
static bool_t is_acm_comm_iface_desc(usb_descriptor_t *desc, void *arg)
{
    usb_interface_descriptor_t *iface_d = NULL;

    if (desc->bDescriptorType != UDESC_INTERFACE)
        goto Exit;

    iface_d = (usb_interface_descriptor_t *)desc;

    /* Compare its class code types */
    if ((iface_d->bInterfaceClass == CDC_COMM_IFACE_CLASS_CODE) && 
        (iface_d->bInterfaceSubClass == ACM_IFACE_SUBCLASS_CODE))
        return 1;
Exit:
    return 0;
}

/**
 * Function name:  is_acm_data_iface_desc
 * Description:    Checks if a given descriptor is a Data Interface descriptor.
 * Parameters: 
 *     @desc: (IN) Pointer to a USB descriptor structure.
 *     @arg : (IN) Softc of the device
 *
 * Return value:   1 if the given descriptor is a Data Interface descriptor;
 *                 0 otherwise.
 * Scope:          Local
 **/
static bool_t is_acm_data_iface_desc(usb_descriptor_t *desc, void *arg)
{
    usb_interface_descriptor_t *iface_d = NULL;
    jcdc_acm_softc_t *sc = (jcdc_acm_softc_t *)arg;

    if (desc->bDescriptorType != UDESC_INTERFACE)
        goto Exit;

    iface_d = (usb_interface_descriptor_t *)desc;

    /* Compare its class code types */
    if (sc->quirks & QUIRK_BAD_DATA_IFACE_SUB_CLASS &&
        (iface_d->bInterfaceClass == CDC_DATA_IFACE_CLASS_CODE))
    {
        return 1;
    }

    if ((iface_d->bInterfaceClass == CDC_DATA_IFACE_CLASS_CODE) && 
        (iface_d->bInterfaceSubClass == CDC_DATA_IFACE_SUBCLASS_CODE))
    {
        return 1;
    }

Exit:
    return 0;
}

/* Register the ACM class driver with the USB Core */
DRIVER_USB_DECLARE_CUSTOM_INIT(jcdc_acm, jacm_init, jacm_uninit)

