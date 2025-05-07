/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */

#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jrt_adapter.h"
#include "jwifi_tx_data.h"
#include "jwifi_service_task.h"

#define JWIFI_SERVICE_TASK_PERIOD		1000
#define JWIFI_SERVICE_TASK_KEEP_ALIVE_PERIOD	5

static void calc_avg_rssi(jrt_softc_t *sc)
{
    sc->link.avg_rssi = (uint8_t)(sc->link.sum_rssi / sc->link.count_rssi);
    sc->link.sum_rssi = 0;
    sc->link.count_rssi = 0;
}

static void jwifi_service_task(void *data)
{
    jrt_softc_t *sc = (jrt_softc_t *)data;
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task: Enter\n"));

    if (!sc->connected)
        goto Exit;
        
    if (!sc->scanning)
    {
        calc_avg_rssi(sc);
        jwifi_adapter_bbp_tuning(sc, sc->link.avg_rssi);
    }
    
    sc->keep_alive_round++;

    if (sc->keep_alive_round > JWIFI_SERVICE_TASK_KEEP_ALIVE_PERIOD)
	jwifi_tx_data_send_null_frame(sc, sc->ad.port_cfg.tx_rate);

Exit:
    jtask_schedule(sc->service_task, JWIFI_SERVICE_TASK_PERIOD,
	jwifi_service_task, (void *)sc);
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task: OK\n"));
}

void jwifi_service_task_stop(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("jwifi_service_task_stop: Enter\n"));
    
    if (sc->service_task)
        jtask_stop(sc->service_task);
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task_stop: OK\n"));
}

result_t jwifi_service_task_start(jrt_softc_t *sc)
{
    result_t rc;
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task_start: Enter\n"));
    
    if (!sc->service_task)
    {
        DBG_E(DHOST_WIFI, ("jwifi_service_task_start: Task handler is "
            "NULL\n"));
        return UWE_INVAL;
    }

    rc = jtask_schedule(sc->service_task, JWIFI_SERVICE_TASK_PERIOD,
        jwifi_service_task, (void *)sc);
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task_start: OK\n"));

    return rc;
}

result_t jwifi_service_task_init(jrt_softc_t *sc)
{
    result_t rc;
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task_init: Enter\n"));
    rc = jtask_init(&sc->service_task, TASK_CLASS_DRIVER);

    if (rc)
    {
        DBG_E(DHOST_WIFI, ("jwifi_service_task_init: Init task fail %d\n", rc));

        sc->service_task = NULL;

        return rc;
    }
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task_init: OK\n"));

    return UWE_OK;
}

void jwifi_service_task_uninit(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("jwifi_service_task_uninit: Enter\n"));

    if (sc->service_task)
    {
        jwifi_service_task_stop(sc);
        jtask_uninit(sc->service_task);
    }

    sc->service_task = NULL;
    
    DBG_V(DHOST_WIFI, ("jwifi_service_task_uninit: OK\n"));
}
