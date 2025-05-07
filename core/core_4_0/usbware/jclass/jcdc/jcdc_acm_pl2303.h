/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JCDC_ACM_PL2303_H_
#define _JCDC_ACM_PL2303_H_

#include <uw_types.h>
#include "jcdc_acm.h"

result_t jcdc_acm_pl2303_init(jcdc_acm_softc_t *sc);
result_t jcdc_acm_pl2303_check_baudrate(jcdc_acm_softc_t *sc, uint32_t rate);
    
#endif

