/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_TICK_H
#define SII_TICK_H

#ifndef SII_PEER_SYSTEM_H
#include <sii/peer_system.h>
#endif

SII_BEGIN_C_LINKAGE

#define sii_get_tick_count() (sii_peer_tick_get_tick_count())

SII_END_C_LINKAGE

#endif
