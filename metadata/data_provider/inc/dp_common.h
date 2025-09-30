/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data Provider - Database header file
*  File Name           : dp_internal.h
*  Author              : D.G.Patel
*  Creation Date       : 10-Dec-2013
*
*  Description         : Common data types, prototypes, enums, structs for DB
*
******************************************************************************/
#ifndef _DP_COMMON_H_
#define _DP_COMMON_H_

/* ANSI includes */
#include <stdint.h>
#include <stdbool.h>

/* General includes */
#include "type.h"

#define MAX_TEMP_STRING_LENGTH      (64)
#define MAX_SERVICE_NAME            (64)
#define MAX_PRICE_INFO              (8 + 1)
#define MAX_TEMP_BUFFER             (2048)

#define CMDC_SERVICE_DELIVERY_TYPE_ABR_STR "abr"
#define CMDC_SERVICE_DELIVERY_TYPE_MULTICAST_STR "multicast"

#define CMDC_SERVICE_DELIVERY_RESTART_TYPE_EVENT_STR "event"
#define CMDC_SERVICE_DELIVERY_RESTART_TYPE_WINDOW_STR "window"

#endif /* _DP_COMMON_H_ */

