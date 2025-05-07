#include "stdafx.h"
#include <assert.h>

#include "type.h"
#include "hditype.h"
#include "hdiusrio.h"
#include "apinvram.h"
#include "core_env.h"

HDI_STATUS HDIAllocateNvram(ULONG length);
void HDIDeAllocateNvram();
void CheckNvramOffsetLength(ULONG offset, ULONG length);

static UBYTE* nvramptr = NULL;

HDI_STATUS HDIReadNvramXt (ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    MOCK(3,(IN(offset),IN(length),RAW_MEM(OUT,nvram_data_p,length)));

    CheckNvramOffsetLength(offset, length);
    memcpy(nvram_data_p, (nvramptr+offset), length);

    return OK;
}

HDI_STATUS HDIReadNvram (USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
    MOCK(3,(IN(offset),IN(length),RAW_MEM(OUT,nvram_data_p,length)));

    return( HDIReadNvramXt(offset, length, nvram_data_p) );
}

HDI_STATUS HDIWriteNvramXt (ULONG offset, ULONG length, UBYTE *nvram_data_p)
{
    MOCK(3,(IN(offset),IN(length),RAW_MEM(IN,nvram_data_p,length)));

    CheckNvramOffsetLength(offset, length);
    memcpy((nvramptr+offset), nvram_data_p, length);

    return OK;
}

HDI_STATUS HDIWriteNvram (USHORT offset, USHORT length, UBYTE *nvram_data_p)
{
    MOCK(3,(IN(offset),IN(length),RAW_MEM(IN,nvram_data_p,length)));

    return( HDIWriteNvramXt(offset, length, nvram_data_p) );
}

HDI_STATUS HDIActivateFrontPanelLED (LED_TYPE led,
                                     BOOLEAN  state)
{
    return (OK);
}

HDI_STATUS HDIAllocateNvram(ULONG length)
{
    nvramptr = (UBYTE *)malloc(length);
    memset(nvramptr, 0x00, length);

    return OK;
}

void HDIDeAllocateNvram()
{
    free(nvramptr);
}

void CheckNvramOffsetLength(ULONG offset, ULONG length)
{
    assert((offset + length < MAX_NVRAM_SIZE) || (length != 0));
}
