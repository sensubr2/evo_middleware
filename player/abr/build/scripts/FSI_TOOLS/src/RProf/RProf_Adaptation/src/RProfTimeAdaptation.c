/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#include "RProf.h"

#ifdef RPROF_CONFIG_ENABLE

#include <string.h>
#include <sys/time.h>

#include "RProfTimeAdaptation.h"
#include "RProfTypes.h"

rprof_time_t getAdaptationTime( void )
{
    struct timeval tv;
    rprof_time_t rpt;

    if ( 0 == gettimeofday( &tv, NULL ) )
    {
        rpt.minutes = (int)(tv.tv_sec / 60);
        rpt.seconds = (char)(tv.tv_sec - (rpt.minutes * 60));
        rpt.millis  = (short)(tv.tv_usec / 1000);
    }
    else
    {
        rpt.minutes = 0;
        rpt.seconds = 0;
        rpt.millis  = 0;
    }

    return rpt;
}

#endif
