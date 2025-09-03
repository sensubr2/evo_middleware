/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_stm.h"
#include "jrt_mlme.h"
#include "jwifi_mlme_cntl.h"
#include "jwifi_mlme_sync.h"
#include "jwifi_mlme_auth.h"
#include "jwifi_mlme_assoc.h"
#include "jwifi_mlme_wpa.h"
#include "jwifi_mlme_if.h"
#include "jrt_rx.h"
#include "jwifi_arcfour.h"
#include "jwifi_wpa.h"

typedef struct jwifi_mlme_queue {
    uint32_t                    num;
    uint32_t                    head;
    uint32_t                    tail;
    jwifi_mlme_queue_elem_t     entry[MAX_LEN_OF_MLME_QUEUE];
} jwifi_mlme_queue_t;

typedef struct jwifi_mlme {
    bool_t              initialized;
    bool_t              started;

    jtask_h             cmd_task;

    void                *sc;

    void                *cntl_m;
    void                *sync_m;
    void                *auth_m;
    void                *assoc_m;
    void                *wpa_m;
    void                *if_m;

    jwifi_mlme_queue_t  queue;
} jwifi_mlme_t;

static bool_t msg_type_subst(jwifi_frame_802_11_t *frame, int_t *machine,
    uint32_t *msg_type)
{
    if (__GF16(frame->hdr.fc, JWIFI_FRAME_CONTROL_TYPE) == BTYPE_DATA)
    {
        uint8_t eap_type;

        DBG_I(DHOST_WIFI, ("msg_type_subst: EAPOL DATA FRAME\n"));

        *machine = WPA_STATE_MACHINE;

        eap_type = *((uint8_t *)frame + LENGTH_802_11 + LENGTH_802_1_H + 1);

        switch (eap_type)
        {
        case EAP_TYPE_PACKET:
            DBG_I(DHOST_WIFI, ("msg_type_subst: WPA: EAP_TYPE_PACKET\n"));
            *msg_type = STM_WPA_MSG_EAP_PACKET;
            break;
        case EAP_TYPE_START:
            DBG_I(DHOST_WIFI, ("msg_type_subst: WPA: EAP_TYPE_START\n"));
            *msg_type = STM_WPA_MSG_EAPOL_START;
            break;
        case EAP_TYPE_LOGOFF:
            DBG_I(DHOST_WIFI, ("msg_type_subst: WPA: EAP_TYPE_LOGOFF\n"));
            *msg_type = STM_WPA_MSG_EAPOL_LOGOFF;
            break;
        case EAP_TYPE_KEY:
            DBG_I(DHOST_WIFI, ("msg_type_subst: WPA: EAP_TYPE_KEY\n"));
            *msg_type = STM_WPA_MSG_EAPOL_KEY;
            break;
        case EAP_TYPE_ASF_ALERT:
            DBG_I(DHOST_WIFI, ("msg_type_subst: WPA: EAP_TYPE_ALERT\n"));
            *msg_type = STM_WPA_MSG_EAPOL_ASF_ALERT;
            break;
        default:
            DBG_E(DHOST_WIFI, ("msg_type_subst: WPA: undefined EAPOL frame\n"));
            return 0;
        }

        return 1;
    }

    if (__GF16(frame->hdr.fc, JWIFI_FRAME_CONTROL_TYPE) != BTYPE_MGMT)
    {
        DBG_E(DHOST_WIFI, ("msg_type_subst: NOT MGMT FRAME\n"));
        return 0;
    }

    switch (__GF16(frame->hdr.fc, JWIFI_FRAME_CONTROL_SUB_TYPE))
    {
    case SUBTYPE_ASSOC_REQ:
        DBG_I(DHOST_WIFI, ("msg_type_subst: SUBTYPE_ASSOC_REQ\n"));
        *machine = ASSOC_STATE_MACHINE;
        *msg_type = MT2_PEER_ASSOC_REQ;
        break;
    case SUBTYPE_ASSOC_RSP:
        DBG_I(DHOST_WIFI, ("msg_type_subst: SUBTYPE_ASSOC_RSP\n"));
        *machine = ASSOC_STATE_MACHINE;
        *msg_type = MT2_PEER_ASSOC_RSP;
        break;
    case SUBTYPE_REASSOC_REQ:
        DBG_W(DHOST_WIFI, ("msg_type_subst: SUBTYPE_REASSOC_REQ\n"));
        return 0;
    case SUBTYPE_REASSOC_RSP:
        DBG_W(DHOST_WIFI, ("msg_type_subst: SUBTYPE_REASSOC_RSP\n"));
        return 0;
    case SUBTYPE_DISASSOC:
        DBG_I(DHOST_WIFI, ("msg_type_subst: SUBTYPE_DIASSOC\n"));
        *machine = ASSOC_STATE_MACHINE;
        *msg_type = MT2_PEER_DISASSOC_REQ;
        break;
    case SUBTYPE_PROBE_REQ:
        DBG_W(DHOST_WIFI, ("msg_type_subst: SUBTYPE_PROBE_REQ\n"));
        return 0;
    case SUBTYPE_PROBE_RSP:
        DBG_W(DHOST_WIFI, ("msg_type_subst: SUBTYPE_PROBE_RSP\n"));
        return 0;
    case SUBTYPE_BEACON:
        DBG_I(DHOST_WIFI, ("msg_type_subst: SUBTYPE_BEACON\n"));
        *machine = SYNC_STATE_MACHINE;
        *msg_type = MT2_PEER_BEACON;
        break;
    case SUBTYPE_ATIM:
        DBG_W(DHOST_WIFI, ("msg_type_subst: SUBTYPE_ATIM\n"));
        return 0;
    case SUBTYPE_AUTH:
        DBG_I(DHOST_WIFI, ("msg_type_subst: SUBTYPE_AUTH\n"));
        *machine = AUTH_STATE_MACHINE;
        *msg_type = MT2_PEER_AUTH_EVEN;
        break;
    case SUBTYPE_DEAUTH:
        DBG_I(DHOST_WIFI, ("msg_type_subst: SUBTYPE_DEAUTH\n"));
        *machine = AUTH_STATE_MACHINE;
        *msg_type = MT2_PEER_DEAUTH;
        break;
    case SUBTYPE_ACTION:
        DBG_W(DHOST_WIFI, ("msg_type_subst: SUBTYPE_ACTION\n"));
        return 0;
    default:
        DBG_E(DHOST_WIFI, ("msg_type_subst: UNKNOWN SUB TYPE %02X\n",
            (uint8_t)__GF16(frame->hdr.fc, JWIFI_FRAME_CONTROL_SUB_TYPE)));
        return 0;
    }

    return 1;
}

static void dequeue(jwifi_mlme_queue_t *queue, jwifi_mlme_queue_elem_t **elem)
{
    DBG_V(DHOST_WIFI, ("dequeue: Enter\n"));

    *elem = &(queue->entry[queue->head]);

    queue->num--;
    queue->head++;

    if (queue->head == MAX_LEN_OF_MLME_QUEUE)
        queue->head = 0;

    DBG_V(DHOST_WIFI, ("dequeue: OK, num = %d\n", queue->num));
}

static void do_cmd(jwifi_mlme_t *mlme, jwifi_mlme_queue_elem_t *elem)
{
    void *s = NULL;

    DBG_V(DHOST_WIFI, ("do_cmd: Enter\n"));

    switch (elem->machine)
    {
    case MLME_CNTL_STATE_MACHINE:
        {
            jrt_softc_t *sc = (jrt_softc_t *)mlme->sc;

            jwifi_mlme_cntl_do_cmd(sc, elem);
            return;
        }
    case SYNC_STATE_MACHINE:
        s = jwifi_mlme_sync_get_stm(mlme->sync_m);
        break;
    case AUTH_STATE_MACHINE:
        s = jwifi_mlme_auth_get_stm(mlme->auth_m);
        break;
    case ASSOC_STATE_MACHINE:
        s = jwifi_mlme_assoc_get_stm(mlme->assoc_m);
        break;
    case WPA_STATE_MACHINE:
        s = jwifi_mlme_wpa_get_stm(mlme->wpa_m);
        break;
    case IF_STATE_MACHINE:
        s = jwifi_mlme_if_get_stm(mlme->if_m);
        break;
    default:
        DBG_E(DHOST_WIFI, ("do_cmd: Error: Illegal machine\n"));
        return;
    }

    jwifi_stm_do_action(s, elem->msg_type, (void *)elem);

    DBG_V(DHOST_WIFI, ("do_cmd: OK\n"));
}

static void cmd_proc(void *data)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)data;
    jrt_softc_t *sc = (jrt_softc_t *)mlme->sc;

    DBG_V(DHOST_WIFI, ("cmd_proc: Enter\n"));

    while (mlme->queue.num)
    {
        jwifi_mlme_queue_elem_t *elem = NULL;

        if ((!sc->dev_attached) || (!sc->dev_up))
        {
            DBG_E(DHOST_WIFI, ("cmd_proc: Device Halted or Removed, exit "
                "command handler (queue num = %d)\n", mlme->queue.num));
            break;
        }

        dequeue(&mlme->queue, &elem);

        do_cmd(mlme, elem);

        elem->occupied = 0;
        elem->msg_len = 0;
    }

    DBG_V(DHOST_WIFI, ("jrt_mlme_cmd_proc: OK\n"));
}

static void init_queue(jwifi_mlme_queue_t *queue)
{
    int_t i = 0;

    DBG_V(DHOST_WIFI, ("init_queue: Enter\n"));

    queue->num  = 0;
    queue->head = 0;
    queue->tail = 0;

    for (i = 0; i < MAX_LEN_OF_MLME_QUEUE; i ++)
    {
        queue->entry[i].occupied = 0;
        queue->entry[i].msg_len = 0;
        j_memset(queue->entry[i].msg, 0, MAX_LEN_OF_MLME_BUFFER);
    }

    DBG_V(DHOST_WIFI, ("init_queue: OK\n"));
}

result_t jwifi_mlme_init(jrt_softc_t *sc, void **mlme_handler)
{
    jwifi_mlme_t *mlme;
    result_t rc = UWE_OK;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_init: Enter\n"));

    *mlme_handler = NULL;

    mlme = (jwifi_mlme_t *)jmalloc(sizeof(jwifi_mlme_t), M_ZERO);
    if (!mlme)
        goto Error;

    init_queue(&mlme->queue);

    rc = jwifi_mlme_sync_init(sc, &mlme->sync_m);
    if (rc)
        goto Error;

    rc = jwifi_mlme_auth_init(sc, &mlme->auth_m);
    if (rc)
        goto Error;

    rc = jwifi_mlme_assoc_init(sc, &mlme->assoc_m);
    if (rc)
        goto Error;

    rc = jwifi_mlme_wpa_init(sc, &mlme->wpa_m);
    if (rc)
        goto Error;

    rc = jwifi_mlme_if_init(sc, &mlme->if_m);
    if (rc)
        goto Error;

    rc = jwifi_mlme_cntl_init(sc, &mlme->cntl_m);
    if (rc)
        goto Error;
    rc = jtask_init(&mlme->cmd_task, TASK_CLASS_DRIVER);
    if (rc)
        goto Error;

    mlme->sc = (void *)sc;
    mlme->initialized = 1;

    *mlme_handler = (void *)mlme;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_init: OK\n"));

    return UWE_OK;

Error:

    DBG_E(DHOST_WIFI, ("jwifi_mlme_init: Error - %d\n", rc));

    return rc;
}

void jwifi_mlme_uninit(void *mlme_handler)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_uninit: Enter\n"));

    if (!mlme)
        return;

    jwifi_mlme_stop((void *)mlme);

    jwifi_mlme_cntl_uninit(mlme->cntl_m);
    jwifi_mlme_sync_uninit(mlme->sync_m);
    jwifi_mlme_auth_uninit(mlme->auth_m);
    jwifi_mlme_assoc_uninit(mlme->assoc_m);
    jwifi_mlme_wpa_uninit(mlme->wpa_m);
    jwifi_mlme_if_uninit(mlme->if_m);

    if (mlme->cmd_task)
        jtask_uninit(mlme->cmd_task);

    jfree(mlme);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_uninit: OK\n"));
}

result_t jwifi_mlme_start(void *mlme_handler)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_start: Enter\n"));

    if (!mlme)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_start: Mlme handler is NULL\n"));
        return UWE_INVAL;
    }

    if (!mlme->initialized)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_start: Mlme is not initialized\n"));
        return UWE_INVAL;
    }

    if (mlme->started)
    {
        DBG_W(DHOST_WIFI, ("jwifi_mlme_start: Mlme is already started\n"));
        return UWE_INVAL;
    }

    jwifi_mlme_reset(mlme);

    mlme->started = 1;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_start: OK\n"));

    return UWE_OK;
}

void jwifi_mlme_stop(void *mlme_handler)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_stop: Enter\n"));

    if (!mlme)
    {
        DBG_W(DHOST_WIFI, ("jwifi_mlme_stop: Mlme handler is NULL\n"));
        return;
    }

    if (!mlme->initialized)
    {
        DBG_W(DHOST_WIFI, ("jwifi_mlme_stop: Mlme is not initialized\n"));
        return;
    }

    if (!mlme->started)
    {
        DBG_W(DHOST_WIFI, ("jwifi_mlme_stop: Mlme is already stopped\n"));
        return;
    }

    mlme->started = 0;

    jtask_stop(mlme->cmd_task);

    jwifi_mlme_reset(mlme);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_stop: OK\n"));
}

void jwifi_mlme_reset(void *mlme_handler)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;

    if (!mlme)
        return;

    jwifi_mlme_cntl_reset(mlme->cntl_m);
    jwifi_mlme_sync_reset(mlme->sync_m);
    jwifi_mlme_auth_reset(mlme->auth_m);
    jwifi_mlme_assoc_reset(mlme->assoc_m);
    jwifi_mlme_wpa_reset(mlme->wpa_m);
    jwifi_mlme_if_reset(mlme->if_m);

    init_queue(&mlme->queue);
}

void jwifi_mlme_stm_set_state(void *mlme_handler,
    uint32_t machine, uint32_t state)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;
    void *s = NULL;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_stm_set_state: Enter\n"));

    if (!mlme)
        return;

    switch (machine)
    {
    case MLME_CNTL_STATE_MACHINE:
        s = jwifi_mlme_cntl_get_stm(mlme->cntl_m);
        break;
    case SYNC_STATE_MACHINE:
        s = jwifi_mlme_sync_get_stm(mlme->sync_m);
        break;
    case AUTH_STATE_MACHINE:
        s = jwifi_mlme_auth_get_stm(mlme->auth_m);
        break;
    case ASSOC_STATE_MACHINE:
        s = jwifi_mlme_assoc_get_stm(mlme->assoc_m);
        break;
    case WPA_STATE_MACHINE:
        s = jwifi_mlme_wpa_get_stm(mlme->wpa_m);
        break;
    case IF_STATE_MACHINE:
        s = jwifi_mlme_if_get_stm(mlme->if_m);
        break;
    default:
        DBG_E(DHOST_WIFI, ("jwifi_mlme_stm_set_state: Error: Illegal "
            "machine\n"));
        return;
    }

    jwifi_stm_set_state(s, state);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_stm_set_state: OK\n"));
}

uint32_t jwifi_mlme_stm_get_state(void *mlme_handler, uint32_t machine)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;
    void *s = NULL;
    uint32_t state = 0;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_stm_get_state: Enter\n"));

    if (!mlme)
        return (uint32_t)-1;

    switch (machine)
    {
    case MLME_CNTL_STATE_MACHINE:
        s = jwifi_mlme_cntl_get_stm(mlme->cntl_m);
        break;
    case SYNC_STATE_MACHINE:
        s = jwifi_mlme_sync_get_stm(mlme->sync_m);
        break;
    case AUTH_STATE_MACHINE:
        s = jwifi_mlme_auth_get_stm(mlme->auth_m);
        break;
    case ASSOC_STATE_MACHINE:
        s = jwifi_mlme_assoc_get_stm(mlme->assoc_m);
        break;
    case WPA_STATE_MACHINE:
        s = jwifi_mlme_wpa_get_stm(mlme->wpa_m);
        break;
    case IF_STATE_MACHINE:
        s = jwifi_mlme_if_get_stm(mlme->if_m);
        break;
    default:
        DBG_E(DHOST_WIFI, ("jwifi_mlme_stm_get_state: Error: Illegal "
            "machine\n"));
        return (uint32_t)-1;
    }

    state = jwifi_stm_get_state(s);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_stm_get_state: OK (%ld)\n", state));

    return state;
}

bool_t jwifi_mlme_enqueue(void *mlme_handler, uint32_t machine,
    uint32_t msg_type, uint32_t msg_len, void *msg)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;
    jrt_softc_t *sc = (jrt_softc_t *)mlme->sc;
    int_t tail;
    jwifi_mlme_queue_t *queue = (jwifi_mlme_queue_t *)&mlme->queue;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_enqueue: Enter\n"));

    if ((!sc->dev_attached) || (!sc->dev_up))
        return 0;

    if (msg_len > MAX_LEN_OF_MLME_BUFFER)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_enqueue: msg too large, size = %d\n",
            msg_len));
        return 0;
    }

    if (!mlme->started)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_enqueue: Mlme not running\n"));
        return 0;
    }

    if (queue->num == MAX_LEN_OF_MLME_QUEUE)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_enqueue: Queue full, msg dropped and "
            "may corrupt MLME\n"));
        return 0;
    }

    tail = queue->tail;
    queue->tail ++;
    queue->num ++;

    if (queue->tail == MAX_LEN_OF_MLME_QUEUE)
        queue->tail = 0;

    queue->entry[tail].occupied = 1;
    queue->entry[tail].machine = machine;
    queue->entry[tail].msg_type = msg_type;
    queue->entry[tail].msg_len  = msg_len;

    j_memcpy(queue->entry[tail].msg, msg, msg_len);

    jtask_schedule(mlme->cmd_task, 0, cmd_proc, (void *)mlme);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_enqueue: OK num = %d\n", queue->num));

    return 1;
}

bool_t jwifi_mlme_enqueue_for_receive(void *mlme_handler, uint8_t rssi,
    uint32_t msg_len, void *msg, uint8_t signal)
{
    jwifi_mlme_t *mlme = (jwifi_mlme_t *)mlme_handler;
    jrt_softc_t *sc = (jrt_softc_t *)mlme->sc;
    int_t tail;
    int_t machine;
    jwifi_frame_802_11_t *frame = (jwifi_frame_802_11_t *)msg;
    uint32_t msg_type;
    jwifi_mlme_queue_t *queue = (jwifi_mlme_queue_t *)&mlme->queue;
    jwifi_mlme_queue_elem_t elem;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_enqueue_for_receive: Enter\n"));

    if ((!sc->dev_attached) || (!sc->dev_up))
        return 0;

    if (!mlme->started)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_enqueue_for_receive: Mlme not "
            "running\n"));
        return 0;
    }

    if ((!sc->dev_attached) || (!sc->dev_up))
        return 0;

    if (msg_len > MAX_LEN_OF_MLME_BUFFER)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_enqueue_for_receive: Frame too large,"
            "size = %d\n", msg_len));
        return 0;
    }

    if (queue->num == MAX_LEN_OF_MLME_QUEUE)
    {
        DBG_E(DHOST_WIFI, ("jwifi_mlme_enqueue_for_receive: Queue full, "
            "msg dropped and may corrupt MLME\n"));

        return 0;
    }

    if (!msg_type_subst(frame, &machine, &msg_type))
    {
        DBG_W(DHOST_WIFI, ("jwifi_mlme_enqueue_for_receive: un-recongnized sub "
            "type = %d, FC = %04x\n",
            __GF16(frame->hdr.fc, JWIFI_FRAME_CONTROL_SUB_TYPE),
            frame->hdr.fc));

        return 0;
    }

    elem.occupied = 1;
    elem.machine = machine;
    elem.msg_type = msg_type;
    elem.msg_len  = msg_len;
    elem.rssi = rssi;
    elem.signal = signal;
    elem.req_is_from_ndis = 0;
    elem.channel = sc->ad.latch_rf_regs.channel;

    if (msg_type == MT2_PEER_BEACON)
    {
        if ((sc->connected) && (!sc->scanning))
            goto Exit;

        j_memcpy(elem.msg, msg, msg_len);

        do_cmd(mlme, &elem);

        goto Exit;
    }

    tail = queue->tail;
    queue->tail ++;
    queue->num ++;

    if (queue->tail == MAX_LEN_OF_MLME_QUEUE)
        queue->tail = 0;

    DBG_I(DHOST_WIFI, ("jwifi_mlme_enqueue_for_receive: num = %d\n",
        queue->num));

    j_memcpy(&queue->entry[tail], &elem, sizeof(elem));

    j_memcpy(queue->entry[tail].msg, msg, msg_len);

    jtask_schedule(mlme->cmd_task, 0, cmd_proc, (void *)mlme);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_enqueue_for_receive: OK\n"));

Exit:

    return 1;
}

