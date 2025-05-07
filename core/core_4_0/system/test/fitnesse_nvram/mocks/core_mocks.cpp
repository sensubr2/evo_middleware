#include <assert.h>
#include "stdafx.h"

#include "type.h"
#include "apitype.h"

/* define size of nvram */
UBYTE memory_manager_ram[32*1024];

STATUS APISetHandlerList(const EVENTHDL *h)
{
    return (OK);
}

STATUS APISetDefaultHandlerList(const EVENTHDL *h)
{
    return (OK);
}