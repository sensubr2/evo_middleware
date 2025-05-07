/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"
#include <uw_host_cdc_acm.h>
#include "acm_dev.h"
#include <jos.h>
#include <TYPE.H>
#include <HDITYPE.H>
#include <HDIRS232.H>
#include <ucos.h>

#define GLOBAL_BUFFER_SIZE  8192
#define READ_MAX_SIZE       512


static uint8_t g_buff[GLOBAL_BUFFER_SIZE];
static uint32_t read_index = 0;
static uint32_t write_index = 0;

/* NDS predefined types */
typedef HDI_STATUS (*GetRxBuffer_fn)(uint8_t length,
    PACKET_TRANSFER_PARAMS *buffer_params_p);

typedef HDI_STATUS (*RxComplete_fn) (uint16_t num_bytes_transferred);

struct ucom_softc;

HDI_STATUS RMUX_NewRS232Device(uint32_t id, struct ucom_softc *connection);
HDI_STATUS RMUX_RS232DeviceRemoved(uint32_t id);

/* End of NDS types */

typedef struct ucom_softc {
    uwh_cdc_dev_h               dev;

    uint8_t                     attached;

    uint8_t                     rx_buff[READ_MAX_SIZE];
    mem_desc_t                  rx_mem_desc;
    jtask_h                     read_task;

    mem_desc_t                  tx_mem_desc;
    jtask_h                     write_task;
    
    uwh_acm_line_coding_t       lc;
    uint16_t                    ctrlout;
    uint16_t                    ctrlin;
} ucom_softc_t;

static void read_task(void *data);
static void write_task(void *data);

static void send_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;

    DECLARE_FNAME("send_done");

    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    if (!sc->attached)
    {
        DBG_E(DPORT_ACM, ("%s: No device\n", fname));
        return;
    }

    if (status != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status, 
            uwe_str(status)));

        goto Resubmit;
    }

    write_index += act_len;

    if (write_index >= GLOBAL_BUFFER_SIZE)
    {
        DBG_I(DPORT_ACM, ("%s: write_index = %d >= %d, reset to 0\n",
            fname, read_index, GLOBAL_BUFFER_SIZE));

        write_index = 0;
    }

Resubmit:

    if (write_index != read_index)
        jtask_schedule(sc->write_task, 0, write_task, sc);

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static void write_task(void *data)
{
    ucom_softc_t *sc = (ucom_softc_t *)data;
    uint32_t write_count;
    result_t rc;

    DECLARE_FNAME("write_task");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc->attached)
        return;

    if (write_index == read_index)
        return;

    if (write_index > read_index)
        write_count = GLOBAL_BUFFER_SIZE - write_index;
    else
        write_count = read_index - write_index;

    /* Temporary fix Zero Packet problem */

    if (!(write_count % 16))
        write_count -= 2;

    MEM_DESC_SET(&sc->tx_mem_desc, &g_buff[write_index], 0, NULL);

    rc = cdc_data_send(sc->dev, &sc->tx_mem_desc, write_count, send_done, sc,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, rc, uwe_str(rc)));
        return;
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static void read_done(uwh_cdc_app_h app_ctx, void *app_priv, mem_desc_h buffer,
    uint32_t act_len, result_t status)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;
    uint32_t to_copy;
    uint32_t tail_count;
    uint32_t copy_index;

    DECLARE_FNAME("read_done");

    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    if (!sc->attached)
        return;

    if (status != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status,
            uwe_str(status)));

        goto Resubmit;
    }

    if (!act_len)
    {
        DBG_W(DPORT_ACM, ("%s: Receive zero length\n", fname));
        goto Resubmit;
    }

    to_copy = act_len;
    tail_count = GLOBAL_BUFFER_SIZE - read_index;

    if (to_copy >= tail_count)
    {
        DBG_I(DPORT_ACM, ("%s: read_index = %d, tail_count = %d, "
            "to_copy = %d\n", fname, read_index, tail_count, to_copy));

        j_memcpy(&g_buff[read_index], sc->rx_buff, tail_count);
        read_index = 0;
        to_copy -= tail_count;
        copy_index = tail_count;
    }
    else
    {
        copy_index = 0;
    }

    if (to_copy)
    {
        j_memcpy(&g_buff[read_index], &sc->rx_buff[copy_index], to_copy);
        read_index += to_copy;
    }

    jtask_schedule(sc->write_task, 0, write_task, sc);

Resubmit:

    jtask_schedule(sc->read_task, 0, read_task, sc);

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static void read_task(void *data)
{
    result_t rc;
    ucom_softc_t *sc = (ucom_softc_t *)data;

    DECLARE_FNAME("read_task");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc->attached)
        return;

    rc = cdc_data_get(sc->dev, &sc->rx_mem_desc, READ_MAX_SIZE, read_done, sc,
        NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, rc, uwe_str(rc)));
        return;
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

static result_t attach(uwh_cdc_dev_h dev_ctx, uint8_t capabilities,
    uwh_cdc_app_h *app_ctx)
{
    result_t rc = UWE_OK;
    ucom_softc_t *sc;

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
    
    MEM_DESC_SET(&sc->rx_mem_desc, sc->rx_buff, 0, NULL);
	   rc = jtask_init(&sc->read_task, TASK_CLASS_DRIVER);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error initializing read task, %d '%s'\n", rc,
            uwe_str(rc), fname));
        goto Error;
    }
    rc = jtask_init(&sc->write_task, TASK_CLASS_DRIVER);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error initializing write task, %d '%s'\n", rc,
            uwe_str(rc), fname));
        goto Error;
    }

    rc = uwh_acm_enable(sc->dev);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error Enabling device %s\n", fname,
            uwe_str(rc)));

        goto Error;
    }

    sc->lc.dte_rate = 115200;
    sc->lc.char_format = UWH_ACM_LC_1_STOP_BITS;
    sc->lc.parity_type = UWH_ACM_LC_PARITY_NONE;
    sc->lc.data_bits = UWH_ACM_LC_DATA_8_BITS;

    sc->ctrlout = 0;

    DBG_I(DPORT_ACM, ("%s: Baud rate %d 8N1, fc 0x%04x\n", fname,
        sc->lc.dte_rate, sc->ctrlout));

    rc = uwh_acm_set_control_line_state(sc->dev, sc->ctrlout, NULL, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error Setting port line state '%s'\n", fname,
            uwe_str(rc)));

        goto Error;
    }

    rc = uwh_acm_set_line_coding(sc->dev, &sc->lc, NULL, NULL);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error Setting port line coding '%s'\n", fname,
            uwe_str(rc)));

        goto Error;
    }

    rc = jtask_schedule(sc->read_task, 0, read_task, sc);

    if (rc != UWE_OK)
    {
        DBG_E(DPORT_ACM, ("%s: Error Starting read task '%s'\n", fname,
            uwe_str(rc)));

        goto Error;
    }

    sc->attached = 1;

    *app_ctx = (uwh_cdc_app_h)sc;

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));

    return UWE_OK;

Error:

    detach((uwh_cdc_app_h)sc);
    return rc;
}

static void detach(uwh_cdc_app_h app_ctx)
{
    ucom_softc_t *sc = (ucom_softc_t *)app_ctx;

    DECLARE_FNAME("detach");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    if (!sc)
        return;

    sc->attached = 0;

    uwh_acm_disable(sc->dev);
   
    if (sc->read_task)
        jtask_uninit(sc->read_task);

    if (sc->write_task)
        jtask_uninit(sc->write_task);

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

/*****************************************************************************/
/* NDS Predefined API                                                        */
/*****************************************************************************/

HDI_STATUS USB_ConfigureRS232Device(struct ucom_softc *sc,
    LOW_SPEED_BAUD_RATES baud_rate, FLOW_CONTROL_METHODS flow_control,
    GetRxBuffer_fn rxGetBuffer_fn, RxComplete_fn rxComplete_fn,
    OS_EVENT *txCompleteQueue, UBYTE txCompleteTask, ULONG txCompleteEvent)
{
    return OK;
}

HDI_STATUS USB_SetRS232BaudRate(struct ucom_softc *sc,
    LOW_SPEED_BAUD_RATES baud_rate)
{
    return OK;
}

HDI_STATUS USB_SetRS232FlowControl(struct ucom_softc *sc, 
    FLOW_CONTROL_METHODS flow_control)
{
    return OK;
}

HDI_STATUS USB_RequestRS232Tx(struct ucom_softc *sc, UBYTE *buffer_p, 
    USHORT num_bytes, TAG request_tag, UBYTE event_qualifier)
{
    return OK;  
}

HDI_STATUS USB_CancelRS232Tx(struct ucom_softc *sc)
{
    return OK;
}
