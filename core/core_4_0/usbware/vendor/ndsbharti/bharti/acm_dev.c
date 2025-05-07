/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <port/nds/includes.h>
#include "uw_host_cdc_acm.h"
#include "acm_dev.h"
#include "jos.h"
#include "TYPE.H"
#include "HDITYPE.H"
#include "HDIRS232.H"
#include "ucos.h"

#include "trsocket.h"

#define READ_BUFF_SIZE  64
#define WRITE_BUFF_SIZE 64


/* NDS predefined types */
typedef HDI_STATUS (*GetRxBuffer_fn)(uint8_t length,
    PACKET_TRANSFER_PARAMS *buffer_params_p);

typedef HDI_STATUS (*RxComplete_fn) (uint16_t num_bytes_transferred);

typedef struct {
    TAG         request_tag;
    uint8_t     event_qualifier;
} HDI_PL_RS232_TX_COMPLETE;

struct ucom_softc;

HDI_STATUS RMUX_NewRS232Device(uint32_t id, struct ucom_softc *connection);
HDI_STATUS RMUX_RS232DeviceRemoved(uint32_t id);

/* End of NDS types */

typedef struct rx_context_s {
    uint8_t             buff[READ_BUFF_SIZE];
    mem_desc_t          mem_desc;
} rx_context_t;

typedef struct tx_context_s {
    uint8_t             *os_buff;
    uint32_t            size;
    uint8_t             buff[WRITE_BUFF_SIZE];
    mem_desc_t          mem_desc;
    uint32_t            to_send;
    uint32_t            sent;
    TAG                 tag;
    uint8_t             qualifier;
} tx_context_t;

typedef struct ucom_softc {
    uwh_cdc_dev_h               dev;

    bool_t                      attached;
    uint32_t                    dev_id;

    jtask_h                     read_task;
    
    rx_context_t                rx;
    tx_context_t                tx;

    uwh_acm_line_coding_t       lc;
    uint16_t                    ctrlout;
    uint16_t                    ctrlin;

    /* Data for NDS specific purposes */

    GetRxBuffer_fn              cb_rx_get_buffer;
    RxComplete_fn               cb_rx_complete;
    OS_EVENT                    *tx_complete_queue;
    uint16_t                    tx_complete_task;
    uint32_t                    tx_complete_event;
} ucom_softc_t;

/*TODO: check if necessary as static */
static ucom_softc_t gsc;
static ucom_softc_t *sc;

static void read_task(void *data);
static result_t send(ucom_softc_t *sc);

static uint32_t g_dev_id = 0;

static result_t attach(uwh_cdc_dev_h dev_ctx, uint8_t capabilities,
    uwh_cdc_app_h *app_ctx)
{
    result_t rc = UWE_OK;
    HDI_STATUS h_err;

    DECLARE_FNAME("attach");

    DBG_V(DPORT_ACM, ("%s: Enter %x [capabilities: %x]\n", fname, dev_ctx,
        capabilities));

    sc = (ucom_softc_t *)jmalloc(sizeof(ucom_softc_t), M_ZERO);

    if (!sc)
    {
        DBG_E(DPORT_ACM, ("%s: Error allocating internal context\n", fname));
        return UWE_NOMEM;
    }

    sc->dev = dev_ctx;
    
    MEM_DESC_SET(&sc->rx.mem_desc, &sc->rx.buff, 0, NULL);
    MEM_DESC_SET(&sc->tx.mem_desc, &sc->tx.buff, 0, NULL);
    rc = jtask_init(&sc->read_task, TASK_CLASS_DRIVER);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error initializing read task, %d '%s'\n", rc,
            uwe_str(rc), fname));
        goto Error;
    }

    sc->dev_id = g_dev_id;
    
    sc->attached = 1;
    *app_ctx = (uwh_cdc_app_h)sc;

    jsafe_leave();
    h_err = RMUX_NewRS232Device(sc->dev_id, sc);
    jsafe_enter();

    if (h_err != OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error RMUX_NewRS232Device, %d\n", fname, h_err));
        rc = UWE_UNKNOWN;
        goto Error;
    }

    g_dev_id++;

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));

    return UWE_OK;

Error:

    *app_ctx = NULL;

    if (sc->read_task)
        jtask_uninit(sc->read_task);

    if (sc)
    {
        jfree(sc);
        sc = NULL;
    }

    return rc;
}

static void detach(uwh_cdc_app_h app_ctx)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;

    DECLARE_FNAME("detach");

    if (!sc)
        return;

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    sc->attached = 0;
    jsafe_leave();
    RMUX_RS232DeviceRemoved(sc->dev_id);
    jsafe_enter();

    uwh_acm_disable(sc->dev);

    if (sc->read_task)
        jtask_uninit(sc->read_task);

            jfree(sc);

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static uwh_acm_callbacks_t acm_handle_cb = {
    attach,
    detach,
    NULL,
    NULL,
    NULL
};

result_t acm_dev_init(void)
{
    result_t rc;
    DECLARE_FNAME("acm_dev_init");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    rc = uwh_acm_register(&acm_handle_cb);

    if(rc)
    {
        DBG_E(DPORT_ACM, ("%s: Failed to register ACM driver %s\n", fname,
            uwe_str(rc)));

        return rc;
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));

    return UWE_OK;
}

void acm_dev_uninit(void)
{
    DECLARE_FNAME("acm_dev_uninit");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    uwh_acm_unregister();

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static void read_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;
    HDI_STATUS h_err;
    PACKET_TRANSFER_PARAMS rx_params;
    uint32_t copy_len;

    DECLARE_FNAME("read_done");

    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    if (!sc->attached)
        return;

    if (status != UWE_OK)
    {
        DBG_W(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status,
            uwe_str(status)));

        goto Resubmit;
    }

    if (!act_len)
    {
        DBG_W(DPORT_ACM, ("%s: Receive zero length\n", fname));
        goto Resubmit;
    }

#ifdef DEBUG
    /* For internal testing */
    {
        int_t i;

        for(i = 0; i < act_len; i++)
            os_printf("%c", sc->rx.buff[i]);
    }
#endif

    if (!sc->cb_rx_get_buffer || !sc->cb_rx_complete)
    {
        DBG_W(DPORT_ACM, ("%s: Zero callback(s), cb_rx_get_buffer = %p, "
            "sc->cb_rx_complete = %p\n", fname, sc->cb_rx_get_buffer,
            sc->cb_rx_complete));

        goto Resubmit;
    }
    
    jsafe_leave();
    h_err = sc->cb_rx_get_buffer(READ_BUFF_SIZE, &rx_params);
    jsafe_enter();

    if (h_err != OK)
    {
        DBG_E(DPORT_ACM, ("%s: CORERequestRS232RxDataBuffer fail\n", fname));
        goto Resubmit;
    }

    if (act_len < rx_params.main_transfer_size)
        copy_len = act_len;
    else
        copy_len = rx_params.main_transfer_size;

    j_memcpy(rx_params.write_p, sc->rx.buff, copy_len);

    if (copy_len < act_len && rx_params.additional_transfer_size)
    {
        j_memcpy(rx_params.buffer_start_p, sc->rx.buff + copy_len,
            act_len - copy_len);
    }

    jsafe_leave();
    h_err = sc->cb_rx_complete(act_len);
    jsafe_enter();

    if (h_err != OK)
        DBG_E(DPORT_ACM, ("%s: CORERS232RxDataTransferred fail\n", fname));

Resubmit:

    jtask_schedule(sc->read_task, 0, read_task, sc);

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static void send_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;
    HDI_PL_RS232_TX_COMPLETE report;

    DECLARE_FNAME("send_done");

    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    if (!sc->attached)
    {
        DBG_E(DPORT_ACM, ("%s: No device\n", fname));
        goto Notify;
    }

    if (status != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status, 
            uwe_str(status)));

        goto Notify;
    }

    DBG_IF(!act_len)
        DBG_E(DPORT_ACM, ("%s: Receive zero length\n", fname));

    sc->tx.sent += act_len;

    if (sc->tx.sent >= sc->tx.size)
        goto Notify;

    status = send(sc);

    if (status != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status, 
            uwe_str(status)));

        goto Notify;
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));

    return;

Notify:

    report.request_tag = sc->tx.tag;
    report.event_qualifier = sc->tx.qualifier;

    jsafe_leave();
    OSQEasyPost(&report, sizeof(report), sc->tx_complete_queue, OSGetTaskID(),
        sc->tx_complete_task, sc->tx_complete_event);
    jsafe_enter();

    DBG_I(DPORT_ACM, ("%s: Transfer of %d bytes finished with status %d (%s)\n",
        fname, sc->tx.size, status, uwe_str(status)));
}

static result_t send(ucom_softc_t *sc)
{
    result_t rc;
    DECLARE_FNAME("send");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc->attached)
    {
        DBG_E(DPORT_ACM, ("%s: No device\n", fname));
        return UWE_NODEV;
    }

    sc->tx.to_send = sc->tx.size - sc->tx.sent;

    if (!sc->tx.to_send)
    {
        DBG_E(DPORT_ACM, ("%s: Zero length\n", fname));
        return UWE_INVAL;
    }

    if (sc->tx.to_send > WRITE_BUFF_SIZE)
        sc->tx.to_send = WRITE_BUFF_SIZE;

    if (!(sc->tx.to_send % 16))
        sc->tx.to_send -= 2;

    j_memcpy(sc->tx.buff, &sc->tx.os_buff[sc->tx.sent], sc->tx.to_send);

    DBG_I(DPORT_ACM, ("%s: Sending %d bytes\n", fname, sc->tx.to_send));

    rc = cdc_data_send(sc->dev, &sc->tx.mem_desc, sc->tx.to_send, send_done, sc,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, rc, uwe_str(rc)));
        return rc;
    }

    DBG_V(DPORT_ACM, ("%s: OK\n", fname));
    return UWE_OK;
}

static void read_task(void *data)
{
    ucom_softc_t *sc = (ucom_softc_t *)data;
    DECLARE_FNAME("read_task");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc->attached)
        return;

    cdc_data_get(sc->dev, &sc->rx.mem_desc, READ_BUFF_SIZE, read_done, sc,
        NULL);

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static result_t setup_port(ucom_softc_t *sc)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("setup_port");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    rc = uwh_acm_set_control_line_state(sc->dev, sc->ctrlout, NULL, NULL);

    if (rc)
        goto Exit;

    rc = uwh_acm_set_line_coding(sc->dev, &sc->lc, NULL, NULL);

Exit:

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));

    return rc;
}

/*****************************************************************************/
/* NDS Predefined API                                                        */
/*****************************************************************************/

#define CRTSCTS         0x0001          /* RTS/CTS full-duplex flow control */

static const uint32_t hdi_baud_rates[] = {
     110, 300, 600, 1200, 1800, 2400, 3600, 4800, 7200, 9600, 14400, 19200,
     28800, 38400, 57600, 76800, 115200 };

HDI_STATUS USB_ConfigureRS232Device(struct ucom_softc *sc,
    LOW_SPEED_BAUD_RATES baud_rate, FLOW_CONTROL_METHODS flow_control,
    GetRxBuffer_fn rxGetBuffer_fn, RxComplete_fn rxComplete_fn,
    OS_EVENT *txCompleteQueue, UBYTE txCompleteTask, ULONG txCompleteEvent)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("USB_ConfigureRS232Device");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    DBG_I(DPORT_ACM, ("%s: BR = %d, FC = %d, GetRxBuffer_fn = %p, "
        "RxComplete_fn = %p, txCompleteQueue = %p, txCompleteTask = %02X, "
        "txCompleteEvent = %d\n", fname, baud_rate, flow_control,
        rxGetBuffer_fn, rxComplete_fn, txCompleteQueue, txCompleteTask,
        txCompleteEvent));

    jsafe_enter();

    if (!sc->attached)
    {
        rc = UWE_NODEV;
        goto Exit;
    }

    sc->lc.dte_rate = hdi_baud_rates[baud_rate];
    sc->lc.char_format = UWH_ACM_LC_1_STOP_BITS;
    sc->lc.parity_type = UWH_ACM_LC_PARITY_NONE;
    sc->lc.data_bits = UWH_ACM_LC_DATA_8_BITS;

    sc->ctrlout = ((flow_control == HW_FLOW_CONTROL) ? CRTSCTS : 0);

    DBG_I(DPORT_ACM, ("%s: Baud rate %d 8N1, fc 0x%04x\n", fname,
        sc->lc.dte_rate, sc->ctrlout));

    sc->cb_rx_get_buffer = rxGetBuffer_fn;
    sc->cb_rx_complete = rxComplete_fn;
    sc->tx_complete_queue = txCompleteQueue;
    sc->tx_complete_task = txCompleteTask;
    sc->tx_complete_event = txCompleteEvent;

    rc = uwh_acm_enable(sc->dev);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error Enabling device %s\n", fname,
            uwe_str(rc)));

        goto Exit;
    }

    rc = setup_port(sc);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error Setting Up the Port %s\n", fname,
            uwe_str(rc)));

        goto Exit;
    }

    jtask_schedule(sc->read_task, 0, read_task, sc);

Exit:

    jsafe_leave();

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    
    return ((rc == UWE_OK) ? OK : NOT_OK);
}

HDI_STATUS USB_SetRS232BaudRate(struct ucom_softc *sc,
    LOW_SPEED_BAUD_RATES baud_rate)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("USB_SetRS232BaudRate");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    jsafe_enter();

    if (!sc->attached)
    {
        rc = UWE_NODEV;
        goto Exit;
    }

    sc->lc.dte_rate = hdi_baud_rates[baud_rate];

    DBG_I(DPORT_ACM, ("%s: Baud rate %d 8N1, fc 0x%04x\n", fname,
        sc->lc.dte_rate, sc->ctrlout));

    rc = setup_port(sc);

Exit:

    jsafe_leave();

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    
    return ((rc == UWE_OK) ? OK : NOT_OK);
}

HDI_STATUS USB_SetRS232FlowControl(struct ucom_softc *sc, 
    FLOW_CONTROL_METHODS flow_control)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("USB_SetRS232FlowControl");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    jsafe_enter();

    if (!sc->attached)
    {
        rc = UWE_NODEV;
        goto Exit;
    }

    sc->ctrlout = ((flow_control == HW_FLOW_CONTROL) ? CRTSCTS : 0);

    DBG_I(DPORT_ACM, ("%s: Baud rate %d 8N1, fc 0x%04x\n", fname,
        sc->lc.dte_rate, sc->ctrlout));
    
    rc = setup_port(sc);

Exit:

    jsafe_leave();

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    
    return ((rc == UWE_OK) ? OK : NOT_OK);
}

HDI_STATUS USB_RequestRS232Tx(struct ucom_softc *sc, UBYTE *buffer_p, 
    USHORT num_bytes, TAG request_tag, UBYTE event_qualifier)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("USB_RequestRS232Tx");

    DBG_V(DPORT_ACM, ("%s: Enter, bytes %d\n", fname, num_bytes));

    jsafe_enter();

    if (!sc->attached)
    {
        rc = UWE_NODEV;
        goto Exit;
    }

    sc->tx.to_send = 0;
    sc->tx.sent = 0;
    sc->tx.os_buff = (uint8_t *)buffer_p;
    sc->tx.size = num_bytes;
    sc->tx.tag = request_tag;
    sc->tx.qualifier = event_qualifier;

    rc = send(sc);

Exit:

    jsafe_leave();

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    
    return ((rc == UWE_OK) ? OK : NOT_OK);
}

HDI_STATUS USB_CancelRS232Tx(struct ucom_softc *sc)
{
    DECLARE_FNAME("USB_CancelRS232Tx");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    DBG_V(DPORT_ACM, ("%s: OK\n", fname));
    
    return OK;
}

HDI_STATUS RMUX_NewRS232Device(uint32_t id, struct ucom_softc *connection)

{
 /* Copy sc into global sc */
	memcpy(&gsc, connection, sizeof(ucom_softc_t));
	return OK;
}

HDI_STATUS RMUX_RS232DeviceRemoved(uint32_t id)

{
/* Clear the global sc */
	memset(&gsc, 0, sizeof(ucom_softc_t));
	return OK;
}

HDI_STATUS USB_Extn_Pstn_RequestRS232Tx(UBYTE *buffer_p, USHORT num_bytes,
    TAG request_tag, UBYTE event_qualifier)
{
	HDI_STATUS status;

	status = USB_RequestRS232Tx(sc, buffer_p, num_bytes, request_tag,
            event_qualifier);
	return status;
}

HDI_STATUS USB_Extn_Pstn_SetRS232BaudRate(LOW_SPEED_BAUD_RATES baud_rate)
{
	HDI_STATUS status;
	status = USB_SetRS232BaudRate(sc, baud_rate);
	return status;
}

HDI_STATUS USB_Extn_Pstn_ConfigureRS232Device(LOW_SPEED_BAUD_RATES baud_rate, 
												FLOW_CONTROL_METHODS flow_control,
											    GetRxBuffer_fn rxGetBuffer_fn, 
											    RxComplete_fn rxComplete_fn,
											    OS_EVENT *txCompleteQueue, 
											    UBYTE txCompleteTask, 
											    ULONG txCompleteEvent)
{
	HDI_STATUS status;

        status = USB_ConfigureRS232Device(sc, baud_rate, flow_control,
            rxGetBuffer_fn, 
									rxComplete_fn, txCompleteQueue, txCompleteTask, 
									txCompleteEvent);

	return status;									
}

HDI_STATUS USB_Extn_Pstn_SetRS232FlowControl(FLOW_CONTROL_METHODS flow_control)
{
	HDI_STATUS status;
	status = USB_SetRS232FlowControl(sc, flow_control);
	return status;
}

