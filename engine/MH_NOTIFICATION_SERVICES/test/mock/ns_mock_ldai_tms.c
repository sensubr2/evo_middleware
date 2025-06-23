

/* Added this define to enable appropirate data types */
#define FEATURE_LINEAR_DAI

#include <string.h>
#include "type.h"
#include "ldai_tms.h"
#include "rnc_msg.h"
#include "rnc_err.h"
#include "svmldai.h"
#include "ca_core.h"
#include "xtvtypes.h"


/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global Variables
 ****************************************************************************/

/*****************************************************************************
 Function definitions
 ****************************************************************************/
 
void CORE_DisableSISubTable(HANDLE handle)
{
    /*in ordered to avoid compilation warning */
    handle = handle;
}

UBYTE *CORE_LockSISubTable(HANDLE subtable_tag)
{
    /*in ordered to avoid compilation warning */
    subtable_tag = subtable_tag;
    /* return TMS Subtable id */
    return (UBYTE *)0xBB;
}

void CORE_UnlockSISubTable(HANDLE subtable_tag)
{
    /*in ordered to avoid compilation warning */
    subtable_tag = subtable_tag;
}

HANDLE CORE_GetNormalizedRequestHandle(HANDLE hSectionRequest)
{
    /*in ordered to avoid compilation warning */
    hSectionRequest = hSectionRequest;

    return (HANDLE)0xFFFF;
}

USHORT CORE_FreeSubtableSections(HANDLE hSectionRequest)
{
    /*in ordered to avoid compilation warning */
    hSectionRequest = hSectionRequest;

    return (USHORT)OK;
}

HANDLE CORE_EnableSISubTableBySectFiltParams(
    ULONG xconn,
    USHORT PID,
    USHORT tableID,
    SECTION_FILTER_REQ_PARAMS *sect_filt_params,
    PROCESS_SECTION_DATA processSectionsdataClbk)
{
    /*in ordered to avoid compilation warning */
    xconn = xconn;
    PID = PID;
    tableID = tableID;
    sect_filt_params = sect_filt_params;
    processSectionsdataClbk = processSectionsdataClbk;

    return (HANDLE)0xFFFF;
}

