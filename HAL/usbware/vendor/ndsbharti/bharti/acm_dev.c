/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  ACM device configuration
*  File Name           :  acm_dev.c
*  Author              :  Thangarasu K
*  Originated          :  01Aug2011
*
*  Description         :  This allows to send/receive data to acm device,
*                         configure acm device and handle attach/detach 
*                         notification from the acm device.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   thangarasuk  $$Date:   July 25 2011 15:54:34  $
*
******************************************************************************/
#include <port/nds/includes.h>
#include "uw_host_cdc_acm.h"
#include "acm_dev.h"
#include "jos.h"
#include "TYPE.H"
#include "HDITYPE.H"
#include "HDIRS232.H"
#include "hdirs232.h"
#include "ucos.h"

#include "trsocket.h"
#include "uw_host_devmon.h"
#include "uw_osw_pnp.h"

#include <jclass/jcdc/jcdc_general.h>
#include <dev/usb/usbdevs.h>

#include <jclass/jcdc/jcdc_acm.h>

#include "type.h"
#include "apitype.h"

#define READ_BUFF_SIZE  64
#define WRITE_BUFF_SIZE 64

#define TX_MODE_COMMAND 1
#define TX_MODE_DATA    0

#define RX_RESPONSE_EXPECTED        1
#define RX_RESPONSE_NOT_EXPECTED    0


#define MAX_RESPONSE_LENGTH    50


/* NDS predefined types */
typedef HDI_STATUS (*GetRxBuffer_fn)(uint8_t length,
    PACKET_TRANSFER_PARAMS *buffer_params_p);

typedef HDI_STATUS (*RxComplete_fn) (uint16_t num_bytes_transferred);


typedef HDI_STATUS (*CmdComplete_fn) (int status, void *command_param);
OS_EVENT    *command_send_sem = NULL;

uint8_t response_data[MAX_RESPONSE_LENGTH];


typedef HDI_STATUS (*TxComplete_fn)(TAG request_tag, uint8_t event_qualifier);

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

    GetRxBuffer_fn              cb_rx_get_buffer;   /* Call back func to get Core buffer */
    RxComplete_fn               cb_rx_complete;     /* Call back func to inform core the receive completion */
    TxComplete_fn               cb_tx_completed;    /* Call back func to inform core the tranfer completion */
    uint32_t                    op_mode;

    uint32_t                    response_length;
    uint8_t                     *response;
    uint32_t                    exp_response_length;
    uint8_t                     respose_expected;
} ucom_softc_t;

typedef struct command_param
{
    UBYTE          command_id;
    UBYTE          *input_command;
    USHORT         in_data_length;
    UBYTE          *exp_response;
    USHORT         response_length;
    CmdComplete_fn cmdcomplete_func;
    UBYTE          *act_response;
    USHORT         act_response_length;
} COMMAND_PARAM;


/*TODO: check if necessary as static */
static ucom_softc_t gsc;
static ucom_softc_t *sc;

static void read_task(void *data);
static result_t send(ucom_softc_t *sc);

static void read_cmd_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status);
static void send_cmd_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status);

typedef void *desc_h;
extern STATUS FillCoreDeviceDesc(desc_h dev_h, OSW_PNP_DEV_INFO *pnp_dev);

static STATUS NotifyPnPDeviceStatusToCore(ucom_softc_t *softc, OSW_PNP_DEV_EVENT pnp_status);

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

    /* Notification of the status to core */
    rc = NotifyPnPDeviceStatusToCore(sc, OSW_PNP_DEV_PLUGGED);
    if(rc != UWE_OK)
    {
        DBG_V(DPORT_ACM,("%s NotifyPnPDeviceStatusToCore Failed with %d \n", fname, rc));
        goto Error;
    }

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
    result_t rc = UWE_OK;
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

    /* Notification of the status to core */
    rc = NotifyPnPDeviceStatusToCore(sc, OSW_PNP_DEV_UNPLUGGED);
    if(rc != UWE_OK)
    {
        DBG_V(DPORT_ACM,("%s: NotifyPnPDeviceStatusToCore Failed with %d \n",fname, rc));
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static void net_connection(uwh_cdc_app_h app_ctx, 
    bool_t connection_status)
{
    DECLARE_FNAME("net_connection");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}
static void response_available(uwh_cdc_app_h app_ctx)
{
    DECLARE_FNAME("response_available");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}
static void serial_state(uwh_cdc_app_h app_ctx,
    uint16_t serial_state)
{
    DECLARE_FNAME("serial_state");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static uwh_acm_callbacks_t acm_handle_cb = {
    attach,
    detach,
    net_connection,
    response_available,
    serial_state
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

    if(!sc)
       return;
    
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

#if 0 //def DEBUG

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

    if (!sc)
    {
        DBG_E(DPORT_ACM, ("%s: No device\n", fname));
        return;
    } 
    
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

    if(NULL != sc->cb_tx_completed)
    {
        sc->cb_tx_completed(sc->tx.tag,sc->tx.qualifier);
    }

    jsafe_enter();

    DBG_I(DPORT_ACM, ("%s: Transfer of %d bytes finished with status %d (%s)\n",
        fname, sc->tx.size, status, uwe_str(status)));
}

static result_t send(ucom_softc_t *sc)
{
    result_t rc;
    DECLARE_FNAME("send");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc)
    {
        DBG_E(DPORT_ACM, ("%s: No device\n", fname));
        return UWE_NODEV;
    }
    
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

    if(TX_MODE_COMMAND == sc->op_mode)
    {
        rc = cdc_data_send(sc->dev, &sc->tx.mem_desc, sc->tx.to_send, send_cmd_done, sc,
        NULL);
    }
    else
    {
        rc = cdc_data_send(sc->dev, &sc->tx.mem_desc, sc->tx.to_send, send_done, sc,
            NULL);
    }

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
    result_t rc;
    ucom_softc_t *sc = (ucom_softc_t *)data;
    DECLARE_FNAME("read_task");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc)
        return;
    
    if (!sc->attached)
        return;

    if(TX_MODE_COMMAND == sc->op_mode)
    {
        rc = cdc_data_get(sc->dev, &sc->rx.mem_desc, READ_BUFF_SIZE, read_cmd_done, sc,
            NULL);
    }
    else
    {
        rc = cdc_data_get(sc->dev, &sc->rx.mem_desc, READ_BUFF_SIZE, read_done, sc,
        NULL);
    }

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: cdc_data_get failure %s\n", fname,
            uwe_str(rc)));
    }

    DBG_V(DPORT_ACM, ("%s: Done\n", fname));
}

static result_t setup_port(ucom_softc_t *sc)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("setup_port");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc)
        return UWE_INVAL;
    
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
    TxComplete_fn txComplete_fn)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("USB_ConfigureRS232Device");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    DBG_I(DPORT_ACM, ("%s: BR = %d, FC = %d, GetRxBuffer_fn = %p, "
        "RxComplete_fn = %p, txComplete_fn = %p\n", fname, baud_rate, flow_control,
        rxGetBuffer_fn, rxComplete_fn, txComplete_fn));

    jsafe_enter();

    if (!sc)
    {
        rc = UWE_INVAL;
        goto Exit;
    }
    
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
    sc->cb_tx_completed = txComplete_fn;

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

    if (!sc)
    {
        rc = UWE_INVAL;
        goto Exit;
    }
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

    if (!sc)
    {
        rc = UWE_INVAL;
        goto Exit;
    }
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

    if (!sc)
    {
        rc = UWE_INVAL;
        goto Exit;
    }
    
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

HDI_STATUS USB_Extn_Pstn_RequestRS232Tx(UBYTE *buffer_p, USHORT num_bytes,TAG request_tag, UBYTE event_qualifier)
{
	HDI_STATUS status;
	status = USB_RequestRS232Tx(sc, buffer_p, num_bytes, request_tag, event_qualifier);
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
											    TxComplete_fn txComplete_fn)
{
	HDI_STATUS status;
    status = USB_ConfigureRS232Device(sc, baud_rate, flow_control,rxGetBuffer_fn, 
								rxComplete_fn, txComplete_fn);
	return status;									
}

HDI_STATUS USB_Extn_Pstn_SetRS232FlowControl(FLOW_CONTROL_METHODS flow_control)
{
	HDI_STATUS status;
	status = USB_SetRS232FlowControl(sc, flow_control);
	return status;
}


static void send_cmd_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;

    DECLARE_FNAME("send_cmd_done");

    if (!sc)
    {
        return;
    }
    
    sc->tx.sent += act_len;

    DBG_I(DPORT_ACM, ("%s: Transfer of %d bytes finished with status %d (%s)\n",
        fname, sc->tx.size, status, uwe_str(status)));
}

static void read_cmd_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;
    HDI_STATUS h_err;
    PACKET_TRANSFER_PARAMS rx_params;
    uint32_t copy_len;

    DECLARE_FNAME("read_cmd_done");

    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    if (!sc)
        return;
    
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

    /* Checking if the response is expected*/
    if(RX_RESPONSE_EXPECTED == sc->respose_expected) 
    {
        int temp = act_len;

        DBG_V(DPORT_ACM, ("%s: got some response\n", fname));

        if(NULL != strstr(&sc->rx.buff[0],"RSSI")) 
        {
            DBG_V(DPORT_ACM, ("%s: got RSSILVL or CRSSI response\n", fname));
            goto Resubmit;
        }

        if((sc->response_length + act_len) > MAX_RESPONSE_LENGTH)
        {
            DBG_V(DPORT_ACM, ("%s: Response is more than maximum expected\n", fname));
            temp = ((sc->response_length + act_len) - MAX_RESPONSE_LENGTH);
        }

        /* Get the response */
        memcpy(&response_data[sc->response_length],&sc->rx.buff[0],temp);
        sc->response_length = sc->response_length + temp;
        if(sc->response_length >= sc->exp_response_length)
        {
            /* Post the semaphore to intimate that response is received */
            OSSemPost(command_send_sem);
        }
    }

Resubmit:

    jtask_schedule(sc->read_task, 0, read_task, sc);

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}


/*******************************************************************************
 *
 *  Function Name : USBCDMA_Configure
 *  Description   : Configuration of USB CDMA
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS USBCDMA_Configure(
    LOW_SPEED_BAUD_RATES baud_rate, 
	FLOW_CONTROL_METHODS flow_control,
	GetRxBuffer_fn rxGetBuffer_fn, 
	RxComplete_fn rxComplete_fn,
    TxComplete_fn txComplete_fn)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("USBCDMA_Configure");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    DBG_I(DPORT_ACM, ("%s: BR = %d, FC = %d, GetRxBuffer_fn = %p, "
        "RxComplete_fn = %p, txComplete_fn = %p\n", 
        fname, baud_rate, flow_control,
        rxGetBuffer_fn, rxComplete_fn, txComplete_fn));

    jsafe_enter();

    if (!sc)
    {
        rc = UWE_INVAL;
        goto Exit;
    }
    if (!sc->attached)
    {
        rc = UWE_NODEV;
        goto Exit;
    }

    /* Update global with configured values */
    sc->lc.dte_rate = hdi_baud_rates[baud_rate];
    sc->lc.char_format = UWH_ACM_LC_1_STOP_BITS;
    sc->lc.parity_type = UWH_ACM_LC_PARITY_NONE;
    sc->lc.data_bits = UWH_ACM_LC_DATA_8_BITS;

    sc->ctrlout = ((flow_control == HW_FLOW_CONTROL) ? CRTSCTS : 0);

    DBG_I(DPORT_ACM, ("%s: Baud rate %d 8N1, fc 0x%04x\n", fname,
        sc->lc.dte_rate, sc->ctrlout));

    sc->cb_rx_get_buffer = rxGetBuffer_fn;
    sc->cb_rx_complete = rxComplete_fn;
    sc->cb_tx_completed = txComplete_fn;

    rc = uwh_acm_enable(sc->dev);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error Enabling device %s\n", fname,
            uwe_str(rc)));

        goto Exit;
    }

    /* Setup port */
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

/*******************************************************************************
 *
 *  Function Name : USBCDMA_RequestTx
 *  Description   : Transfer data to USB CDMA
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS USBCDMA_RequestTx(
    UBYTE *buffer_p, 
    USHORT num_bytes,
    TAG request_tag,
    UBYTE event_qualifier)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("USBCDMA_RequestTx");

    DBG_V(DPORT_ACM, ("%s: Enter, bytes %d\n", fname, num_bytes));

    jsafe_enter();

    do
    {
        if (!sc)
        {
            rc = UWE_INVAL;
            break;
        }
        if (!sc->attached)
        {
            rc = UWE_NODEV;
            break;
        }

        sc->tx.to_send = 0;
        sc->tx.sent = 0;
        sc->tx.os_buff = (uint8_t *)buffer_p;
        sc->tx.size = num_bytes;
        sc->tx.tag = request_tag;
        sc->tx.qualifier = event_qualifier;

        sc->op_mode = TX_MODE_DATA;

        rc = send(sc);
    }
    while(0);

    jsafe_leave();

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    
    return ((rc == UWE_OK) ? OK : NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : NotifyPnPDeviceStatusToCore
 *  Description   : Notify the attach/detach status to core
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS NotifyPnPDeviceStatusToCore(ucom_softc_t *softc, OSW_PNP_DEV_EVENT pnp_status)
{
    result_t rc = UWE_OK;
    devmon_dev_desc_t  desc;
    OSW_PNP_DEV_INFO core_device_desc = {0};
    uwh_cdc_dev_h dev_ctx;
    jcdc_acm_softc_t *acm_sc;
    jcdc_dev_softc_t cdc_sc;

    DECLARE_FNAME("NotifyPnPDeviceStatusToCore");
    do
    {
        if (!softc)
        {
            rc = UWE_INVAL;
            break;
        }
        dev_ctx = softc->dev;
        if(!dev_ctx)
        {
            rc = UWE_INVAL;
            break;
        }
        acm_sc = (jcdc_acm_softc_t *)dev_ctx;
        cdc_sc = acm_sc->cdc_sc;
    /* Get the device descriptor information */
    rc = devmon_get_dev_desc((mdev_t)(cdc_sc.device),&desc);
        if(rc != UWE_OK)
    {
            DBG_V(DPORT_ACM,("devmon_get_dev_desc Failed with %d \n",rc));
            break;
        }
        DBG_V(DPORT_ACM,(
            "devmon_get_dev_desc vendor_id :0x%X \n product_id:0x%X \n device_class:0x%X \n subclass:0x%X \n protocol:0x%X \n device_name:%s[%s] \n speed,port,power[%d,%d,%d]\n",
            desc.vendor,desc.product,desc.dev_class,desc.subclass,desc.protocol,desc.name,desc.desc,desc.speed,desc.port,desc.power));

        /* If the device attached is USB CDMA dongle, notify to core */
        if((USB_VENDOR_HUAWEI == desc.vendor) && (USB_PRODUCT_HUAWEI_PHOTON_ACM == desc.product))
        {
            if(OSW_PNP_DEV_PLUGGED == pnp_status)
            {
                DBG_V(DPORT_ACM,("%s: USB CDMA device is attached\n",fname));

                /* USB CDMA specific configuraiton */
                softc->op_mode = TX_MODE_COMMAND;
                softc->respose_expected = RX_RESPONSE_NOT_EXPECTED;
                command_send_sem    = OSSemCreate(0);
            }
            else
            {
                DBG_V(DPORT_ACM,("%s: USB CDMA device is detached\n",fname));
            }
            
            /* Fill the core's device descriptors */
            rc = FillCoreDeviceDesc(&desc,&core_device_desc);
            if(rc != UWE_OK)
            {
                DBG_V(DPORT_ACM,("FillCoreDeviceDesc Failed with %d \n",rc));
            }

            /* Device class needs to be checked */
            core_device_desc.bus.usb.device_class = 0xFF;

            /* Notify to Core the status */
            rc = MHCMWIF_NotifyPnPDeviceStatus(USB_SUB_DEVICE_TYPE_CDMA_MODEM, 0, pnp_status, &core_device_desc);
            if(rc != UWE_OK)
            {
                DBG_V(DPORT_ACM,("MHCMWIF_NotifyPnPDeviceStatus Failed with %d \n",rc));
            }
        }
        else
        {
            /* Other than USB CDMA device */
            if(OSW_PNP_DEV_PLUGGED == pnp_status)
            {
                DBG_V(DPORT_ACM,("%s: ACM device is attached\n",fname));
                softc->op_mode = TX_MODE_DATA;
            }
            else
            {
                DBG_V(DPORT_ACM,("%s: ACM device is detached\n",fname));
            }
        }

    }while(FALSE);
    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    return rc;
}


/*******************************************************************************
 *
 *  Function Name : USBCDMA_SendCommand
 *  Description   : Send AT command to USB CDMA modem.
 *                  If the expected response length is non-zero, wait for response.
 *                  If the callback fuction is non-NULL, invoke the function.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
int USBCDMA_SendCommand(COMMAND_PARAM *command_param)
{
    result_t rc = UWE_OK;
    UBYTE sem_err = OS_NO_ERR;
    int tag_val = 0x11;
    TAG request_tag = (TAG)tag_val;
    UBYTE event_qualifier = 0x22;

    DECLARE_FNAME("USBCDMA_SendCommand");

    DBG_V(DPORT_ACM, ("%s: Enter, bytes %d\n", fname, command_param->in_data_length));

    jsafe_enter();

    do
    {
        if (!sc)
        {
            rc = UWE_INVAL;
            break;
        }
        /* If the device is not attached, return error */
        if (!sc->attached)
        {
            rc = UWE_NODEV;
            break;
        }

        /* Fill the transfer related information */
        sc->tx.to_send = 0;
        sc->tx.sent = 0;
        sc->tx.os_buff = (uint8_t *)command_param->input_command;
        sc->tx.size = command_param->in_data_length;
        sc->tx.tag = request_tag;
        sc->tx.qualifier = event_qualifier;

        sc->op_mode = TX_MODE_COMMAND;
        sc->exp_response_length = command_param->response_length;
        sc->response_length = 0;
        sc->response = (uint8_t *)&response_data;
        sc->respose_expected = RX_RESPONSE_NOT_EXPECTED;

        /* exp_response_length is used for checking the response */
        if((sc->exp_response_length > 0) && (NULL != command_param->cmdcomplete_func))
        {
            sc->respose_expected = RX_RESPONSE_EXPECTED;
        }

        /* Sending the AT command */
        rc = send(sc);
        DBG_V(DPORT_ACM, ("%s: send is done\n", fname));
        
    }while(0);

    jsafe_leave();

    {
        /* Only if the response is expected to be checked, wait for the response */
        if((UWE_OK == rc) && (RX_RESPONSE_EXPECTED == sc->respose_expected))
        {
            DBG_V(DPORT_ACM, ("%s: waiting for response\n", fname));

            /* Waiting on semaphore for response */
            OSSemPend(command_send_sem, (3 * 100), &sem_err);
            if(sem_err == OS_NO_ERR)
            {
                DBG_V(DPORT_ACM, ("%s: got response\n", fname));
                rc = UWE_OK;
            }
            else
            {
                DBG_V(DPORT_ACM, ("%s: timeout\n", fname));
                rc = UWE_TIMEDOUT;
            }

            command_param->act_response = (uint8_t *)&response_data;
            command_param->act_response_length = sc->response_length;

            /* Callback function is invoked */
            DBG_V(DPORT_ACM, ("%s: callback function is called\n", fname));
            rc = command_param->cmdcomplete_func(rc, (void *)command_param);
            sc->respose_expected = RX_RESPONSE_NOT_EXPECTED;
        }
        else
        {
            DBG_V(DPORT_ACM, ("%s: Send failed %d\n", fname, rc));
        }
    }


    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));

    return ((rc == UWE_OK) ? OK : NOT_OK);
}


