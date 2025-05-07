/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

/***************************************
 * CDC QMI Class Driver implementation *
 ***************************************/

#include "jcdc_qmi.h"
#include "jcdc_general.h"
#include <uw_host_cdc_qmi.h>

/*---------------------------------------------------------------------------*/

typedef enum {
    LINK_ATTACH_NONE,
    LINK_ATTACH_STARTED,
    LINK_ATTACH_DONE
} attach_state_t;

#define QMI_MAX_NOTIF_SIZE      16

/* QMI Class Driver Context; includes general CDC context. */
typedef struct jcdc_qmi_softc {
    jcdc_dev_softc_t            cdc_sc;
    /* QMI-specific contents */
    __VOLATILE__ attach_state_t link_state;
    qmi_link_t                 *ql;
    qmi_transport_t             tr;
    jdma_handle                 rx_buf;
    uint8_t                     rx_tasks;
    uint8_t                     notif_buf[QMI_MAX_NOTIF_SIZE];
    mem_desc_t                  notif_membuf;
    bool_t                      dying;
    uint32_t                    uq_flags;
} jcdc_qmi_softc_t;

/* QMI Class Specific Functions */
static result_t uwh_qmi_enable(uwh_cdc_dev_h dev_ctx);
static result_t uwh_qmi_disable(uwh_cdc_dev_h dev_ctx);
static result_t uwh_qmi_resume(uwh_cdc_dev_h dev_ctx);
static result_t uwh_qmi_suspend(uwh_cdc_dev_h dev_ctx);
static result_t uwh_qmi_get_link(uwh_cdc_dev_h dev_ctx, qmi_link_t **ql);

/* USB Core Required (and optional) Functions */
static umatch_t jcdc_qmi_probe(jdevice_t dev);
static result_t jcdc_qmi_attach(jdevice_t dev);
static result_t jcdc_qmi_detach(jdevice_t dev);
static result_t jcdc_qmi_ioctl(jdevice_t dev, drv_ioctl_t ioctl, void *arg);
static result_t jcdc_qmi_suspend(jdevice_t dev);
static result_t jcdc_qmi_resume(jdevice_t dev);
static result_t jqmi_init(void);
static result_t jqmi_uninit(void);

/* Application Registration Functions */
result_t uwh_qmi_register(uwh_qmi_app_callbacks_t *qmi_cb);
result_t uwh_qmi_unregister(void);

/* QMI Internal Functions */
static void qmi_interrupt_handler(usbd_xfer_handle xfer,
    usbd_private_handle priv, result_t status);
static qmi_match_id_t qmi_vid_pid_match(struct usb_attach_arg *uaa);
static result_t send_encapsulated(void *tr_priv, mem_desc_h buffer,
    uint16_t length, qmi_send_cb_t cb, void *cb_priv);
static void send_encap_cb(void *cb, void *cb_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status);
static result_t get_encapsulated(jcdc_qmi_softc_t *sc);
static void get_encap_cb(uwh_cdc_app_h app_ctx, void *cb_priv,
    mem_desc_h buffer, uint32_t act_len, result_t status);
static void qmi_device_reset(jdevice_t dev);
static result_t qmi_device_link_iface(jcdc_qmi_softc_t *sc);

/* Application Callbacks Structure */
static uwh_qmi_app_callbacks_t *app_cbs = NULL;

/* Supported QMI Operations */
static uwh_qmi_ops_t qmi_ops = {
    /* Common power management operations */
    uwh_qmi_enable,
    uwh_qmi_disable,
    uwh_qmi_resume,
    uwh_qmi_suspend,

    /* Common data transfer operations */
    cdc_data_send,
    cdc_data_send_safe,
    cdc_data_get,
    cdc_data_get_safe,

    /* CDC QMI accessor */
    uwh_qmi_get_link
};

/*---------------------------------------------------------------------------*/
/* QMI Class Specific Implementation */
/*---------------------------------------------------------------------------*/
/**
 * Function name:  uwh_qmi_enable
 * Description:    Enables an attached QMI device.
 * Parameters:
 *     @dev_ctx:  (IN) QMI class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t uwh_qmi_enable(uwh_cdc_dev_h dev_ctx)
{
    result_t rc;
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_qmi_enable");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid QMI device context\n", fname));
        return UWE_INVAL;
    }

    if (sc->cdc_sc.state == CDC_DEV_ENABLED)
        return UWE_OK;

    /* Open the interrupt pipe */
    MEM_DESC_SET(&sc->notif_membuf, sc->notif_buf, 0, NULL);
    rc = usbd_open_pipe_intr(sc->cdc_sc.d_iface, sc->cdc_sc.intr_ep,
        USBD_SHORT_XFER_OK, &sc->cdc_sc.intr_pipe_in, sc, &sc->notif_membuf,
        QMI_MAX_NOTIF_SIZE, qmi_interrupt_handler, USBD_DEFAULT_INTERVAL);
    if (rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Unable to open interrupt pipe %s\n",
            fname, uwe_str(rc)));
        return rc;
    }

    /* Open data pipes */
    rc = cdc_open_data_pipes(dev_ctx);
    if (rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: failed to open data pipes\n", fname));
        goto Exit;
    }

    /* Initiate QMI link attach */
    rc = qmi_device_link_iface(sc);
    if (rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: failed to link qmi device\n", fname));
        goto Exit;
    }

    sc->cdc_sc.state = CDC_DEV_ENABLED;
    DBG_V(DHOST_CDC_QMI, ("%s: QMI device [%p] is enabled\n", fname, sc));
    return rc;

Exit:
    /* In case of failure clean up and call detach (device isn't operational) */
    if (sc->cdc_sc.intr_pipe_in)
    {
        usbd_abort_pipe(sc->cdc_sc.intr_pipe_in);
        usbd_close_pipe(sc->cdc_sc.intr_pipe_in);
        sc->cdc_sc.intr_pipe_in = NULL;
    }
    cdc_close_data_pipes(dev_ctx);
    jcdc_qmi_detach((jdevice_t)&sc->cdc_sc);
    return rc;
}

/**
 * Function name:  uwh_qmi_disable
 * Description:    Disables an attached QMI device.
 * Parameters:
 *     @dev_ctx:  (IN) QMI class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t uwh_qmi_disable(uwh_cdc_dev_h dev_ctx)
{
    result_t rc = UWE_OK;
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_qmi_disable");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid QMI device context\n", fname));
        goto Exit;
    }

    if (sc->cdc_sc.state < CDC_DEV_ENABLED) /* QMI device not enabled */
        goto Exit;

    /* Close data pipes */
    cdc_close_data_pipes(dev_ctx);

    /* Close interrupt pipe */
    if (sc->cdc_sc.intr_pipe_in)
    {
        usbd_abort_pipe(sc->cdc_sc.intr_pipe_in);
        usbd_close_pipe(sc->cdc_sc.intr_pipe_in);
        sc->cdc_sc.intr_pipe_in = NULL;
    }

    sc->cdc_sc.state = CDC_DEV_ATTACHED;
    DBG_V(DHOST_CDC_QMI, ("%s: QMI device [%p] disabled\n", fname, sc));

Exit:
    return rc;
}

/**
 * Function name:  uwh_qmi_resume
 * Description:    Resumes normal operation of a suspended QMI device.
 * Parameters:
 *     @dev_ctx:  (IN) QMI class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t uwh_qmi_resume(uwh_cdc_dev_h dev_ctx)
{
    result_t rc = UWE_NOTSUP;
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_qmi_resume");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    CORE_SAFE_ENTER;

    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid QMI device context\n", fname));
        goto Exit;
    }

    rc = j_device_ioctl(j_device_get_parent(sc->cdc_sc.dev),
        DRV_IOCTL_PWR_CHILD_RESUME, (void *)sc->cdc_sc.dev);
    if (rc)
        goto Exit;

    /* Resume the qmi part */
    rc = jcdc_qmi_resume(sc->cdc_sc.dev);
    if (rc)
    {
        /* Put the device back in suspend if we failed to resume it */
        j_device_ioctl(j_device_get_parent(sc->cdc_sc.dev),
            DRV_IOCTL_PWR_CHILD_SUSPEND, (void *)sc->cdc_sc.dev);
    }

Exit:
    CORE_SAFE_LEAVE;

    return rc;
}

/**
 * Function name:  uwh_qmi_suspend
 * Description:    Suspends normal operation of an QMI device.
 * Parameters:
 *     @dev_ctx:  (IN) QMI class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t uwh_qmi_suspend(uwh_cdc_dev_h dev_ctx)
{
    result_t rc = UWE_NOTSUP;
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_qmi_suspend");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    CORE_SAFE_ENTER;

    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid QMI device context\n", fname));
        goto Exit;
    }

    /* Suspend the qmi part */
    rc = jcdc_qmi_suspend(sc->cdc_sc.dev);
    if (rc)
    {
        DBG_E(DHOST_CDC_ACM, ("%s: Error suspending qmi device\n", fname));
        goto Exit;
    }

    /* Notify parent that we are inactive and want to suspend */
    rc = j_device_ioctl(j_device_get_parent(sc->cdc_sc.dev),
        DRV_IOCTL_PWR_CHILD_SUSPEND, (void *)sc->cdc_sc.dev);

Exit:
    CORE_SAFE_LEAVE;

    return rc;
}

/**
 * Function name:  uwh_qmi_get_link
 * Description:    Returns a pointer to the qmi link handle.
 * Parameters:
 *     @dev_ctx:  (IN) QMI class driver context.
 *     @ql:       (OUT) QMI link handle address.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t uwh_qmi_get_link(uwh_cdc_dev_h dev_ctx, qmi_link_t **ql)
{
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)dev_ctx;
    DECLARE_FNAME("uwh_qmi_get_link");

    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid QMI device context\n", fname));
        return UWE_INVAL;
    }

    *ql = sc->ql;
    return UWE_OK;
}

/*---------------------------------------------------------------------------*/
/* USB Core required functions */
/*---------------------------------------------------------------------------*/

/**
 * Function name:  jcdc_qmi_probe
 * Description:    Checks the device's compatibility level with the driver.
 * Parameters:
 *     @dev:      (IN) Device handle.
 *
 * Return value:   UMATCH_VENDOR_PRODUCT_CONF_IFACE if the required interface
 *                 was found, otherwise UMATCH_NONE
 * Scope:          Local
 **/
static umatch_t jcdc_qmi_probe(jdevice_t dev)
{
    umatch_t              rc = UMATCH_NONE;
    qmi_match_id_t        imatch;
    struct usb_attach_arg  *uaa =
        (struct usb_attach_arg *)j_device_get_ivars(dev);
    DECLARE_FNAME("jcdc_qmi_probe");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    if (!uaa->device)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid attach argument\n", fname));
        goto Exit;
    }

    /* Probe at device level - device is not configured */
    if (!uaa->iad && !uaa->iface)
    {
        DBG_X(DHOST_CDC_QMI, ("%s: Device level probe\n", fname));

        imatch = qmi_vid_pid_match(uaa);

        if (imatch == QMI_MATCH_VENDOR_MOBILE)
            qmi_device_reset(dev);

        goto Exit;
    }

    /* Probe at interface level */
    if (!uaa->iad)
    {
        DBG_V(DHOST_CDC_QMI, ("%s: Interface (%d) level probe\n", fname,
            uaa->ifaceno));

        /* only the relevant interface should be matched */
        if (uaa->ifaceno != QMI_INTERFACE_NUM)
            goto Exit;

        imatch = qmi_vid_pid_match(uaa);

        if (imatch == QMI_MATCH_VENDOR_MOBILE_CONF)
            rc = UMATCH_VENDOR_PRODUCT_CONF_IFACE;

        goto Exit;
    }

    /* Probe at IAD level - should not get here */
    DBG_W(DHOST_CDC_QMI, ("%s: unexpected IAD level probe\n", fname));

Exit:
    /* Fail if no application has registered */
    if ((rc != UMATCH_NONE) && (!app_cbs))
    {
        DBG_E(DHOST_CDC_QMI, ("%s: No application has registered with this "
            "driver\n", fname));
        /* If no application has registered, don't service this device */
        rc = UMATCH_NONE;
    }

    DBG_V(DHOST_CDC_QMI, ("%s: Finished, return %s\n", fname, rc ? "match" :
        "no match"));

    return rc;
}

/**
 * Function name:  jcdc_qmi_attach
 * Description:    QMI device attach driver method callback.
 * Parameters:
 *     @dev:      (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_qmi_attach(jdevice_t dev)
{
    result_t rc = UWE_NXIO;
    uint8_t i;
    jcdc_qmi_softc_t *sc;
    struct usb_attach_arg *uaa =
        (struct usb_attach_arg *)j_device_get_ivars(dev);
    usb_config_descriptor_t *conf_d;
    usb_endpoint_descriptor_t *ep_d;
    DECLARE_FNAME("jcdc_qmi_attach");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    if (!dev)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid dev\n", fname));
        return UWE_INVAL;
    }

    sc = (jcdc_qmi_softc_t *)j_device_get_softc(dev);
    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid ctx\n", fname));
        return UWE_INVAL;
    }

    rc = jdma_alloc(QMUX_MESSAGE_MAX, 0, NULL, NULL, 0, &sc->rx_buf);
    if (rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: failed to allocate rx_buf handle\n", fname));
        return rc;
    }

    DBG_X(DHOST_CDC_QMI, ("%s: Attaching interface %d\n", fname,
        uaa->iface->index));

    /* Build the softc structure */
    sc->cdc_sc.dev = dev;
    sc->cdc_sc.device = uaa->device;
    sc->cdc_sc.d_iface = uaa->iface;
    sc->cdc_sc.c_iface = uaa->iface;
    sc->cdc_sc.d_iface_def = sc->cdc_sc.d_iface_alt =
        uaa->iface->idesc->bAlternateSetting;
    sc->cdc_sc.drv_type = JCDC_QMI;
    sc->cdc_sc.state = CDC_DEV_DISCONNECTED;
    sc->uq_flags = usbd_get_quirks(uaa->device)->uq_flags;

    /* Interface level attach (device is configured) */
    conf_d = uaa->device->cdesc;
    if (!conf_d)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Failed to retrieve configuration "
            "descriptor\n", fname));
        goto Exit;
    }

    /* Check interrupt EP */
    ep_d = usbd_interface2endpoint_descriptor(sc->cdc_sc.d_iface, 0);
    if (!ep_d || UE_GET_XFERTYPE(ep_d->bmAttributes) != UE_INTERRUPT)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid EP in the Communication "
            "Interface\n", fname));
        goto Exit;
    }

    sc->cdc_sc.intr_ep = ep_d->bEndpointAddress;
    sc->cdc_sc.intr_mps = ua_get_le16(&ep_d->wMaxPacketSize) &
        UE_SIZE_VALID;

    /* Fill in the BULK EPs addresses*/
    for (i = 1; i < sc->cdc_sc.d_iface->idesc->bNumEndpoints; i++)
    {
        ep_d = usbd_find_edesc(conf_d, sc->cdc_sc.d_iface->index,
            sc->cdc_sc.d_iface_alt, i);
        if (!ep_d || UE_GET_XFERTYPE(ep_d->bmAttributes) != UE_BULK)
        {
            DBG_E(DHOST_CDC_QMI, ("%s: Invalid EP in the Data Interface\n",
                fname));
            goto Exit;
        }

        if (UE_GET_DIR(ep_d->bEndpointAddress) == UE_DIR_IN)
            sc->cdc_sc.bulk_ep_in = ep_d->bEndpointAddress;
        else
            sc->cdc_sc.bulk_ep_out = ep_d->bEndpointAddress;
    }

    /* Check that we got all ifaces & EPs */
    if (!IS_CDC_SC_FULL(sc->cdc_sc))
    {
        DBG_W(DHOST_CDC_QMI, ("%s: didn't get all the necessary info\n",
            fname));
        goto Exit;
    }

    /* Change device state */
    sc->cdc_sc.state = CDC_DEV_ATTACHED;

    /* report new device to the application (get app context) */

    rc = app_cbs->attach(&sc->cdc_sc, &qmi_ops, &sc->cdc_sc.app_ctx);

    DBG_IF(rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Failed to attach to application (%d)\n",
            fname, rc));
    }

Exit:
    if (rc)
    {
        sc->cdc_sc.state = CDC_DEV_DISCONNECTED;
        if (sc->rx_buf)
            jdma_free(sc->rx_buf);
    }

    DBG_V(DHOST_CDC_QMI, ("%s: QMI device [%p] is %sattached [app_ctx=%p]\n",
        fname, sc, sc->cdc_sc.state == CDC_DEV_ATTACHED ? "" : "NOT ",
        sc->cdc_sc.app_ctx));

    return rc;
}

/**
 * Function name:  jcdc_qmi_detach
 * Description:    QMI device detach driver method callback.
 * Parameters:
 *     @dev:      (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_qmi_detach(jdevice_t dev)
{
    jcdc_qmi_softc_t *sc;
    DECLARE_FNAME("jcdc_qmi_detach");

    DBG_V(DHOST_CDC_QMI, ("%s: Detaching QMI device %p\n", fname, dev));
    if (!dev)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid dev\n", fname));
        return UWE_INVAL;
    }

    sc = (jcdc_qmi_softc_t *)j_device_get_softc(dev);
    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid ctx\n", fname));
        return UWE_INVAL;
    }

    if (sc->cdc_sc.state == CDC_DEV_DISCONNECTED)
        return UWE_ALREADY;

    sc->dying = 1;

    /* Don't detach if attach is still running */
    while(sc->link_state == LINK_ATTACH_STARTED)
        jdelay_ms(100);

    DBG_X(DHOST_CDC_QMI, ("%s: calling cdc_utils_abort\n", fname));
#ifdef CONFIG_JHOST_CDC_UTILS
    /* Abort pending "safe" transfers */
    cdc_utils_abort(sc);
#endif

    /* Purge QMI requests as device is going down */
    qmi_link_msg_received(sc->ql, 0, UWE_NODEV, NULL);

    DBG_X(DHOST_CDC_QMI, ("%s: calling app detach\n", fname));
    /* Call the application's detach callback */
    app_cbs->detach(sc->cdc_sc.app_ctx);

    DBG_X(DHOST_CDC_QMI, ("%s: calling qmi_link_detach\n", fname));
    /* QMI link detach */
    if (sc->ql)
    {
        qmi_link_detach(sc->ql);
        sc->ql = NULL;
    }

    /* Check that the application called uwh_qmi_disable */
    DBG_IF(sc->cdc_sc.state != CDC_DEV_ATTACHED)
        DBG_E(DHOST_CDC_QMI, ("%s: CDC QMI wasn't disabled properly\n", fname));

    jdma_free(sc->rx_buf);

    sc->cdc_sc.state = CDC_DEV_DISCONNECTED;

    return UWE_OK;
}

/**
 * Function name:  jcdc_qmi_ioctl
 * Description:    QMI IOCTL handler driver method callback.
 * Parameters:
 *     @dev:      (IN) Device handle.
 *     @ioctl:    (IN) IOCTL code.
 *     @arg:      (IN) Pointer to IOCTL arguments (NULL if there are none).
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_qmi_ioctl(jdevice_t dev, drv_ioctl_t ioctl, void *arg)
{
    /* Not supported */
    DECLARE_FNAME("jcdc_qmi_ioctl");

    DBG_W(DHOST_CDC_QMI, ("%s: Ioctl %d not supported\n", fname, ioctl));

    return UWE_NOTSUP;
}

/**
 * Function name:  jcdc_qmi_suspend
 * Description:    QMI device suspend driver method callback.
 * Parameters:
 *     @dev:      (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_qmi_suspend(jdevice_t dev)
{
    result_t rc = UWE_OK;
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)j_device_get_softc(dev);
    DECLARE_FNAME("jcdc_qmi_suspend");

    DBG_V(DHOST_CDC_QMI, ("%s: Suspending QMI device\n", fname));

    if (sc->cdc_sc.state == CDC_DEV_SUSPENDED)
    {
        DBG_W(DHOST_CDC_QMI, ("%s: Device is already suspended\n", fname));
        /* Return with no error code */
        goto Exit;
    }

    /* Disable & close pipes */
    sc->cdc_sc.pre_suspention_state = sc->cdc_sc.state;
    if (sc->cdc_sc.state == CDC_DEV_ENABLED)
    {
        rc = uwh_qmi_disable(sc);
        if (rc)
        {
            DBG_E(DHOST_CDC_QMI, ("%s: Failed disable [%d]\n", fname, rc));
            goto Exit;
        }
    }

    sc->cdc_sc.state = CDC_DEV_SUSPENDED;

    DBG_V(DHOST_CDC_QMI, ("%s: QMI device suspended [%p]\n", fname, sc));

Exit:
    return rc;
}

/**
 * Function name:  jcdc_qmi_resume
 * Description:    QMI device resume driver method callback.
 * Parameters:
 *     @dev:      (IN) Device handle.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jcdc_qmi_resume(jdevice_t dev)
{
    result_t rc = UWE_OK;
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)j_device_get_softc(dev);
    DECLARE_FNAME("jcdc_qmi_resume");

    DBG_V(DHOST_CDC_QMI, ("%s: Resuming QMI device\n", fname));

    if (sc->cdc_sc.state != CDC_DEV_SUSPENDED)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Device is already active\n", fname));
        goto Exit;
    }

    /* Set state to attached - allowing default pipe communication */
    sc->cdc_sc.state = CDC_DEV_ATTACHED;

    /* Re-enable the device if it was enabled before suspension */
    if (sc->cdc_sc.pre_suspention_state == CDC_DEV_ENABLED)
    {
        rc = uwh_qmi_enable(sc);
        /* Even if failed to enable the device - it is still resumed*/
        DBG_IF(rc)
        {
            DBG_E(DHOST_CDC_QMI, ("%s: Failed enabling QMI device [%p]\n",
                fname, sc));
        }
    }

Exit:
    return rc;
}

/**
 * Function name:  jqmi_init
 * Description:    Optional QMI class driver initialization function.
 *                 The function initializes cdc_utils, which is required when
 *                 the CDC data transfers are called from interrupt context.
 *                 cdc_utils uses the safe-mode version of the data transfer
 *                 functions, which schedule a task that will do the actual
 *                 transfer.
 * Parameters:     None
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Local
 **/
static result_t jqmi_init(void)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("jqmi_init");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

#ifdef CONFIG_JHOST_CDC_UTILS
    rc = cdc_utils_init();
#endif

    qmi_init();
    return rc;
}

/**
 * Function name:  jqmi_uninit
 * Description:    Optional QMI class driver un-initialization function.
 *                 Un-initializes cdc_utils - see description of jqmi_init()
 *                 for more information.
 * Parameters:     None
 * Scope:          Local
 **/
static result_t jqmi_uninit(void)
{
    DECLARE_FNAME("jqmi_uninit");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

#ifdef CONFIG_JHOST_CDC_UTILS
    cdc_utils_uninit();
#endif
    qmi_uninit();

    return UWE_OK;
}

/*---------------------------------------------------------------------------*/
/* Application Registration Implementation */
/*---------------------------------------------------------------------------*/
/**
 * Function name:  uwh_qmi_register
 * Description:    Registers an application with the QMI class driver.
 *                 The application uses this function to pass its required
 *                 callback functions to the class driver (@qmi_cb).
 * Parameters:
 *     @qmi_cb:   (IN) Pointer to a structure of required application callbacks.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          Global
 **/
result_t uwh_qmi_register(uwh_qmi_app_callbacks_t *qmi_cb)
{
    DECLARE_FNAME("uwh_qmi_register");

    if (!qmi_cb || !qmi_cb->attach || !qmi_cb->detach)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: error, missing callbacks\n", fname));
        return UWE_PARAM;
    }

    /* TODO: Support multiple applications and late application registration */
    if (app_cbs)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: already registered\n", fname));
        return UWE_ALREADY;
    }

    app_cbs = qmi_cb;
    DBG_V(DHOST_CDC_QMI, ("%s: done\n", fname));

    return UWE_OK;
}

/**
 * Function name:  uwh_qmi_unregister
 * Description:    Un-registers an application from the QMI class driver.
 * Parameters:     None
 * Return value:   None
 * Scope:          Global
 **/
result_t uwh_qmi_unregister(void)
{
    app_cbs = NULL;
    return UWE_OK;
}

/*---------------------------------------------------------------------------*/
/* QMI Internal Functions - Implementation */
/*---------------------------------------------------------------------------*/
/**
 * Function name:  qmi_interrupt_handler
 * Description:    Handles interrupt messages (device notifications) from the
 *                 device.
 * Parameters:
 *     @xfer:     (IN) Transfer handle.
 *     @priv:     (IN) QMI class driver context.
 *     @status:   (IN) Not used, but is part of the function prototype.
 *
 * Return value:   None
 * Scope:          Local
 **/
static void qmi_interrupt_handler(usbd_xfer_handle xfer,
    usbd_private_handle priv, result_t status)
{
    cdc_notification_t *notif;
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)priv;
    DECLARE_FNAME("qmi_interrupt_handler");

    /* Check xfer, xfer buffer and sc */
    if (!xfer || !xfer->class_buffer || !xfer->class_buffer->vaddr)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Null xfer or xfer buffer\n", fname));
        return;
    }
    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid context\n", fname));
        return;
    }

    /* Check status */
    if (status != UWE_OK)
    {
        /* IO err expected when detached - lose context to enable termination */
        if (sc->dying)
            jdelay_ms(500);
        DBG_W(DHOST_CDC_QMI, ("%s: Notification failed (%s)\n", fname,
            uwe_str(status)));
        return;
    }

    /* Check notification size */
    if (xfer->actlen < sizeof(cdc_notification_t))
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid notification size\n", fname));
        return;
    }

    /* Retrieve notification buffer */
    notif = (cdc_notification_t *)sc->notif_buf;
    if (!notif)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Null buffer in notification\n", fname));
        return;
    }

    /* Handle notification type */
    switch (notif->bNotification)
    {
    case CDC_RESPONSE_AVAILABLE:
        DBG_X(DHOST_CDC_QMI, ("%s: Received RESPONSE_AVAILABLE\n", fname));
        if (!sc->ql)
        {
            DBG_E(DHOST_CDC_QMI, ("%s: no qmi_link!!!\n", fname));
            break;
        }

        /* Get response/notification from device if no other concurrent tasks */
        sc->rx_tasks++;
        if (sc->rx_tasks == 1)
            get_encapsulated(sc);
        break;
    default:
        DBG_E(DHOST_CDC_QMI, ("QMI Host received unknown notification: %x\n",
            notif->bNotification));
        break;
    }
}

/**
 * Function name:  qmi_vid_pid_match
 * Description:    Matches given Vendor ID and Product ID
 *
 * Parameters:
 *     @uaa:      (IN) USB attach data.
 *
 * Return value:   UMATCH_NONE
 *                 otherwise
 * Scope:          Local
 **/
static qmi_match_id_t qmi_vid_pid_match(struct usb_attach_arg *uaa)
{
    usb_device_descriptor_t *dev_d;
    uint8_t i, j;
    uint16_t vid, vendor_id, pid, product_id;
    DECLARE_FNAME("qmi_vid_pid_match");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    /* Get device descriptor */
    dev_d = usbd_get_device_descriptor(uaa->device);
    if (!dev_d)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: NULL device descriptor\n", fname));
        goto Exit;
    }

    /* Get device vendor & product */
    vendor_id = UGETW(dev_d->idVendor);
    product_id = UGETW(dev_d->idProduct);
    DBG_X(DHOST_CDC_QMI, ("%s: vid[%x] pid[%x]\n", fname, vendor_id,
        product_id));

    for (i = 0; vid = qmi_vids_list[i]; i++)
    {
        DBG_X(DHOST_CDC_QMI, ("%s: matching against vid 0x%x\n", fname, vid));
        if (vendor_id != vid)
            continue;

        DBG_X(DHOST_CDC_QMI, ("%s: Matched vendor_id\n", fname));

        if (!uaa->iface)
        {
            /* Device level */
            for (j = 0; pid = qmi_pids_list[j]; j++)
            {
                DBG_X(DHOST_CDC_QMI, ("%s: matching against pid 0x%x\n", fname,
                    pid));
                if (product_id == pid)
                {
                    DBG_X(DHOST_CDC_QMI, ("%s: Matched prod_id (#1)\n", fname));
                    return QMI_MATCH_VENDOR_MOBILE;
                }
            }
        }
        else
        {
            /* Interface level */
            for (j = 0; pid = qmi_conf_pids_list[j]; j++)
            {
                DBG_X(DHOST_CDC_QMI, ("%s: matching against conf pid 0x%x\n",
                    fname, pid));
                if (product_id == pid)
                {
                    DBG_X(DHOST_CDC_QMI, ("%s: Matched prod_id (#2)\n", fname));

                    /* Sanity check the number of endpoints */
                    if (uaa->iface->idesc->bNumEndpoints == 3)
                        return QMI_MATCH_VENDOR_MOBILE_CONF;

                    DBG_W(DHOST_CDC_QMI, ("%s: invalid endpoint num\n", fname));
                }
            }
        }
    }

Exit:
    return QMI_MATCH_NONE;
}

/**
 * Function name:  send_encapsulated
 * Description:    Sends an encapsulated command to a QMI device
 * Parameters:
 *     @tr_priv:  (IN) QMI Class Driver context
 *     @buffer:   (IN) a buffer containing the command to send
 *     @length:   (IN) the size of the command buffer
 *     @cb:       (IN) QMI's completion callback
 *     @cb_priv:  (IN) completion callback (@cb) private arg
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          local
 **/
static result_t send_encapsulated(void *tr_priv, mem_desc_h buffer,
    uint16_t length, qmi_send_cb_t cb, void *cb_priv)
{
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)tr_priv;
    result_t rc;
    DECLARE_FNAME("send_encapsulated");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI,("%s: invalid context\n", fname));
        return UWE_INVAL;
    }

    /* In detach fail the send operation immediately */
    if (sc->dying)
        return UWE_NODEV;

    /* send command: pass qmi completion function as app ctx and cb_priv */
    rc = cdc_encapsulated_command_send(&sc->cdc_sc, buffer, length,
        send_encap_cb, cb, cb_priv);
    DBG_IF(rc)
        DBG_E(DHOST_CDC_QMI, ("%s: failed to send command\n", fname));

    return rc;
}

/**
 * Function name:  send_encap_cb
 * Description:    Completion callback for send_encapsulated
 * Parameters:
 *     @cb:       (IN) qmi send callback
 *     @cb_priv:  (IN) Private callback context
 *     @buffer:   (IN) Handle to a buffer containing the transfer data
 *     @act_len:  (IN) The actual amount of bytes transferred
 *     @status:   (IN) Transfer status
 *
 * Return value:   none
 * Scope:          local
 **/
static void send_encap_cb(void *cb, void *cb_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status)
{
    qmi_send_cb_t qmi_cb = (qmi_send_cb_t)cb;
    DECLARE_FNAME("send_encap_cb");

    DBG_V(DHOST_CDC_QMI, ("%s: Actual length sent = %lu (status %d)\n", fname,
        act_len, status));

    KASSERT0(buffer);

    if (qmi_cb)
    {
        DBG_X(DHOST_CDC_QMI, ("%s: calling QMI send callback\n", fname));
        qmi_cb(cb_priv);
    }
}

/**
 * Function name:  get_encapsulated
 * Description:    Gets an encapsulated message from a QMI device
 * Parameters:
 *     @sc:       (IN) QMI Class Driver context
 *
 * Return value:   UWE_OK on success, otherwise an error code
 * Scope:          local
 **/
static result_t get_encapsulated(jcdc_qmi_softc_t *sc)
{
    result_t rc;
    mem_desc_h membuf_h;
    DECLARE_FNAME("get_encapsulated");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    /* get the buffer from the rx_buf handle */
    membuf_h = jdma_buffer_get(sc->rx_buf);

    /* get response: pass qmi link handle as cb_priv */
    rc = cdc_encapsulated_response_get(&sc->cdc_sc, membuf_h,
        QMUX_MESSAGE_MAX, get_encap_cb, sc, NULL);
    DBG_IF(rc)
        DBG_E(DHOST_CDC_QMI, ("%s: failed to get response\n", fname));

    return rc;
}

/**
 * Function name:  get_encap_cb
 * Description:    Completion callback for get_encapsulated
 * Parameters:
 *     @app_ctx:  (IN) Application context (QMI Class Driver context)
 *     @cb_priv:  (IN) Private callback context
 *     @buffer:   (IN) Handle to a buffer containing the transfer data
 *     @act_len:  (IN) The actual amount of bytes transferred
 *     @status:   (IN) Transfer status
 *
 * Return value:   none
 * Scope:          local
 **/
static void get_encap_cb(uwh_cdc_app_h app_ctx, void *cb_priv,
    mem_desc_h buffer, uint32_t act_len, result_t status)
{
    jcdc_qmi_softc_t *sc = (jcdc_qmi_softc_t *)app_ctx;
    DECLARE_FNAME("get_encap_cb");

    DBG_V(DHOST_CDC_QMI, ("%s: Actual len received = %lu (status %d)\n", fname,
        act_len, status));

    if (!sc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: invalid context\n", fname));
        return;
    }

    DBG_X(DHOST_CDC_QMI, ("%s: calling QMI transport callback\n", fname));
    qmi_link_msg_received(sc->ql, act_len, status, buffer->vaddr);

    /* done, check if need to get more messages */
    sc->rx_tasks--;
    if (sc->rx_tasks)
        get_encapsulated(sc);
}

/**
 * Function name:  qmi_device_link_iface
 * Description:    QMI link attach & link configure operations
 * Parameters:
 *     @sc:       (IN) QMI class driver context.
 *
 * Return value:   UWE_OK on success, otherwise an error code.
 * Scope:          local
 **/
static result_t qmi_device_link_iface(jcdc_qmi_softc_t *sc)
{
    result_t rc;
    DECLARE_FNAME("qmi_device_link_iface");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    /* init link attach state */
    sc->link_state = LINK_ATTACH_STARTED;

    /* init QMI transport structure's private and send callback */
    sc->tr.tr_priv = sc;
    sc->tr.send = send_encapsulated;

    /* QMI device needs to warm up if it boots up after a reset */
    jdelay_ms(1000);

    /* link attach */
    rc = qmi_link_attach(&sc->tr, &sc->ql);
    if (rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Cannot attach QMI link (%s)\n", fname,
            uwe_str(rc)));
        goto Exit;
    }

    /* link configure */
    rc = qmi_ctl_link_config(sc->ql, 0, QMI_DATA_FORMAT_DEFAULT);
    if (rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Cannot config QMI link (%s)\n", fname,
            uwe_str(rc)));
        goto Exit;
    }

    /* update link attach state */
    sc->link_state = LINK_ATTACH_DONE;

    DBG_X(DHOST_CDC_QMI, ("%s: new qmi link attached & configured (%p)\n",
        fname, sc->ql));

Exit:
    /* The caller cleans up in case of error */
    return rc;
}
/*---------------------------------------------------------------------------*/
/**
 * Function name:  qmi_device_reset
 * Description:    Sends a command (unknown) to the device in order for it to
 *                 reset and initialize as a qmi device
 * Parameters:
 *     @dev: (IN) Device handle.
 *
 * Return value:   none
 * Scope:          local
 **/
static void qmi_device_reset(jdevice_t dev)
{
    result_t                    rc;
    usbd_interface_handle       iface_h;
    usb_endpoint_descriptor_t   *ep_desc;
    uint8_t                     ep_addr = 0;
    usbd_pipe_handle            bulk_pipe_out;
    usbd_xfer_handle            xfer_h;
    int_t                       i;
    struct usb_attach_arg *uaa =
        (struct usb_attach_arg *)j_device_get_ivars(dev);
    static uint8_t cmd_buffer[31] = { 0x55, 0x53 ,0x42, 0x43, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x06, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        };
    DECLARE_FNAME("qmi_device_reset");

    DBG_V(DHOST_CDC_QMI,("%s: Entered\n", fname));

    /* Set config */
    rc = usbd_set_config_index(uaa->device, 0, 1);
    if (rc)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Set config failed\n", fname));
        return;
    }
    /* Set config above updates the ifaces struct */
    uaa->nifaces = uaa->device->cdesc->bNumInterface;

    DBG_X(DHOST_CDC_QMI, ("%s: Device with %d interfaces\n", fname,
        uaa->nifaces));

    if (!uaa->device->ifaces)
    {
        DBG_E(DHOST_CDC_QMI, ("%s: Invalid ifaces info\n", fname));
        return;
    }
    /* Get inteface handle of first interface */
    iface_h = &uaa->device->ifaces[0];

    /* Get the bulk out endpoint descriptor */
    for (i = 0; i < iface_h->idesc->bNumEndpoints; i++)
    {
        ep_desc = usbd_find_edesc(uaa->device->cdesc, 0, iface_h->altindex, i);
        if (!ep_desc)
        {
            DBG_E(DHOST_CDC_QMI,("%s: Can't get endpoint desc\n", fname));
            return;
        }

        /* Check the endpoint attributes */
        if ((UE_GET_XFERTYPE(ep_desc->bmAttributes) == UE_BULK) &&
            (UE_GET_DIR(ep_desc->bEndpointAddress) == UE_DIR_OUT))
        {
            ep_addr = ep_desc->bEndpointAddress;
        }
    }

    if (!ep_addr)
    {
        DBG_E(DHOST_CDC_QMI,("%s: No BULK OUT endpoint found\n", fname));
        return;
    }

    /* Open the pipe for transfer */
    if (usbd_open_pipe(iface_h, ep_addr, USBD_EXCLUSIVE_USE, &bulk_pipe_out))
    {
        DBG_E(DHOST_CDC_QMI,("%s: Cannot open BULK OUT pipe\n", fname));
        return;
    }

    /* Allocate transfer */
    xfer_h = usbd_alloc_xfer(uaa->device);
    if (!xfer_h)
    {
        DBG_E(DHOST_CDC_QMI,("%s: No resources for transfer\n", fname));
        goto Exit;
    }

    /* Allocate data buffer */
    if (!usbd_alloc_buffer(xfer_h, sizeof(cmd_buffer)))
    {
        DBG_E(DHOST_CDC_QMI,("%s: No resources for cmd data\n", fname));
        goto Exit;
    }

    /* Prepare the command data */
    j_memcpy(xfer_h->class_buffer->vaddr, cmd_buffer, sizeof(cmd_buffer));

    /* Setup the transfer */
    usbd_setup_xfer(xfer_h, bulk_pipe_out, NULL, xfer_h->class_buffer,
        sizeof(cmd_buffer), USBD_SYNCHRONOUS, 0, NULL);

    /* Transfer the command */
    rc = usbd_transfer(xfer_h);
    if ((rc != UWE_INPROGRESS) && (rc != UWE_OK))
    {
        DBG_E(DHOST_CDC_QMI,("%s: Transfer failed\n", fname));
        goto Exit;
    }

    DBG_X(DHOST_CDC_QMI,("%s: Transfer succeeded\n", fname));

Exit:
    usbd_abort_pipe(bulk_pipe_out);
    usbd_close_pipe(bulk_pipe_out);

    if (xfer_h && usbd_get_buffer(xfer_h))
        usbd_free_buffer(xfer_h);

    if (xfer_h)
        usbd_free_xfer(xfer_h);
}

/*---------------------------------------------------------------------------*/
/* Register the QMI class driver with the USB Core */
DRIVER_USB_DECLARE_CUSTOM_INIT(jcdc_qmi, jqmi_init, jqmi_uninit)

