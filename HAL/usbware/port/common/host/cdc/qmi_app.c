/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : USB QMI APP Layer
*  File Name           : qmi_app.c
*  Author              : Karthick R.
*  Originated          : 24 Sep 2010
*
*  Description         : Application over USB GSM device drivers.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include "string.h"
#include <uw_host_cdc_qmi.h>
#include <include/port/os/port_net_dev.h>
#include <jos.h>
#include <protocols/qmi/include/qmi_kernel_api.h>
#include <uw_host_devmon.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include "type.h"
#include "ual.h"


#define MAX_RX_PACKETS      (4)
#define QMI_EV_BITMAP       (0x1bf)

typedef enum tagQmiState
{
    QMI_DISABLED,   /* QMI drivers are disabled */
    QMI_ENABLED     /* QMI drivers are up and running */

}QMI_STATE;

/* QMI Application Context */
typedef struct tagQmiAppContext
{
    uwh_cdc_dev_h       dev_ctx;         /* QMI CDC handle used for calling CDC APIs */
    qmi_link_t          *qmi_link;       /* QMI link handle to open the device's control point */
    uwh_qmi_ops_t       *ops;            /* Supported QMI CDC operations */
    qmi_la_h            qla;             /* QMI attach context pairing the link to the application */
    netdev_h            netdev_ctx;      /* Net Dev driver handle */
    qmi_svc_version_t   ver[QMI_SERVICE_LAST];     /* Array of service versions, stored once per physical link */
    bool_t              connected;       /* network connection state */
    QMI_STATE           dev_state;

}QMI_APP_CONTEXT;

typedef struct tagQmiSetting
{
    char ip_addr[20];
    char gateway[20];
    char subnet_mask[20];
    char primary_dns[20];
    char secondary_dns[20];

}QMI_SETTINGS;


static void QMI_APP_Suspend(app_ctx_h app_ctx);
static result_t QMI_APP_Resume(app_ctx_h app_ctx);
static void QMI_APP_AbortTx(app_ctx_h app_ctx);
static result_t QMI_APP_Tx(app_ctx_h app_ctx, mem_desc_h membuf, uint32_t size, void *net_priv);


static QMI_APP_CONTEXT      f_qmi_app;

/* Custom Network Driver Callback Functions */
static net_callbacks_t f_qmi_net_ops =
{
    QMI_APP_Tx,                 /* Packet transmission callback */
    QMI_APP_Suspend,            /* Device suspend callback */
    QMI_APP_Resume,             /* Device resume callback */
    QMI_APP_AbortTx,            /* Network transmission abort callback */
    NULL,                       /* Set MAC address callback */
    NULL                        /* Set network packets receive mode callback */
};

/* Init/Uninit methods */
result_t qmi_app_init(void);
void qmi_app_uninit(void);


/* Required QMI CDC driver callbacks */
static result_t QMI_APP_Attach(
                    uwh_cdc_dev_h dev_ctx,
                    uwh_qmi_ops_t *ops,
    uwh_cdc_app_h *app_ctx);

static void QMI_APP_Detach(uwh_cdc_app_h app_ctx);


/* QMI device notification handler */
static void QMI_APP_NotificationCB(void *cb_ctx, const qmi_event_t *event);

static void QmiAppEnable(QMI_APP_CONTEXT *qmi_ctx);

static void QmiAppGetDataCB(uwh_cdc_app_h app_ctx, void *dma_handle, mem_desc_h buf,
    uint32_t length, result_t status);

static void QmiAppSendDataCB(uwh_cdc_app_h app_ctx, void *priv, mem_desc_h buf,
    uint32_t length, result_t status);

static void QmiAppDisable(QMI_APP_CONTEXT *qmi_ctx);
static result_t QmiAppConnect(QMI_APP_CONTEXT *qmi_ctx, GSM_CONN_PARAM *config_param);
static result_t QmiAppRxSubmit(QMI_APP_CONTEXT *ctx);
static void qmi_dump_runtime_settings(QMI_APP_CONTEXT *qmi_ctx, uint32_t settings);

/* QMI Application Callbacks Structure */
static uwh_qmi_app_callbacks_t f_qmi_handle_cb =
{
    QMI_APP_Attach,
    QMI_APP_Detach
};

extern int net_dev_send(char *data, int len,
        int flag);
extern int net_dev_recv(char **data, int *len,
        void ** buf_handle);
extern int net_dev_get_phy_addr(char *physicalAddress);
extern void net_dhcp_status(void);
extern app_ctx_h net_get_current_device_app_ctx_h(void);

/*---------------------------------------------------------------------------*/
/* Init/Uninit methods implementation */
/*---------------------------------------------------------------------------*/
/*******************************************************************************
 *
 *  Function Name : qmi_app_init (called from jungo)
 *  Description   : registration of QMI application with the JUNGO drivers.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
result_t qmi_app_init(void)
{
    result_t rc;

    DECLARE_FNAME("qmi_app_init");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));

    memset(&f_qmi_app, 0, sizeof(f_qmi_app));

    /* Register to the QMI driver */
    rc = uwh_qmi_register(&f_qmi_handle_cb);

    DBG_IF(rc)
        DBG_E(DQMI_APP, ("%s: Failed to register QMI app [%d]\n", fname, rc));

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : qmi_app_uninit (called from jungo)
 *  Description   : unregistering QMI application.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void qmi_app_uninit(void)
{
    DECLARE_FNAME("qmi_app_uninit");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));

    memset(&f_qmi_app, 0, sizeof(f_qmi_app));

    uwh_qmi_unregister();
}

/* Implementation of QMI CDC callbacks */
/*******************************************************************************
 *
 *  Function Name : QMI_APP_Attach
 *  Description   : .
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static result_t QMI_APP_Attach(uwh_cdc_dev_h dev_ctx,
                            uwh_qmi_ops_t *ops,
    uwh_cdc_app_h *app_ctx)
{
    result_t rc = UWE_OK;
    net_macaddr_t mac_addr = {0x00, 0x0D, 0x87, 0x8E, 0x4B, 0xAC};  /* DUNNO WHOSE MAC ADDR IS THIS... !!!*/

    DECLARE_FNAME("qmi_app_attach");

    DBG_V(DQMI_APP, ("%s: Entered...\n", fname));
  
    f_qmi_app.dev_ctx   = dev_ctx;
    f_qmi_app.ops       = ops;

    jsafe_leave();

	/* Added the dev type param */
    rc = net_attach((app_ctx_h)&f_qmi_app, &f_qmi_net_ops, &mac_addr, &f_qmi_app.netdev_ctx, NET_DEV_GSM);
    jsafe_enter();

    if (rc != UWE_OK)
    {
        DBG_E(DQMI_APP, ("%s: net_attach failed with %u\n", fname, rc));
    }

    *app_ctx = (uwh_cdc_app_h *)&f_qmi_app;

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : QMI_APP_Detach
 *  Description   : .
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void QMI_APP_Detach(uwh_cdc_app_h app_ctx)
{
    QMI_APP_CONTEXT *qmi_app_ctx = (QMI_APP_CONTEXT *)app_ctx;

    DECLARE_FNAME("qmi_app_detach");

    DBG_V(DQMI_APP, ("%s: Entered...\n", fname));

    if ((qmi_app_ctx == NULL) || (qmi_app_ctx != &f_qmi_app))
    {
        DBG_E(DQMI_APP, ("%s: no context or wrong context\n", fname));
        return;
    }
    /* Close the QMI link control point */
    if (qmi_app_ctx->qla)
    {
        qmik_link_close(qmi_app_ctx->qla);
        qmi_app_ctx->qla = NULL;
    }

    /* Disable device and networking */
    QmiAppDisable(qmi_app_ctx);


    /* Unload networking */
    if (qmi_app_ctx->netdev_ctx)
    {
        jsafe_leave();
        net_detach(qmi_app_ctx->netdev_ctx);
        jsafe_enter();
        qmi_app_ctx->netdev_ctx = NULL;
    }

      DBG_V(DQMI_APP, ("%s: done\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbEcmQmiAppStartNetwork
 *  Description   : registration of QMI application with the JUNGO drivers.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
int MHCMWUAL_UsbEcmQmiAppStartNetwork (GSM_CONN_PARAM *config_param)
{
    result_t rc;
    QMI_APP_CONTEXT *qmi_ctx; 
    app_ctx_h app_ctx;    
    
    DECLARE_FNAME("MHCMWUAL_UsbEcmQmiAppStartNetwork");
    
    /* Get the current device app_ctx handle */
    app_ctx = net_get_current_device_app_ctx_h();
    qmi_ctx =  (QMI_APP_CONTEXT *)(app_ctx);
    jsafe_enter();

     /* Enable the device */
    QmiAppEnable(qmi_ctx);

    if (qmi_ctx->dev_state == QMI_ENABLED)
    {
    /* Open the link control point */
        rc = qmik_link_open(
                        qmi_ctx->qmi_link,
                        &qmi_ctx->qla,
                        QMI_APP_NotificationCB,
                        qmi_ctx);

        if (rc == UWE_OK)
    {
    /* Connect via the device */
            rc = QmiAppConnect(qmi_ctx, config_param);
#ifdef DEBUG
            if (rc == UWE_OK)
            {
    qmi_dump_runtime_settings(qmi_ctx, QMI_RUNTIME_ALL);
            }
#endif
    }
 }
    else
    {
        rc = UWE_STATE;
    }

    if (rc != UWE_OK)
    {
        QmiAppDisable(qmi_ctx);
    }

     jsafe_leave();
 
    return rc;
    }

 
/*******************************************************************************
 *
 *  Function Name : QMI_APP_StopNetwork
 *  Description   : registration of QMI application with the JUNGO drivers.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
int QMI_APP_StopNetwork(app_ctx_h app_ctx)
{
    QMI_APP_CONTEXT *qmi_app_ctx = (QMI_APP_CONTEXT *)app_ctx;

    DECLARE_FNAME("QMI_APP_StopNetwork");

    DBG_V(DQMI_APP, ("%s: Entered...\n", fname));

    if ((qmi_app_ctx == NULL) || (qmi_app_ctx != &f_qmi_app))
    {
        DBG_E(DQMI_APP, ("%s: no context or wrong context\n", fname));
        return;
    }

    jsafe_enter();
    /* Close the QMI link control point */
    if (qmi_app_ctx->qla)
    {
        qmik_link_close(qmi_app_ctx->qla);
        qmi_app_ctx->qla = NULL;
    }

    /* Disable device and networking */
    QmiAppDisable(qmi_app_ctx);

    jsafe_leave();


    DBG_V(DQMI_APP, ("%s: done\n", fname));
}
/*******************************************************************************
 *
 *  Function Name : qmi_app_init (called from jungo)
 *  Description   : registration of QMI application with the JUNGO drivers.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
/**
 * Function name:  qmi_app_connect
 * Description:    Gets the versions of the QMI protocols, Registers to events
 *                 and initializes a WDS connection
 * Parameters:
 *     @qmi_ctx:  QMI Application Context
 *
 * Return value:   UWE_OK in case of successful completion, error code otherwise
 * Scope:          local
 **/

static result_t QmiAppConnect(QMI_APP_CONTEXT *qmi_ctx, GSM_CONN_PARAM *config_param)
{
    result_t                    rc = UWE_OK;
    qmi_set_event_params_t      ep;
    qmi_error_t                 qmi_error;
    qmi_call_end_reason_t       call_end_reason = 0;
    uint32_t                    retries = 1;
    qmi_start_network_t         qmi_start_network_params;

     DECLARE_FNAME("qmi_app_connect");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));

    /* Get versions of QMI services supported by the device */
    qmik_get_version_info(qmi_ctx->qla, qmi_ctx->ver);

    DBG_I(DQMI_APP, ("%s: versions: CTL %d.%d, WDS %d.%d, DMS %d.%d, "
        "NAS %d.%d, QOS %d.%d\n", fname, qmi_ctx->ver[QMI_CTL].major,
        qmi_ctx->ver[QMI_CTL].minor, qmi_ctx->ver[QMI_WDS].major,
        qmi_ctx->ver[QMI_WDS].minor, qmi_ctx->ver[QMI_DMS].major,
        qmi_ctx->ver[QMI_DMS].minor, qmi_ctx->ver[QMI_NAS].major,
        qmi_ctx->ver[QMI_NAS].minor, qmi_ctx->ver[QMI_QOS].major,
        qmi_ctx->ver[QMI_QOS].minor));

    /* Register for the events defined in QMI_EV_BITMAP */
    DBG_X(DQMI_APP, ("%s: registering to events\n", fname));

    j_memset(&ep, 0, sizeof(ep));

    ep.event_bm = QMI_EV_BITMAP;

    rc = qmik_set_events(qmi_ctx->qla, &ep);

    if (rc == UWE_OK)
    {
    DBG_V(DQMI_APP, ("%s: events registration succeeded\n", fname));

    /* Connect using default connection parameters and a 30 seconds timeout */
    j_memset(&qmi_start_network_params, 0, sizeof(qmi_start_network_params));
    j_strlcpy((char *)qmi_start_network_params.apn_name,
                    config_param->apn_name,
            QMI_MAX_STR_SIZE);
     j_strlcpy((char *)qmi_start_network_params.username,
                    config_param->user_name,
            QMI_MAX_STR_SIZE);        
    j_strlcpy((char *)qmi_start_network_params.password,
                    config_param->password,
            QMI_MAX_STR_SIZE); 
    qmi_start_network_params.timeout = 30000;

    /* sleep before each connection attempt, allow device to become ready */
    jdelay_ms(2000);

    while (retries-- && qmi_ctx->dev_state == QMI_ENABLED)
    {
            rc = qmik_start_network(qmi_ctx->qla,
                        &qmi_start_network_params,
                        &call_end_reason,
                        &qmi_error);
        if (rc || call_end_reason)
        {
            DBG_E(DQMI_APP, ("%s: failed to connect (err: %s; qmi_err: 0x%x; "
                "call_end_reason %d)\n", fname, uwe_str(rc), qmi_error,
                call_end_reason));
        }
        else
        {
            /* Successful connection */
            break;
        }

        jdelay_ms(2000);
    }

    DBG_X(DQMI_APP, ("%s: done\n", fname));
    if (!rc && call_end_reason)
        {
        rc = UWE_PROTO;
        }

    }
    else
    {
        DBG_E(DQMI_APP, ("%s: failed to register to events\n", fname));
    }

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : qmi_app_init (called from jungo)
 *  Description   : registration of QMI application with the JUNGO drivers.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
/**
 * Function name:  QmiAppEnable
 * Description:    Calls the CDC class driver's enable op which initializes the
 *                 QMI link control point (qmi_link_attach), enables networking
 * Parameters:
 *     @qmi_ctx:  QMI Application Context
 *
 * Return value:   none
 * Scope:          local
 **/
static void QmiAppEnable(QMI_APP_CONTEXT *qmi_ctx)
{
    result_t rc;
    int_t i = 0, rx_cnt = 0;

    DECLARE_FNAME("qmi_app_enable");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));

    rc = qmi_ctx->ops->enable(qmi_ctx->dev_ctx);

    if (rc == UWE_OK)
    {
        rc = qmi_ctx->ops->get_link(qmi_ctx->dev_ctx, &qmi_ctx->qmi_link);

        if (rc == UWE_OK)
        {
            qmi_ctx->dev_state = QMI_ENABLED;

            jsafe_leave();
            rc = net_enable(qmi_ctx->netdev_ctx);
            jsafe_enter();

            if (rc == UWE_OK)
            {
                /* kept this piece of code Commented to maintain the history.   */
#if 1 /* UKR */
                for (i = 0; i < MAX_RX_PACKETS; i++)
                {
                    rc = QmiAppRxSubmit(qmi_ctx);

                    if (rc == UWE_OK)
                    {
                        rx_cnt++;
                    }
                    else
                    {
                        DBG_E(DQMI_APP, ("%s: Failed submitting RX %d (%s)\n", fname, i,
                                uwe_str(rc)));
                    }
                }

                if (rx_cnt == 0)
                {
                    rc = UWE_IO;
                }
#endif /* #if 0*/
            }
            else
            {
                DBG_E(DQMI_APP, ("%s: Failed net_enable (%s)\n", fname, uwe_str(rc)));
            }
        }
        else
        {
            DBG_E(DQMI_APP, ("%s: Failed QMI CDC get link operation (%s)\n", fname, uwe_str(rc)));
        }
    }
    else
    {
        DBG_E(DQMI_APP, ("%s: QMI CDC enable operation failed (%s)\n", fname,
            uwe_str(rc)));
    }

    if (rc != UWE_OK)
    {
        qmi_ctx->ops->disable(qmi_ctx->dev_ctx);
    }
}

/*******************************************************************************
 *
 *  Function Name : qmi_app_init (called from jungo)
 *  Description   : registration of QMI application with the JUNGO drivers.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
/**
 * Function name:  qmi_app_disable
 * Description:    Disables networking and calls CDC class driver's disable op
 * Parameters:
 *     @qmi_ctx:  QMI Application Context
 *
 * Return value:   none
 * Scope:          local
 **/
static void QmiAppDisable(QMI_APP_CONTEXT *qmi_ctx)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("QmiAppDisable");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));

    if (qmi_ctx->dev_state == QMI_ENABLED)
    {
        qmi_ctx->dev_state = QMI_DISABLED;

        rc = qmi_ctx->ops->disable(qmi_ctx->dev_ctx);

        jsafe_leave();
        net_disable(qmi_ctx->netdev_ctx);
        jsafe_enter();


        if (rc != UWE_OK)
        {
            DBG_E(DQMI_APP, ("%s: uwh_qmi_disable failed (%s)\n", fname, uwe_str(rc)));
        }
    }

    DBG_V(DQMI_APP, ("%s: done\n", fname));
}



/**
 * Function name:  qmi_dump_runtime_settings
 * Description:    Gets the runtime settings and displays some of them
 * Parameters:
 *     @qmi_ctx:  QMI Application Context
 *     @settings: a bitmap for the requested runtime settings
 *
 * Return value:   none
 * Scope:          local
 **/
#ifdef DEBUG
/*******************************************************************************
 *
 *  Function Name : qmi_dump_runtime_settings
 *  Description   : to debug the run time settings of USB GSM network.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void qmi_dump_runtime_settings(QMI_APP_CONTEXT *qmi_ctx, uint32_t settings)
{
    result_t rc;
    qmi_runtime_settings_t qrs;
    DECLARE_FNAME("qmi_dump_runtime_settings");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));
    if (!qmi_ctx || !qmi_ctx->qla)
    {
        DBG_E(DQMI_APP, ("%s: Invalid app context\n", fname));
        return;
    }

    j_memset(&qrs, 0, sizeof(qrs));
    rc = qmik_get_runtime_settings(qmi_ctx->qla, &qrs, settings);
    if (rc)
    {
        DBG_E(DQMI_APP, ("%s: failed to get runtime settings (err %s)\n", fname,
            uwe_str(rc)));
        return;
    }
    DBG_X(DQMI_APP, ("%s: got runtime settings\n", fname));

    if (qrs.valid_bm & QMI_RUNTIME_IPV4_ADDR)
    {
        jprintf("> IP address:\t%8c%u.%u.%u.%u]\n", '[', qrs.ipv4_addr[3],
            qrs.ipv4_addr[2], qrs.ipv4_addr[1], qrs.ipv4_addr[0]);
    }
    else
    {
        DBG_W(DQMI_APP, ("%s: Bitmap excludes IP addr\n", fname));
    }

    if (qrs.valid_bm & QMI_RUNTIME_GATEWAY_INFO)
    {
        jprintf("> IP gateway:\t%8c%u.%u.%u.%u]\n", '[',
            qrs.ipv4_gateway_addr[3], qrs.ipv4_gateway_addr[2],
            qrs.ipv4_gateway_addr[1], qrs.ipv4_gateway_addr[0]);
        jprintf("> IP subnet:\t%8c%u.%u.%u.%u]\n", '[', qrs.ipv4_subnet[3],
            qrs.ipv4_subnet[2], qrs.ipv4_subnet[1], qrs.ipv4_subnet[0]);
    }
    else
    {
        DBG_W(DQMI_APP, ("%s: Bitmap excludes GATEWAY info\n", fname));
    }

    if (qrs.valid_bm & QMI_RUNTIME_APN_NAME)
    {
        jprintf("> APN name:\t%8c%s]\n", '[', qrs.apn_name[0] ?
            (char *)qrs.apn_name : "N/A");
    }
    else
    {
        DBG_W(DQMI_APP, ("%s: Bitmap excludes APN name\n", fname));
    }

    if (qrs.valid_bm & QMI_RUNTIME_DNS_ADDR)
    {
        jprintf("> Primary DNS:\t%8c%u.%u.%u.%u]\n", '[',
            qrs.primary_dns_addr[3], qrs.primary_dns_addr[2],
            qrs.primary_dns_addr[1], qrs.primary_dns_addr[0]);
        jprintf("> Secondary DNS:%8c%u.%u.%u.%u]\n", '[',
            qrs.secondary_dns_addr[3], qrs.secondary_dns_addr[2],
            qrs.secondary_dns_addr[1], qrs.secondary_dns_addr[0]);
    }
    else
    {
        DBG_W(DQMI_APP, ("%s: Bitmap excludes DNS addr\n", fname));
    }
}
#endif


/* Implementation of QMI infrastructure callbacks */
/*******************************************************************************
 *
 *  Function Name : QMI_APP_NotificationCB
 *  Description   : AMI APP callback registered with GSM drivers.
 *
 *  Parameters    : cb_ctx	- QMI application context
 *					event	- QMI event information
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void QMI_APP_NotificationCB(void *cb_ctx, const qmi_event_t *event)
{
    QMI_APP_CONTEXT *qmi_ctx = (QMI_APP_CONTEXT *)cb_ctx;
    qmi_channel_rate_t *rate;
    qmi_conn_stats_t *stats;

    DECLARE_FNAME("QMI_APP_NotificationCB");

    if ((qmi_ctx != NULL) && (event != NULL))
    {
     switch (event->type)
    {
     case QMI_EV_CONN_STATUS:
            {
                /* Change in the current data connection status */
            qmi_conn_status_ind_t *conn_stat =
                (qmi_conn_status_ind_t *)&event->u.conn_status_ind;

            DBG_I(DQMI_APP, ("%s: CONNECTION STATUS: %s [reconfig %d] "
                "[call_end_reason %u]\n", fname,
                qmi_connection_status_str(conn_stat->conn_status),
                conn_stat->reconfig_required, conn_stat->call_end_reason));

            if (conn_stat->conn_status == QMI_CONN_STATUS_DISCONNECTED)
                {
                qmi_ctx->connected = 0;
                }
                else if (conn_stat->conn_status == QMI_CONN_STATUS_CONNECTED)
                {
                qmi_ctx->connected = 1;
           }
            break;
        }
        }
    }
}
/*******************************************************************************
 *
 *  Function Name : QMI_APP_GetDeviceDescriptor
 *  Description   : Get the device dtails such as vendor id, product id etc
 *
 *  Parameters    : usbd_device_handle.
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
int QMI_APP_GetDeviceDescriptor(usbd_device_handle device_handle,devmon_dev_desc_t * desc)
{  
    result_t rc;
    
    rc = devmon_get_dev_desc((mdev_t)device_handle, desc);     
    if(rc == UWE_OK)
    {
        DBG_V(DQMI_APP,("QMI_APP_GetDeviceDescriptor vendor_id :0x%X \n product_id:0x%X \n device_class:0x%X \n subclass:0x%X \n protocol:0x%X \n device_name:%s[%s] \n speed,port,power[%d,%d,%d]\n",desc->vendor,desc->product,desc->dev_class,desc->subclass,desc->protocol,desc->name,desc->desc,desc->speed,desc->port,desc->power));
    }
    else
    {
        DBG_V(DQMI_APP,("devmon_get_dev_desc Failed with %d \n",rc));
    }

    return (int)rc;
}
/*******************************************************************************
 *
 *  Function Name : QMI_APP_GetRunTimeSettings
 *  Description   :
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void QMI_APP_GetRunTimeSettings(app_ctx_h app_ctx, QMI_SETTINGS *settings)
{
    QMI_APP_CONTEXT *qmi_ctx = (QMI_APP_CONTEXT *)app_ctx;
    result_t rc;
    qmi_runtime_settings_t qrs;

    DECLARE_FNAME("QMI_APP_GetRunTimeSettings");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));

    if ((qmi_ctx != NULL) && (qmi_ctx->qla != NULL))
    {
        j_memset(&qrs, 0, sizeof(qrs));
        jsafe_enter();
        rc = qmik_get_runtime_settings(qmi_ctx->qla, &qrs, QMI_RUNTIME_ALL);
        jsafe_leave();
        if (rc == UWE_OK)
        {
            if (qrs.valid_bm & QMI_RUNTIME_IPV4_ADDR)
            {
                sprintf(
                    settings->ip_addr,
                    "%u.%u.%u.%u",
                    qrs.ipv4_addr[3],
                    qrs.ipv4_addr[2],
                    qrs.ipv4_addr[1],
                    qrs.ipv4_addr[0]);
            }

            if (qrs.valid_bm & QMI_RUNTIME_GATEWAY_INFO)
            {
                sprintf(
                    settings->gateway,
                    "%u.%u.%u.%u",
                    qrs.ipv4_gateway_addr[3],
                    qrs.ipv4_gateway_addr[2],
                    qrs.ipv4_gateway_addr[1],
                    qrs.ipv4_gateway_addr[0]);

                sprintf(
                    settings->subnet_mask,
                    "%u.%u.%u.%u",
                    qrs.ipv4_subnet[3],
                    qrs.ipv4_subnet[2],
                    qrs.ipv4_subnet[1],
                    qrs.ipv4_subnet[0]);
            }

            if (qrs.valid_bm & QMI_RUNTIME_DNS_ADDR)
            {

                sprintf(
                    settings->primary_dns,
                    "%u.%u.%u.%u",
                    qrs.primary_dns_addr[3],
                    qrs.primary_dns_addr[2],
                    qrs.primary_dns_addr[1],
                    qrs.primary_dns_addr[0]);

                sprintf(
                    settings->secondary_dns,
                    "%u.%u.%u.%u",
                    qrs.secondary_dns_addr[3],
                    qrs.secondary_dns_addr[2],
                    qrs.secondary_dns_addr[1],
                    qrs.secondary_dns_addr[0]);

            }
        }
    }
}


/*---------------------------------------------------------------------------*/
/* Network Functions & Callbacks implemenation */
/*---------------------------------------------------------------------------*/
/*******************************************************************************
 *
 *  Function Name : QmiAppRxSubmit
 *  Description   : .
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
static result_t QmiAppRxSubmit(QMI_APP_CONTEXT *ctx)
{
    result_t rc;
    mem_desc_h membuf;
    jdma_handle dma_handle = NULL;
    DECLARE_FNAME("QmiAppRxSubmit");

    DBG_V(DQMI_APP, ("%s: Entered\n", fname));

    rc = jdma_alloc(UW_MAX_ETHER_SIZE, 0, NULL, NULL, 0, &dma_handle);
    if (rc == UWE_OK)
    {
     membuf = jdma_buffer_get(dma_handle);

        rc = ctx->ops->read((ctx)->dev_ctx, membuf, UW_MAX_ETHER_SIZE, QmiAppGetDataCB,
        ctx, dma_handle);

        if (rc != UWE_OK)
        {
            jdma_free(dma_handle);
        }

    }

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : QmiAppGetDataCB (called from jungo)
 *  Description   : Called from class driver upon completion of get_data.
 *
 *  Parameters    : app_ctx     - QMI application context.
 *                  dma_handle  - the handle to the buffer allocated
 *                  buf         - buffer containing the received data
 *                  length      - data length
 *                  status      - completion status
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void QmiAppGetDataCB(uwh_cdc_app_h   app_ctx,
                            void        *dma_handle,
                            mem_desc_h  buf,
                            uint32_t    length,
                            result_t    status)
{
    QMI_APP_CONTEXT *qmi_ctx = (QMI_APP_CONTEXT *)app_ctx;

    DECLARE_FNAME("QmiAppGetDataCB");

    DBG_V(DQMI_APP, ("%s: Entered - status %d, data len %lu, "
        "current %lu\n", fname, status, length, jget_context()));

    /* Print the received data in hexadecimal format */
    if (buf->vaddr)
    {
        DBG_HEX_DUMP(DQMI_APP, DL_EX_VERBOSE, buf->vaddr, length, 16);
    }

    if (status == UWE_OK)
    {
        jsafe_leave();
        net_rx_complete((qmi_ctx)->netdev_ctx, buf, length, NULL, NULL);
        jsafe_enter();
    }

    jdma_free(dma_handle);

    if (status == UWE_OK)
    {
        QmiAppRxSubmit((QMI_APP_CONTEXT *)app_ctx);
    }
}

/*******************************************************************************
 *
 *  Function Name : QmiAppSendDataCB
 *  Description   : Called from class driver upon completion of send_data.
 *
 *  Parameters    : app_ctx     - QMI application context.
 *                  buf         - buffer containing the sent data.
 *                  length      - data length
 *                  status      - completion status
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void QmiAppSendDataCB(uwh_cdc_app_h  app_ctx,
                            void        *priv,
                            mem_desc_h  buf,
                            uint32_t    length,
                            result_t    status)
{
    DECLARE_FNAME("QmiAppSendDataCB");

    DBG_V(DQMI_APP, ("%s: Entered - status %d, data len %lu,"
        " current %lu\n", fname, status, length, jget_context()));

    jsafe_leave();

    net_tx_complete(((QMI_APP_CONTEXT *)app_ctx)->netdev_ctx, priv, buf);

    jsafe_enter();
}

/* Network Driver Callback Functions Implementation */
/*******************************************************************************
 *
 *  Function Name : QMI_APP_Tx
 *  Description   : to transmit the data over QMI drivers.
 *
 *  Parameters    : app_ctx - QMI Application Context.
 *                  membuf  - hardware buffer
 *                  size    - size of data to be transmitted
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static result_t QMI_APP_Tx(app_ctx_h app_ctx, mem_desc_h membuf, uint32_t size,
    void *net_priv)
{
    result_t rc;
    QMI_APP_CONTEXT *qmi_ctx = (QMI_APP_CONTEXT *)app_ctx;
    DECLARE_FNAME("QMI_APP_Tx");

    DBG_V(DQMI_APP, ("%s: Entered - current [%lu]\n", fname, jget_context()));

    if (qmi_ctx->dev_state == QMI_ENABLED)
    {        
#ifdef CONFIG_JHOST_CDC_UTILS
        rc = qmi_ctx->ops->write_safe(qmi_ctx->dev_ctx, membuf, size, QmiAppSendDataCB,
        app_ctx, net_priv);  
#else
    jsafe_enter();
        rc = qmi_ctx->ops->write(qmi_ctx->dev_ctx, membuf, size, QmiAppSendDataCB,
        app_ctx, net_priv);       
    jsafe_leave();
#endif
    }
    else
    {    
        rc = UWE_STATE;
    }

    DBG_IF(rc)
        DBG_E(DQMI_APP, ("%s: cdc_send_data failed [%d]\n", fname, rc));

    return rc;
}


/*******************************************************************************
 *
 *  Function Name : QMI_APP_Suspend
 *  Description   : Suppend the QMI operations.
 *
 *  Parameters    : app_ctx - QMI Application Context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void QMI_APP_Suspend(app_ctx_h app_ctx)
{
    QMI_APP_CONTEXT *qmi_ctx = (QMI_APP_CONTEXT *)app_ctx;
    result_t rc;
    DECLARE_FNAME("QMI_APP_Suspend");

    DBG_X(DQMI_APP, ("%s: Entered\n", fname));

    jsafe_enter();
    rc = qmi_ctx->ops->suspend(qmi_ctx->dev_ctx);
    DBG_IF(rc)
        DBG_E(DQMI_APP, ("%s: suspend failed (%d)\n", fname, rc));
    jsafe_leave();
}

/*******************************************************************************
 *
 *  Function Name : QMI_APP_Resume
 *  Description   : to abort the current QMI data transmission.
 *
 *  Parameters    : app_ctx - QMI Application Context.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static result_t QMI_APP_Resume(app_ctx_h app_ctx)
{
    QMI_APP_CONTEXT *qmi_ctx = (QMI_APP_CONTEXT *)app_ctx;
    result_t rc;
    DECLARE_FNAME("QMI_APP_Resume");

    DBG_X(DQMI_APP, ("%s: Entered\n", fname));

    jsafe_enter();
    rc = qmi_ctx->ops->resume(qmi_ctx->dev_ctx);
    jsafe_leave();

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : QMI_APP_AbortTx
 *  Description   : to abort the current QMI data transmission.
 *
 *  Parameters    : app_ctx - QMI Application Context.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void QMI_APP_AbortTx(app_ctx_h app_ctx)
{
    result_t rc;
    QMI_APP_CONTEXT *qmi_ctx = (QMI_APP_CONTEXT *)app_ctx;
    DECLARE_FNAME("QMI_APP_AbortTx");

    DBG_X(DQMI_APP, ("%s: Entered\n", fname));

    jsafe_enter();

    rc = qmi_ctx->ops->disable(qmi_ctx->dev_ctx);
    if (rc == UWE_OK)
    {
      rc = qmi_ctx->ops->enable(qmi_ctx->dev_ctx);
    DBG_IF(rc)
    {
        DBG_E(DQMI_APP, ("%s: uwh_qmi_enable failed (%s)\n", fname,
            uwe_str(rc)));
    }
    }
    else
    {
        DBG_E(DQMI_APP, ("%s: uwh_qmi_disable failed (%s)\n", fname, uwe_str(rc)));
    }

    jsafe_leave();
}
/**********************************************************************************
 *  Function Name      :  MHCMWUAL_UsbEcmQmiAppNetDevSend
 *  Description        :  QMI wrapper function to be called to send data
 *                        
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int MHCMWUAL_UsbEcmQmiAppNetDevSend(char *data, int len,
    int flag)
{           
    int status = (int)UWE_OK;
    
    status = net_dev_send(data, len, flag);
    return(status);        
    
}
/**********************************************************************************
 *  Function Name      :  MHCMWUAL_UsbEcmQmiAppNetDevRecv
 *  Description        :  QMI wrapper function to be called to recieve data
 *                        
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int MHCMWUAL_UsbEcmQmiAppNetDevRecv(char **data, int *len,
    void ** buf_handle)
{
    int status = (int)UWE_OK;
    
    status = net_dev_recv(data, len, buf_handle);          
    return(status);
}
/**********************************************************************************
 *  Function Name      :  QMI_APP_net_dev_ioctl
 *  Description        :  QMI wrapper function to be called to refresh recieve pools
 *                        
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int QMI_APP_net_dev_ioctl(int flag, void *cmd,
    int cmd_len)
{  
    return (int)UWE_OK;
}
/**********************************************************************************
 *  Function Name      :  MHCMWUAL_UsbEcmQmiAppNetDevGetPhyAddr
 *  Description        :  QMI wrapper function to be called to get physical address
 *                        
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int MHCMWUAL_UsbEcmQmiAppNetDevGetPhyAddr(char *physicalAddress)
{
    int status = (int)UWE_OK;
    
    status = net_dev_get_phy_addr(physicalAddress);
    return(status);
}
/**********************************************************************************
 *  Function Name      :  MHCMWUAL_UsbEcmQmiAppNotifyDhcpStatus
 *  Description        :  QMI wrapper function to be called to notify DHCP status
 *                        
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
void MHCMWUAL_UsbEcmQmiAppNotifyDhcpStatus(void)
{
    net_dhcp_status();
}
/**********************************************************************************
 *  Function Name      :  MHCMWUAL_UsbEcmQmiAppCloseNetwork
 *  Description        :  Close the network
 *                        
 *  Arguments          :  none

 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void MHCMWUAL_UsbEcmQmiAppCloseNetwork(void)
{
    app_ctx_h app_ctx;
       
    /* Get the current device app_ctx handle */
    app_ctx = net_get_current_device_app_ctx_h();
    if(NULL != app_ctx)
    {
        QMI_APP_StopNetwork(app_ctx);
    }
}

