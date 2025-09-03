/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */

#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdevs.h>
#include <dev/usb/usbdi_util.h>

/* Driver methods - driver registration with the core */
static umatch_t jauto_install_probe(jdevice_t device);
static result_t jauto_install_attach(jdevice_t self);
static result_t jauto_install_detach(jdevice_t self);
static result_t jauto_install_suspend(jdevice_t self);
static result_t jauto_install_resume(jdevice_t self);
static result_t jauto_install_ioctl(jdevice_t self, drv_ioctl_t ioctl,
    void *arg);

/* device reconf functions */
static result_t reconf_dev_scsi_cmd(jdevice_t self, uint8_t *cmd);

typedef enum {
    JAUTO_INSTALL_NOT_ATTACHED,
    JAUTO_INSTALL_ATTACHED,             /* Device is attached */
} jauto_install_status_t;

typedef struct jauto_install_softc {
    jdevice_t sc_dev;                     /* base device */
    usbd_interface_handle iface;           /* CORE interface handle */
    usbd_device_handle dev;                /* CORE device handle */
    jauto_install_status_t status;
} jauto_install_softc_t;

typedef struct {
    uint16_t vendor_id;
    uint16_t product_id;
    result_t (*probe_reconf_func)(jdevice_t dev);
    result_t (*attach_reconf_func)(jdevice_t dev);
} jauto_install_dev_t;

#define SCSI_CMD_SIZE 31
static uint8_t huawei_conf_scsi_cmd[SCSI_CMD_SIZE] =
{   0x55, 0x53 ,0x42, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x11, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static uint8_t zte_conf_scsi_cmd[SCSI_CMD_SIZE] = 
{   0x55, 0x53 ,0x42, 0x43, 0x40, 0xB5, 0xBE, 0x83, 0x00, 0x00, 0x00, 0x00,
    0x80, 0x00, 0x06, 0x85, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static uint8_t quanta_conf_scsi_cmd[SCSI_CMD_SIZE] = 
{   0x55, 0x53 ,0x42, 0x43, 0x78, 0x2B, 0x30, 0x83, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x06, 0x1B, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static result_t huawei_photon_EC152_reconf(jdevice_t dev)
{
    DBG_I(DHOST_AUTO_INSTALL_GLOBAL, ("huawei_photon_EC152_reconf: entered\n"));

    return reconf_dev_scsi_cmd(dev, huawei_conf_scsi_cmd);
}

static result_t huawei_photon_EC156_reconf(jdevice_t dev)
{
    DBG_I(DHOST_AUTO_INSTALL_GLOBAL, ("huawei_photon_EC156_reconf: entered\n"));

    return reconf_dev_scsi_cmd(dev, huawei_conf_scsi_cmd);
}

static result_t qualcomminc_zte_reconf(jdevice_t dev)
{
    DBG_I(DHOST_AUTO_INSTALL_GLOBAL, ("qualcomminc_zte_reconf: entered\n"));

    return reconf_dev_scsi_cmd(dev, zte_conf_scsi_cmd);
}

static result_t quanta_modem_reconf(jdevice_t dev)
{
    DBG_I(DHOST_AUTO_INSTALL_GLOBAL, ("quanta_modem_reconf: entered\n"));

    return reconf_dev_scsi_cmd(dev, quanta_conf_scsi_cmd);
}

static const jauto_install_dev_t auto_install_dev_arr[] =
{
    { USB_VENDOR_HUAWEI, USB_PRODUCT_HUAWEI_PHOTON_EC152, NULL,
        huawei_photon_EC152_reconf },
    { USB_VENDOR_HUAWEI, USB_PRODUCT_HUAWEI_PHOTON_EC156, NULL,
        huawei_photon_EC156_reconf },
    { USB_VENDOR_QUALCOMMINC, USB_PRODUCT_QUALCOMMINC_ZTE_CDMA, NULL,
        quanta_modem_reconf},
    { USB_VENDOR_QUALCOMMINC, USB_PRODUCT_QUALCOMMINC_ZTE_WCDMA, NULL,
        qualcomminc_zte_reconf},
    { 0, 0, NULL } /* LAST */
};


/**
 * Function name:  jauto_install_probe
 * Description:    Check if jauto_install driver can handle the device. Called
 *                 prior to jauto_install_attach callback.
 * Parameters:
 *     @self:      (IN) Device handle
 *
 * Return value:   Matching level. UMATCH_NONE for no matching or error,
 *                 otherwise UMATCH_GENERIC (or one of UMATCH_* values as
 *                 defined in usbdi.h
 * Scope:          Local
 **/
static umatch_t jauto_install_probe(jdevice_t self)
{
    usb_device_descriptor_t *dev_d;
    uint16_t vendor_id, product_id, i;
    struct usb_attach_arg *uaa;
    DECLARE_FNAME("jauto_install_probe");

    DBG_I(DHOST_AUTO_INSTALL_GLOBAL, ("%s: Entered\n", fname));

    uaa = (struct usb_attach_arg *)j_device_get_ivars(self);
    /* Get device descriptor */
    dev_d = usbd_get_device_descriptor(uaa->device);
    if (!dev_d)
    {
        DBG_E(DHOST_AUTO_INSTALL_GLOBAL, ("%s: NULL device descriptor\n",
            fname));
        return UMATCH_NONE;
    }

    /* Get device vendor & product */
    vendor_id = ua_get_le16(dev_d->idVendor);
    product_id = ua_get_le16(dev_d->idProduct);
    DBG_X(DHOST_AUTO_INSTALL_GLOBAL, ("%s: trying to match vid[0x%04x] "
        "pid[0x%04x]\n", fname, vendor_id, product_id));

    /* Try to match the device's VID/PID with one of the devices in
     * auto_install_dev_arr */
    for (i = 0; auto_install_dev_arr[i].vendor_id; i++)
    {
        if (auto_install_dev_arr[i].vendor_id == vendor_id && 
            auto_install_dev_arr[i].product_id == product_id)
        {
            DBG_I(DHOST_AUTO_INSTALL_GLOBAL, ("%s: Matched device [0x%04x]:"
                "[0x%04x]\n", fname, vendor_id, product_id));

            if (!auto_install_dev_arr[i].probe_reconf_func)
            {
                DBG_X(DHOST_AUTO_INSTALL_GLOBAL, ("%s: No probe reconf "
                    "function\n", fname));
                return UMATCH_VENDOR_PRODUCT;
            }

            if (auto_install_dev_arr[i].probe_reconf_func(self) == UWE_OK)
                return UMATCH_VENDOR_PRODUCT;
        }
    }
    return UMATCH_NONE;
}

/**
 * Function name:  jauto_install_attach
 * Description:    Attaching the device
 * Parameters:
 *     @self:      (IN) Device handle
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          Local
 **/
static result_t jauto_install_attach(jdevice_t self)
{
    result_t                    rc;
    int_t                       i;
    struct usb_attach_arg       *uaa;
    DECLARE_FNAME("jauto_install_attach");

    DBG_V(DHOST_AUTO_INSTALL_GLOBAL,("%s: Entered\n", fname));

    uaa = (struct usb_attach_arg *)j_device_get_ivars(self);
    /* Set config */
    rc = usbd_set_config_index(uaa->device, 0, 1);
    if (rc)
    {
        DBG_E(DHOST_AUTO_INSTALL_GLOBAL, ("%s: Set config failed (%s)\n", fname,
            uwe_str(rc)));
        return rc;
    }

    /* Set config above updates the ifaces struct */
    uaa->nifaces = uaa->device->cdesc->bNumInterface;

    DBG_X(DHOST_AUTO_INSTALL_GLOBAL, ("%s: Device with %d interfaces\n", fname,
        uaa->nifaces));

    if (!uaa->device->ifaces)
    {
        DBG_E(DHOST_AUTO_INSTALL_GLOBAL, ("%s: Invalid ifaces info\n", fname));
        return UWE_INVAL;
    }

    for (i = 0; 
        auto_install_dev_arr[i].vendor_id &&
        (uaa->vendor != auto_install_dev_arr[i].vendor_id || 
        uaa->product != auto_install_dev_arr[i].product_id);
        i++)
        ;

    if (!auto_install_dev_arr[i].attach_reconf_func)
    {
        KASSERT0(auto_install_dev_arr[i].probe_reconf_func);
        return UWE_OK;
    }

    return auto_install_dev_arr[i].attach_reconf_func(self);
}

/**
 * Function name:  reconf_dev_scsi_cmd
 * Description:    Attaching the device
 * Parameters:
 *     @self:      (IN) Device handle
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          Local
 **/
static result_t reconf_dev_scsi_cmd(jdevice_t self, uint8_t *cmd)
{
    result_t                    rc;
    usbd_interface_handle       iface_h;
    usb_endpoint_descriptor_t   *ep_desc;
    uint8_t                     ep_addr = 0;
    usbd_pipe_handle            bulk_pipe_out;
    usbd_xfer_handle            xfer_h;
    int_t                       i;
    mem_desc_t                  mem_desc;
    struct usb_attach_arg *uaa =
        (struct usb_attach_arg *)j_device_get_ivars(self);
    DECLARE_FNAME("reconf_dev_scsi_cmd");

    DBG_V(DHOST_AUTO_INSTALL_GLOBAL,("%s: Entered\n", fname));

    /* Get inteface handle of first interface */
    iface_h = &uaa->device->ifaces[0];

    /* Get the bulk out endpoint descriptor */
    for (i = 0; i < iface_h->idesc->bNumEndpoints; i++)
    {
        ep_desc = usbd_find_edesc(uaa->device->cdesc, 0, 0, i);
        if (!ep_desc)
        {
            DBG_E(DHOST_AUTO_INSTALL_GLOBAL,("%s: Can't get endpoint desc\n",
                fname));
            return UWE_INVAL;
        }

        /* Check the endpoint attributes */
        if ((UE_GET_XFERTYPE(ep_desc->bmAttributes) == UE_BULK) &&
            (UE_GET_DIR(ep_desc->bEndpointAddress) == UE_DIR_OUT))
        {
            ep_addr = ep_desc->bEndpointAddress;
            break;
        }
    }

    if (!ep_addr)
    {
        DBG_E(DHOST_AUTO_INSTALL_GLOBAL,("%s: No BULK OUT endpoint found\n",
            fname));
        return UWE_INVAL;
    }

    /* Open the pipe for transfer */
    rc = usbd_open_pipe(iface_h, ep_addr, USBD_EXCLUSIVE_USE, &bulk_pipe_out);
    if (rc)
    {
        DBG_E(DHOST_AUTO_INSTALL_GLOBAL, ("%s: Cannot open BULK OUT pipe\n",
            fname));
        return rc;
    }

    /* Allocate transfer */
    xfer_h = usbd_alloc_xfer(uaa->device);
    if (!xfer_h)
    {
        DBG_E(DHOST_AUTO_INSTALL_GLOBAL, ("%s: No resources for transfer\n",
            fname));
        rc = UWE_NOMEM;
        goto Exit;
    }

    MEM_DESC_SET(&mem_desc, cmd, 0, NULL);

    /* Setup the transfer */
    usbd_setup_xfer(xfer_h, bulk_pipe_out, NULL, &mem_desc,
        SCSI_CMD_SIZE, USBD_SYNCHRONOUS, USBD_DEFAULT_TIMEOUT, NULL);

    /* Transfer the command */
    rc = usbd_transfer(xfer_h);
    if (rc)
    {
        DBG_E(DHOST_AUTO_INSTALL_GLOBAL,("%s: Transfer failed\n", fname));
        goto Exit;
    }

    DBG_V(DHOST_AUTO_INSTALL_GLOBAL,("%s: Transfer succeeded\n", fname));
Exit:
    usbd_close_pipe(bulk_pipe_out);

    if (xfer_h)
        usbd_free_xfer(xfer_h);
    return rc;
}

/**
 * Function name:  jauto_install_detach
 * Description:    Performs clean up upon device disconnect
 * Parameters:
 *     @self:      (IN) Device handle
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          Local
 **/
static result_t jauto_install_detach(jdevice_t self)
{
    return UWE_OK;
}

/**
 * Function name:  jauto_install_suspend
 * Description:    Handles SUSPEND power change. Stops jauto_install operation
 * Parameters:
 *     @self:      (IN) Device handle
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          Local
 **/
static result_t jauto_install_suspend(jdevice_t self)
{
    return UWE_OK;
}

/**
 * Function name:  jauto_install_resume
 * Description:    Handles RESUME power change. Resume jauto_install operation
 * Parameters:
 *     @self:      (IN) Device handle
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          Local
 **/
static result_t jauto_install_resume(jdevice_t self)
{
    return UWE_OK;
}

/**
 * Function name:  jauto_install_ioctl
 * Description:    Handles driver specific IOCTL
 * Parameters:
 *     @self:      (IN) Device handle
 *     @ioctl:     (IN) IO control code
 *     @arg:       (IN/OUT) Specific data structure for ioctl
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          Local
 **/
static result_t jauto_install_ioctl(jdevice_t self, drv_ioctl_t ioctl,
    void *arg)
{
    DBG_E(DHOST_AUTO_INSTALL_GLOBAL, ("jauto_install_ioctl: Unsupported IOCTL "
        "%x\n", ioctl));
    return UWE_INVAL;
}

/* Register the driver with the core:
 * Defines jauto_install_init function, and initializes driver_method structure.
 */
DRIVER_USB_DECLARE(jauto_install)
