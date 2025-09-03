/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_bss_table.h"
#include "jwifi_stm.h"
#include "jrt_mlme.h"
#include "jwifi_mlme_cntl.h"
#include "jwifi_mlme_if.h"

#define ASSOC_SCAN_INTERVAL	10
#define ASSOC_TIMEOUT		30000
#define ASSOC_ATTEMPTS		3

#define DISASSOC_SCAN_INTERVAL	10
#define DISASSOC_TIMEOUT	15000

/****************************************************************************/
/* Internal data                                                            */
/****************************************************************************/

typedef struct {
    void		*stm;
    jrt_softc_t		*sc;
    uint8_t		bssid[MAC_ADDR_LEN];
    jwifi_ssid_t	ssid;
    jwifi_bss_t		bss;
    bool_t		iteration;
    uint8_t		assoc_attempts;
    int32_t		disassoc_timeout;
    int32_t		assoc_timeout;
    jtask_h		disassoc_timer;
    jtask_h		assoc_timer;
} local_stm_t;

/****************************************************************************/
/* Internal functions                                                       */
/****************************************************************************/

static bool_t next_hidden_bss(local_stm_t *stm)
{
    jrt_softc_t *sc = stm->sc;

    while (jwifi_bss_table_move_next(&sc->scan_table))
    {
	jwifi_bss_t *found_bss = jwifi_bss_table_get(&sc->scan_table);

	if (found_bss->hidden)
	{
	    jwifi_ssid_copy(&found_bss->ssid, &stm->ssid);
	    j_memcpy(&stm->bss, found_bss, sizeof(jwifi_bss_t));

	    return 1;
	}
    }

    return 0;
}

static void disassoc_task(void *data)
{
    local_stm_t *stm = (local_stm_t *)data;
    jrt_softc_t *sc = stm->sc;
    result_t status = UWE_OK;
    
    DBG_V(DHOST_WIFI, ("disassoc_task: Enter\n"));

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) ==
	CNTL_IDLE)
    {
	if (!sc->connected)
	{
	    status = UWE_OK;
	    goto Exit;
	}
    }

    if (stm->disassoc_timeout < DISASSOC_SCAN_INTERVAL)
    {
	status = UWE_TIMEDOUT;
	goto Exit;
    }

    stm->disassoc_timeout -= DISASSOC_SCAN_INTERVAL;

    jtask_schedule(stm->disassoc_timer, DISASSOC_SCAN_INTERVAL, disassoc_task,
	(void *)stm);

    DBG_V(DHOST_WIFI, ("disassoc_task: Continue\n"));

    return;
    
Exit:

    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	STM_IF_MSG_DISASSOC_FINISH, sizeof(result_t), &status);
    
    DBG_V(DHOST_WIFI, ("disassoc_task: Done(%d)\n", status));

    if ((os_cbs) && (os_cbs->disassociation_finished))
	os_cbs->disassociation_finished(sc->os_ctx, status);
}

static void assoc_task(void *data)
{
    local_stm_t *stm = (local_stm_t *)data;
    jrt_softc_t *sc = stm->sc;
    result_t status = UWE_OK;
    
    DBG_V(DHOST_WIFI, ("assoc_task: Enter\n"));

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) !=
	CNTL_IDLE)
    {
	goto Reschedule;
    }

    if (!sc->connected)
	goto Reschedule;

    if ((stm->bss.is_secured) && (!sc->sec_ctx.ready))
	goto Reschedule;

    status = UWE_OK;

    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	STM_IF_MSG_ASSOC_BSS_FINISH, sizeof(result_t), &status);
    
    DBG_V(DHOST_WIFI, ("assoc_task: OK\n"));

    if ((os_cbs) && (os_cbs->association_finished))
    {
	os_cbs->association_finished(sc->os_ctx, status,
	    sc->link.max_rate_mbps);
    }

    return;
    
Reschedule: 

    if (stm->assoc_timeout < ASSOC_SCAN_INTERVAL)
    {
	if (!stm->assoc_attempts)
	{
	    if (!stm->iteration)
		goto Timeout;

	    if (!next_hidden_bss(stm))
		goto Timeout;

	    stm->assoc_attempts = ASSOC_ATTEMPTS;
	}
	
	stm->assoc_timeout = ASSOC_TIMEOUT + ASSOC_SCAN_INTERVAL;

	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE,
	    OID_802_11_SSID, sizeof(jwifi_bss_t), (void *)&stm->bss);
    }

    DBG_I(DHOST_WIFI, ("assoc_task: Rescheduling...\n"));
    
    stm->assoc_timeout -= ASSOC_SCAN_INTERVAL;

    jtask_schedule(stm->assoc_timer, ASSOC_SCAN_INTERVAL, assoc_task,
	(void *)stm);

    DBG_V(DHOST_WIFI, ("assoc_task: Continue\n"));

    return;

Timeout:
    
    status = UWE_TIMEDOUT;

    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	STM_IF_MSG_ASSOC_BSS_FINISH, sizeof(result_t), &status);

    DBG_W(DHOST_WIFI, ("assoc_task: TIMEOUT\n"));
}

static void disassoc(local_stm_t *stm)
{
    jrt_softc_t *sc = stm->sc;
    result_t status = UWE_OK;
    
    DBG_V(DHOST_WIFI, ("disassoc: Enter\n"));

    jtask_stop(stm->disassoc_timer);
    
    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) != 
	CNTL_IDLE)
    {
	status = UWE_BUSY;

	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_DISASSOC_FINISH, sizeof(result_t), &status);

	DBG_E(DHOST_WIFI, ("disassoc: CNTL is BUSY\n"));

	return;
    }

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE,
	OID_802_11_DISASSOCIATE, 0, NULL);

    stm->disassoc_timeout = DISASSOC_TIMEOUT;
    
    jtask_schedule(stm->disassoc_timer, DISASSOC_SCAN_INTERVAL, disassoc_task,
	(void *)stm);
    
    DBG_V(DHOST_WIFI, ("disassoc: OK\n"));
}

static void assoc_bss(local_stm_t *stm)
{
    jrt_softc_t *sc = stm->sc;
    
    DBG_V(DHOST_WIFI, ("assoc_bss: Enter\n"));

    jtask_stop(stm->assoc_timer);
    
    if (sc->connected)
    {
	DBG_I(DHOST_WIFI, ("assoc_bss: Disconnecting...\n"));
	disassoc(stm);

	return;
    }
    
    stm->assoc_attempts = ASSOC_ATTEMPTS;
    stm->assoc_timeout = ASSOC_TIMEOUT;

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, OID_802_11_SSID,
	sizeof(jwifi_bss_t), (void *)&stm->bss);
    
    jtask_schedule(stm->assoc_timer, ASSOC_SCAN_INTERVAL, assoc_task,
	(void *)stm);
    
    DBG_V(DHOST_WIFI, ("assoc_bss: OK\n"));
}

static void assoc_bssid(local_stm_t *stm)
{
    jrt_softc_t *sc = stm->sc;
    jwifi_bss_t *found_bss = NULL;
    result_t status = UWE_OK;
    
    DBG_V(DHOST_WIFI, ("assoc_bssid: Enter\n"));

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) != 
	CNTL_IDLE)
    {
	status = UWE_BUSY;
	
	DBG_E(DHOST_WIFI, ("assoc_bssid: CNTL is BUSY\n"));

	goto Error;
    }
    
    found_bss = jwifi_bss_table_get_by_bssid(&sc->scan_table, stm->bssid, 0);

    if (!found_bss)
    {
	status = UWE_NOENT;
	
	DBG_E(DHOST_WIFI, ("assoc_bssid: BSSID not found\n"));

	goto Error;
    }

    stm->iteration = 0;
    j_memcpy(&stm->bss, found_bss, sizeof(jwifi_bss_t));

    assoc_bss(stm);
    
    DBG_V(DHOST_WIFI, ("assoc_bssid: OK\n"));

    return;

Error:
    
    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	STM_IF_MSG_ASSOC_BSSID_FINISH, sizeof(result_t), &status);
}

static void assoc_ssid(local_stm_t *stm)
{
    jrt_softc_t *sc = stm->sc;
    jwifi_bss_t *found_bss = NULL;
    result_t status = UWE_OK;
    
    DBG_V(DHOST_WIFI, ("assoc_ssid: Enter\n"));

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) != 
	CNTL_IDLE)
    {
	status = UWE_BUSY;
	
	DBG_E(DHOST_WIFI, ("assoc_ssid: CNTL is BUSY\n"));

	goto Error;
    }
    
    found_bss = jwifi_bss_table_get_by_ssid(&sc->scan_table, &stm->ssid, 0);
    if (found_bss)
    {
	DBG_I(DHOST_WIFI, ("assoc_ssid: SSID found associating...\n"));
	
	stm->iteration = 0;
	j_memcpy(&stm->bss, found_bss, sizeof(jwifi_bss_t));

	assoc_bss(stm);

	return;
    }

    if (!jwifi_bss_table_move_first(&sc->scan_table))
    {
	status = UWE_NOENT;
	
	DBG_E(DHOST_WIFI, ("assoc_ssid: SSID not found\n"));
	
	goto Error;
    }

    do
    {
	found_bss = jwifi_bss_table_get(&sc->scan_table);

	if (found_bss->hidden)
	{
	    jwifi_ssid_copy(&found_bss->ssid, &stm->ssid);
	    stm->iteration = 1;
	    j_memcpy(&stm->bss, found_bss, sizeof(jwifi_bss_t));

	    assoc_bss(stm);
	    
	    DBG_I(DHOST_WIFI, ("assoc_ssid: OK first\n"));

	    return;
	}
    } while (jwifi_bss_table_move_next(&sc->scan_table));

    status = UWE_NOENT;

    DBG_E(DHOST_WIFI, ("assoc_ssid: SSID not found\n"));
	
Error:
    
    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	STM_IF_MSG_ASSOC_SSID_FINISH, sizeof(result_t), &status);
}

/****************************************************************************/
/* Default STM function                                                     */
/****************************************************************************/

static void if_default_func(void *adapter, void *data)
{
    
}

/****************************************************************************/
/* Column 1 functions                                                       */
/****************************************************************************/

static void idle_scan_start(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("idle_scan_start: Enter\n"));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_SCANNING);

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) != 
	CNTL_IDLE)
    {
	status = UWE_BUSY;
	
	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_SCAN_FINISH, sizeof(result_t), &status);

	DBG_E(DHOST_WIFI, ("idle_scan_start: CNTL is BUSY\n"));

	return;
    }

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE,
	OID_802_11_BSSID_LIST_SCAN, 0, NULL);

    DBG_V(DHOST_WIFI, ("idle_scan_start: OK\n"));
}

static void idle_assoc_bssid_start(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("idle_assoc_bssid_start: Enter\n"));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_ASSOC_BSSID);

    jwifi_mac_copy(stm->bssid, elem->msg);

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) != 
	CNTL_IDLE)
    {
	status = UWE_BUSY;
	
	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_ASSOC_BSSID_FINISH, sizeof(result_t), &status);

	DBG_E(DHOST_WIFI, ("idle_assoc_bssid_start: CNTL is BUSY\n"));

	return;
    }

    if (!jwifi_bss_table_not_empty(&sc->scan_table))
    {
	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE,
	    OID_802_11_BSSID_LIST_SCAN, 0, NULL);

	return;
    }

    assoc_bssid(stm);

    DBG_V(DHOST_WIFI, ("idle_assoc_bssid_start: OK\n"));
}

static void idle_assoc_ssid_start(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("idle_assoc_ssid_start: Enter\n"));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_ASSOC_SSID);

    jwifi_ssid_copy(&stm->ssid, (jwifi_ssid_t *)elem->msg);

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) !=
	CNTL_IDLE)
    {
	status = UWE_BUSY;
	
	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_ASSOC_SSID_FINISH, sizeof(result_t), &status);

	DBG_E(DHOST_WIFI, ("idle_assoc_ssid_start: CNTL is BUSY\n"));

	return;
    }

    if (!jwifi_bss_table_not_empty(&sc->scan_table))
    {
	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE,
	    OID_802_11_BSSID_LIST_SCAN, 0, NULL);

	return;
    }

    assoc_ssid(stm);

    DBG_V(DHOST_WIFI, ("idle_assoc_ssid_start: OK\n"));
}

static void idle_disassoc_start(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("idle_disassoc_start: Enter\n"));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_DISASSOC);

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) != 
	CNTL_IDLE)
    {
	status = UWE_BUSY;
	
	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_DISASSOC_FINISH, sizeof(result_t), &status);

	DBG_E(DHOST_WIFI, ("idle_disassoc_start: CNTL is BUSY\n"));

	return;
    }

    disassoc(stm);

    DBG_V(DHOST_WIFI, ("idle_disassoc_start: OK\n"));
}

static void idle_link_down_start(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("idle_link_down_start: Enter\n"));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_DISASSOC);

    if (jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE) != 
	CNTL_IDLE)
    {
	status = UWE_BUSY;
	
	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_DISASSOC_FINISH, sizeof(result_t), &status);

	DBG_E(DHOST_WIFI, ("idle_link_down_start: CNTL is BUSY\n"));

	return;
    }

    jtask_stop(stm->disassoc_timer);
    
    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, OID_802_11_LINK_DOWN,
	0, NULL);

    stm->disassoc_timeout = DISASSOC_TIMEOUT;
    
    jtask_schedule(stm->disassoc_timer, DISASSOC_SCAN_INTERVAL, disassoc_task,
	(void *)stm);
    
    DBG_V(DHOST_WIFI, ("idle_link_down_start: OK\n"));
}

/****************************************************************************/
/* Column 2 functions                                                       */
/****************************************************************************/

static void scanning_scan_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("scanning_scan_finish: Enter\n"));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_IDLE);

    j_memcpy(&status, elem->msg, sizeof(result_t));

    if ((os_cbs) && (os_cbs->scan_finished))
	os_cbs->scan_finished(sc->os_ctx, status);
    
    DBG_V(DHOST_WIFI, ("scanning_scan_finish: OK\n"));
}

/****************************************************************************/
/* Column 3 functions                                                       */
/****************************************************************************/

static void assoc_bssid_scan_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_scan_finish: Enter\n"));

    j_memcpy(&status, elem->msg, sizeof(result_t));

    if (status)
    {
	DBG_E(DHOST_WIFI, ("assoc_bssid_scan_finish: Error %d\n", status));

	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_ASSOC_BSSID_FINISH, sizeof(result_t), &status);
    }

    assoc_bssid(stm);
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_scan_finish: OK\n"));
}

static void assoc_bssid_assoc_bss_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_assoc_bss_finish: Enter\n"));

    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	STM_IF_MSG_ASSOC_BSSID_FINISH, sizeof(result_t), elem->msg);
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_assoc_bss_finish: OK\n"));
}

static void assoc_bssid_disassoc_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_disassoc_finish: Enter\n"));

    j_memcpy(&status, elem->msg, sizeof(result_t));

    if (status)
    {
	DBG_E(DHOST_WIFI, ("assoc_bssid_disassoc_finish: Error %d\n", status));

	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_ASSOC_BSSID_FINISH, sizeof(result_t), &status);

	return;
    }

    assoc_bss(stm);
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_disassoc_finish: OK\n"));
}

static void assoc_bssid_assoc_bssid_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_assoc_bssid_finish: Enter\n"));

    j_memcpy(&status, elem->msg, sizeof(result_t));

    DBG_I(DHOST_WIFI, ("assoc_bssid_assoc_bssid_finish: Status %d\n", status));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_IDLE);

    if (status)
    {
	if ((os_cbs) && (os_cbs->association_finished))
	{
	    os_cbs->association_finished(sc->os_ctx, status,
		sc->link.max_rate_mbps);
	}
    }
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_assoc_bssid_finish: OK\n"));
}

/****************************************************************************/
/* Column 4 functions                                                       */
/****************************************************************************/

static void assoc_ssid_scan_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("assoc_ssid_scan_finish: Enter\n"));

    j_memcpy(&status, elem->msg, sizeof(result_t));

    if (status)
    {
	DBG_E(DHOST_WIFI, ("assoc_ssid_scan_finish: Error %d\n", status));

	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_ASSOC_SSID_FINISH, sizeof(result_t), &status);
    }

    assoc_ssid(stm);
    
    DBG_V(DHOST_WIFI, ("assoc_ssid_scan_finish: OK\n"));
}

static void assoc_ssid_assoc_bss_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    
    DBG_V(DHOST_WIFI, ("assoc_ssid_assoc_bss_finish: Enter\n"));

    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	STM_IF_MSG_ASSOC_SSID_FINISH, sizeof(result_t), elem->msg);
    
    DBG_V(DHOST_WIFI, ("assoc_ssid_assoc_bss_finish: OK\n"));
}

static void assoc_ssid_disassoc_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("assoc_ssid_disassoc_finish: Enter\n"));

    j_memcpy(&status, elem->msg, sizeof(result_t));

    if (status)
    {
	DBG_E(DHOST_WIFI, ("assoc_ssid_disassoc_finish: Error %d\n", status));

	jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
	    STM_IF_MSG_ASSOC_SSID_FINISH, sizeof(result_t), &status);

	return;
    }

    assoc_bss(stm);
    
    DBG_V(DHOST_WIFI, ("assoc_bssid_disassoc_finish: OK\n"));
}

static void assoc_ssid_assoc_ssid_finish(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    result_t status;
    
    DBG_V(DHOST_WIFI, ("assoc_ssid_assoc_ssid_finish: Enter\n"));

    j_memcpy(&status, elem->msg, sizeof(result_t));

    DBG_I(DHOST_WIFI, ("assoc_ssid_assoc_ssid_finish: Status %d\n", status));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_IDLE);

    if (status)
    {
	if ((os_cbs) && (os_cbs->association_finished))
	{
	    os_cbs->association_finished(sc->os_ctx, status,
		sc->link.max_rate_mbps);
	}
    }
    
    DBG_V(DHOST_WIFI, ("assoc_ssid_assoc_ssid_finish: OK\n"));
}

/****************************************************************************/
/* Column 5 functions                                                       */
/****************************************************************************/

static void disassoc_disassoc_finish(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    
    DBG_V(DHOST_WIFI, ("disassoc_disassoc_finish: Enter\n"));

    jwifi_stm_set_state(stm->stm, STM_IF_STATE_IDLE);

    DBG_V(DHOST_WIFI, ("disassoc_disassoc_finish: OK\n"));
}

/****************************************************************************/
/* Common STM functions                                                     */
/****************************************************************************/

result_t jwifi_mlme_if_init(jrt_softc_t *sc, void **stm_handler)
{
    result_t rc = UWE_OK;
    local_stm_t *stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_if_init: Enter\n"));

    *stm_handler = NULL;
    
    stm = (local_stm_t *)jmalloc(sizeof(local_stm_t), M_ZERO);
    
    if (!stm)
    {
	rc = UWE_NOMEM;
	goto Error;
    }

    rc = jwifi_stm_init(STM_IF_STATE_MAX, STM_IF_MSG_MAX, STM_IF_STATE_IDLE,
	if_default_func, (void *)stm, (void **)&stm->stm);
    if (rc)
	goto Error;

    /* Column 1 */
    
    jwifi_stm_set_action(stm->stm, STM_IF_STATE_IDLE,
	STM_IF_MSG_SCAN_START, idle_scan_start);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_IDLE,
	STM_IF_MSG_ASSOC_BSSID_START, idle_assoc_bssid_start);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_IDLE,
	STM_IF_MSG_ASSOC_SSID_START, idle_assoc_ssid_start);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_IDLE,
	STM_IF_MSG_DISASSOC_START, idle_disassoc_start);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_IDLE,
	STM_IF_MSG_LINK_DOWN, idle_link_down_start);
    
    /* Column 2 */
    
    jwifi_stm_set_action(stm->stm, STM_IF_STATE_SCANNING,
	STM_IF_MSG_SCAN_FINISH, scanning_scan_finish);

    /* Column 3 */
    
    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_BSSID,
	STM_IF_MSG_SCAN_FINISH, assoc_bssid_scan_finish);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_BSSID,
	STM_IF_MSG_DISASSOC_FINISH, assoc_bssid_disassoc_finish);
    
    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_BSSID,
	STM_IF_MSG_ASSOC_BSS_FINISH, assoc_bssid_assoc_bss_finish);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_BSSID,
	STM_IF_MSG_ASSOC_BSSID_FINISH, assoc_bssid_assoc_bssid_finish);

    /* Column 4 */
    
    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_SSID,
	STM_IF_MSG_SCAN_FINISH, assoc_ssid_scan_finish);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_SSID,
	STM_IF_MSG_DISASSOC_FINISH, assoc_ssid_disassoc_finish);
    
    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_SSID,
	STM_IF_MSG_ASSOC_BSS_FINISH, assoc_ssid_assoc_bss_finish);

    jwifi_stm_set_action(stm->stm, STM_IF_STATE_ASSOC_SSID,
	STM_IF_MSG_ASSOC_SSID_FINISH, assoc_ssid_assoc_ssid_finish);

    /* Column 4 */
    
    jwifi_stm_set_action(stm->stm, STM_IF_STATE_DISASSOC,
	STM_IF_MSG_DISASSOC_FINISH, disassoc_disassoc_finish);
    
    /* Timers */
    rc = jtask_init(&stm->disassoc_timer, TASK_CLASS_DRIVER);
    if (rc)
	goto Error;
    
    rc = jtask_init(&stm->assoc_timer, TASK_CLASS_DRIVER);
    if (rc)
	goto Error;
    
    stm->sc = (void *)sc;

    *stm_handler = (void *)stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_if_init: OK\n"));

    return UWE_OK;

Error:
    
    DBG_E(DHOST_WIFI, ("jwifi_mlme_if_init: Error - %d\n", rc));

    return rc;
}

void jwifi_mlme_if_uninit(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_if_uninit: Enter\n"));

    if (!stm)
	return;

    jwifi_mlme_if_reset((void *)stm);

    if (stm->disassoc_timer)
	jtask_uninit(stm->disassoc_timer);

    if (stm->assoc_timer)
	jtask_uninit(stm->assoc_timer);
    
    if (stm->stm)
	jwifi_stm_uninit(stm->stm);

    jfree(stm);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_if_uninit: OK\n"));
}

void *jwifi_mlme_if_get_stm(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    return stm->stm;
}

void jwifi_mlme_if_reset(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;

    jtask_stop(stm->disassoc_timer);
    jtask_stop(stm->assoc_timer);
    
    jwifi_stm_reset(stm->stm);
}

