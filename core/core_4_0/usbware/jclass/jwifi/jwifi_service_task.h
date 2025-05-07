#ifndef _JWIFI_SERVICE_TASK_H_INCLUDED_
#define _JWIFI_SERVICE_TASK_H_INCLUDED_

result_t jwifi_service_task_init(jrt_softc_t *sc);
void jwifi_service_task_uninit(jrt_softc_t *sc);
result_t jwifi_service_task_start(jrt_softc_t *sc);
void jwifi_service_task_stop(jrt_softc_t *sc);

#endif

