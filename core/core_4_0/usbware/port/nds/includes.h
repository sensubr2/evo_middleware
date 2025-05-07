/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _INCLUDES_H_
#define _INCLUDES_H_

#ifdef CONFIG_TYPES
#define CONFIG_T_TYPE_SUPPORT 1
#endif

#include <string.h>
#include <stdarg.h>
/*#include <stdio.h>
#include <stdlib.h>*/
#include <nds_includes.h>

#ifdef CONFIG_XTVFS
#include <xtype.h>
#endif

#include <uw_types.h>
#include <uw_types_util.h>
#include <port.h>
#include <uw_lists.h>
#include <uw_errno.h>
#include <uw_debug.h>
#include <port/os/port_net_dev.h>
#include <jos/jos_internal.h>
#include "internal.h"

#endif

