#ifndef _STORAGE_H_
#define _STORAGE_H_

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#if API >= 40
#include "xtvtypes.h"
#endif
#include "type.h"

/* structure for nvram blocked programs */
typedef struct _NVRAM_BLOCKED_CHANNEL
{
    UBYTE  _inuse_and_checksum;
    USHORT pseudo_channel;
} NVRAM_BLOCKED_CHANNEL;

/* NEW Structure to store / retrive the favourite channel */
typedef struct _NVRAM_FAVORITE_CHANNEL
 {
    UBYTE _inuse_and_checksum;
    UBYTE user_id;
    USHORT pseudo_ch;
} NVRAM_FAVORITE_CHANNEL;

typedef struct _NVRAM_GENERAL_SETTINGS_
{
	UBYTE _inuse_and_checksum;
    UBYTE user_id;
    USHORT broadcaster_network_id;
} NVRAM_GENERAL_SETTINGS;
#endif /* _STORAGE_H_ */

