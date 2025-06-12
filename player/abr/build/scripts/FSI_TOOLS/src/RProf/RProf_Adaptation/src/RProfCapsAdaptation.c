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

#include <RProf.h>

#ifdef RPROF_CONFIG_ENABLE

#include <string.h>

#include <RProfCapsAdaptation.h>
#include <RProfTypes.h>

#define VERSION_MEM  "Version 1.0 Beta"
#define VERSION_CAPS "Version 1.1 Beta"

#define FEATURES_NB  2

static rprof_caps_field_t caps_fields[FEATURES_NB]=
{
    { RPROF_MEMORY_MSG_ID, "MEMORY", VERSION_MEM  },
    { RPROF_CAPS_MSG_ID,   "CAPS",   VERSION_CAPS }
};

rprof_caps_field_t * RPROF_ADAPTATION_getCaps( int * nbCaps )
{
    *nbCaps = FEATURES_NB;
    return caps_fields;
}

#endif
