#include <stdio.h>
#include <string.h>
#include "ndstypes.h"
#include "xporting.h"
#include "nsk2hdi_bl.h"

#if 1
#define NSK2HDI_DEBUG_PRINT printf
#else
#define NSK2HDI_DEBUG_PRINT 
#endif

NSK2HDI_STATUS NSK2HDI_BL_GetHashCapabilities(
                                        NDS_ULONG   request_id,
                                        NDS_ULONG  *desc_size,
                                        NDS_UBYTE  *desc
                                        )
{
    return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_BL_InitializeHashOperation(
                                                  NDS_ULONG	desc_size,
                                                  NDS_UBYTE	*desc
                                                  )
{
    return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_BL_PerformHashOperation(
                                        NDS_ULONG           data_size,
                                        const NDS_UBYTE     *data
                                        )
{
    return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_BL_CompleteHashOperation(
                                        NDS_ULONG           data_size,
                                        const NDS_UBYTE     *data,
                                        NDS_ULONG           *digest_size,
                                        NDS_UBYTE           *digest
                                        )
{
    return NSK2HDI_STATUS_OK;
}