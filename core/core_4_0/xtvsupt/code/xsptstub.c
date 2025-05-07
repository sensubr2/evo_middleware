
/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE4.5
*  Task/Module Name    : xsptstub.c (XTV support stubs)
*  File Name           :
*  Author              : Ramesh Babu P
*  Originated          : 06/03/2009
*
*  Description         : To make the xtvsupt under compilation we added this stub
******************************************************************************/

/* ANSI includes */
#include <assert.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "tv_core.h"
#include "xpush_types.h" /* Needed for crievent.h */

/* Intramodule includes */
#include "plbsvm.h"
#include "recsvm.h"
#include "recmain.h"
#include "cridres.h"
#include "cmi_cmm.h"
#include "crcommon.h"
#include "crsmain.h"
#include "trgsvm.h"
#include "ca_core.h"

#define ASSERTING assert(0)

#ifndef ENABLE_XTV_SUPPORT
STATUS GetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version);
STATUS SetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version);
STATUS SaveRecMetaDataToDisk( XCONNECTION xconnection );
STATUS GetRecPmtTagByXconnection(XCONNECTION xconnection, void** tag );
STATUS SetRecPmtTagByXconnection(XCONNECTION xconnection, void* tag );
STATUS UpdateRecMetadataCopyFlag(XCONNECTION xconnection, BOOLEAN metadata_copy_flag);
#endif

#ifndef ENABLE_CRID_RESOLVER_SUPPORT
void CrsNotify_EIT_SC_Subtable_Complete(void)
{
    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CrsNotify_EIT_SC_Subtable_Complete", "CRID RESOLVER NOT SUPPORTED"));
}

STATUS SetJITWindow(ULONG jit_search_window)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetJITWindow", "CRID RESOLVER NOT SUPPORTED"));
    return FEATURE_NOT_SUPPORTED;
}

STATUS SetQuickSearchInterval(ULONG search_interval)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetQuickSearchInterval", "CRID RESOLVER NOT SUPPORTED"));
    return FEATURE_NOT_SUPPORTED;
}

/* All crid resolver functions are stubed here */
PUBFUNC XSTATUS CRIDRES_Add( _in_ XPUSH_CRID crid,
                            _in_  XCRID_HANDLE crid_handle )
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRIDRES_Add", "ASSERTING, CRID RESOLVER NOT SUPPORTED "));

    ASSERTING;
    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS CRIDRES_GetInfo( _in_ XCRIDRES_HANDLE handle, _out_ XRESOLVE_INFO *info )
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRIDRES_GetInfo", "ASSERTING, CRID RESOLVER NOT SUPPORTED"));
    ASSERTING;

    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS CRIDRES_ReleaseHandle (_in_ XCRIDRES_HANDLE handle )
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRIDRES_ReleaseHandle", "ASSERTING, CRID RESOLVER NOT SUPPORTED"));
    ASSERTING;

    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS CRIDRES_LocatorCancelled ( _in_ XCRID_HANDLE crid_handle,
                                           _in_ XPUSH_UCRID ucrid,  _in_ XLOCATOR_EVENT * event,
                                           _in_ XTIME * startTime )
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRIDRES_LocatorCancelled", "ASSERTING, CRID RESOLVER NOT SUPPORTED"));
    ASSERTING;

    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS CRIDRES_LocatorDelete ( _in_ XCRID_HANDLE crid_handle,
                                           _in_ XPUSH_UCRID ucrid,  _in_ XLOCATOR_EVENT * event,
                                           _in_ XTIME * startTime )
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRIDRES_LocatorDelete", "ASSERTING, CRID RESOLVER NOT SUPPORTED"));
    ASSERTING;

    return XSTATUS_ERROR;
}

PUBFUNC XSTATUS CRIDRES_Delete ( _in_ XCRID_HANDLE crid_handle )
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRIDRES_Delete", "ASSERTING, CRID RESOLVER NOT SUPPORTED"));
    ASSERTING;

    return XSTATUS_ERROR;
}

#endif /* !ENABLE_CRID_RESOLVER_SUPPORT */

#ifndef ENABLE_XTV_SUPPORT

STATUS PlbNewCAServiceStatus(XCONNECTION xconnection, PLAYBACK_CA_SERVICE_STATUS service_ca_status)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewCAServiceStatus", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbOpenPlayback(XCONNECTION xconnection, UBYTE *file_name, BOOLEAN drm_protected)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbOpenPlayback", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbStartPlayback(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbStartPlayback", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbStopPlayback(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbStopPlayback", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}


STATUS PlbEndPlayback(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbEndPlayback", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbSetPlayPosition(void *payload)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbSetPlayPosition", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbSetPlaySpeed(void *payload)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbSetPlaySpeed", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbNewAudioStatus(XCONNECTION xconnection, PLAYBACK_ES_STATUS audio_status)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewAudioStatus", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbNewVideoStatus(XCONNECTION xconnection, PLAYBACK_ES_STATUS video_status)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbNewVideoStatus", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS SetRecXconnection(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecXconnection", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS ClearRecXconnection(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearRecXconnection", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

void TrgXconnDestroyed(XCONNECTION xconnection)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TrgXconnDestroyed","XTV NOT SUPPORTED"));
}

STATUS PlbGetFileTag(XCONNECTION xconnection, TAG *file_tag)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbGetFileTag", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbReachedEOF(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbReachedEOF", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbReachedBOF(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlbReachedBOF", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS PlbNwReadTimeOut(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE," PlbNwReadTimeOut", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS RecOpenRecord(XCONNECTION xconnection, UBYTE *file_name, BOOLEAN drm_protected)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecOpenRecord", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS RecStartRecord(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecStartRecord", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS RecStopRecord(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecStopRecord", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS RecCloseFile(XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RecCloseFile", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS GetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetRecPMTVersionByXconnection", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS SetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecPMTVersionByXconnection", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS CORESetPlaySpeedLimitsXt (LONG minspeed,
                                     LONG maxspeed,
                                     ULONG step_granularity)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORESetPlaySpeedLimitsXt", "ASSERTING, XTV NOT SUPPORTED"));
    /* CQ 859333 - Assert is removed, as per HDI4 spec, this api shall be Called from drivers for both pvr and zapper boxes */

    return FEATURE_NOT_SUPPORTED;
}

void CORE_PurchaseDataBundle(USHORT event_id,
                             USHORT service_id,
                             USHORT transport_stream_id,
                             USHORT original_network_id,
                             UBYTE *purchase_bundle,
                             TAG connection)
{
    event_id            = event_id;
    service_id          = service_id;
    transport_stream_id = transport_stream_id;
    original_network_id = original_network_id;
    purchase_bundle     = purchase_bundle;
    connection          = connection;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_PurchaseDataBundle", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;
}

STATUS SaveRecMetaDataToDisk( XCONNECTION xconnection )
{
    xconnection = xconnection;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SaveRecMetaDataToDisk", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS GetRecPmtTagByXconnection(XCONNECTION xconnection, void** tag )
{
    xconnection = xconnection;
    tag         = tag;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetRecPmtTagByXconnection", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS SetRecPmtTagByXconnection(XCONNECTION xconnection, void* tag )
{
    xconnection = xconnection;
    tag         = tag;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecPmtTagByXconnection", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}

STATUS UpdateRecMetadataCopyFlag(XCONNECTION xconnection, BOOLEAN metadata_copy_flag)
{
    xconnection        = xconnection;
    metadata_copy_flag = metadata_copy_flag;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRecMetadataCopyFlag", "ASSERTING, XTV NOT SUPPORTED"));
    ASSERTING;

    return FEATURE_NOT_SUPPORTED;
}
#endif /* !ENABLE_XTV_SUPPORT */

