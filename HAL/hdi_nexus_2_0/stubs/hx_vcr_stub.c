/****************************************************************************
 *     Copyright (c) 1998-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hx_vcr_stub.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1 $
 * $brcm_Date: 6/16/09 12:27p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/stubs/hx_vcr_stub.c $
 *
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   6/16/09 12:27p cnovak
 * CSP236456: Adjust stubs for mw integration.
 *
 * 97454_NDS_HDI4_Integration/agadre_97454_NDS_HDI4/1   3/28/08 10:01a agadre
 * CSP155395: Add XTVFS stub functions.
 *
 * cnovak_97454_NDS_HDI4/1   3/20/08 2:34p cnovak
 * CSP156830:
 *
 ***************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"

#include "bstd.h"
#include "bkni.h"

BDBG_MODULE(hx_vcr_stub);

/****************************************************************************
    Debug Defines
****************************************************************************/

/****************************************************************************
    Defines and Constants
****************************************************************************/

/****************************************************************************
    Structures
****************************************************************************/

/****************************************************************************
    Context
****************************************************************************/

/****************************************************************************
    Static Function Prototypes
****************************************************************************/

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMVcrInit(void)
{
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIOpenRecordXt(XCONNECTION xconnection, UBYTE *path, FILE_OPEN_MODE mode, TAG *tag_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIStartRecordXt(TAG handle)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIStopRecordXt(TAG handle)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIOpenPlayXt(XCONNECTION xconnection, UBYTE *path_p, TAG *tag_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIStartPlayXt(TAG handle)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetPlaySpeedXt(TAG tag, LONG speed)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetPlayPositionXt(TAG tag, OFFSET_TYPE offset_type, LONG offset)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIGetPlayPositionXt(TAG tag, ULONG *offset_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIGetFileDurationXt(TAG tag, ULONG *duration_p)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIStopPlayXt(TAG tag)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDICloseFileXt(TAG tag)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISavePmtDataXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
    return FEATURE_NOT_SUPPORTED;
}

/****************************************************************************
****************************************************************************/
#include "xtvfsapi.h"

#if 0
XTVFSSTATUS
XTVFS_Init(void)
{
    return FEATURE_NOT_SUPPORTED;
}

XTVFSSTATUS
XTVFS_Delete(char *fileName)
{
    return FEATURE_NOT_SUPPORTED;
}

XTVFSSTATUS
XTVFS_Format(char *drive)
{
    return FEATURE_NOT_SUPPORTED;
}
#endif


