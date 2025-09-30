/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name          :  MediaGateWay
*  Task/Module Name      :  CASM/xp_tests
*  File Name             :  test_vg_constructor.c
*  Author                :  Pramod Mohan
*
*  Description           :  File which have novaprova test cases for vg_constructor.c
*                        :
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "vg_cadrm_api.h"
#ifdef ENABLE_DRMSAC_SUPPORT
#include "vgc_drm.h"
#endif
 
#include "pmtclass.h"
#include "n3t008.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "casm_ev.h"
#include "vg_session.h"
#include "vg_constructor.h"
#ifdef ENABLE_DRMSAC_SUPPORT
#include "ca_drm_license.h"
#endif
#include "vg_freelist.h"
/*#include "vg_cadrm_types.h" */

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"


#define VG_SESSION_SERVICE_INFO_DESC_TAG                0x2BU /* service info descriptor */
#define MAX_BYTE_VALUE    255



static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}


static int tear_down(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}


static void test_VGSS_GetOperationDetails_Transcode_CheckForDrmContent(void)
{
    SESSION_INFO session_info = {0};
    OPERATION_INFO oper_info = {0};

    session_info.sessionType = SESSION_TYPE_DRM_TRANSCODE;
    session_info.drm_session_info.drm_protected = TRUE;

    VGSS_GetOperationDetails(&session_info,&oper_info);

    NP_ASSERT_EQUAL(oper_info.operation_type, VG_SESSION_OPERATION_TRANSCODE);

    NP_ASSERT_EQUAL(oper_info.sourceType, VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE);

    NP_ASSERT_EQUAL(oper_info.srcProtectionType, VG_SESSION_DRM_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetProtectionType, VG_SESSION_DRM_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetType, VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE);

}

static void test_VGSS_GetOperationDetails_Record_CheckForDrmContent(void)
{
    SESSION_INFO session_info = {0};
    OPERATION_INFO oper_info = {0};

    session_info.sessionType = SESSION_TYPE_DRM_RECORD;

    VGSS_GetOperationDetails(&session_info,&oper_info);

    NP_ASSERT_EQUAL(oper_info.operation_type, VG_SESSION_OPERATION_RECORD);

    NP_ASSERT_EQUAL(oper_info.sourceType, VG_SESSION_CONTENT_SOURCE_LINEAR);

    NP_ASSERT_EQUAL(oper_info.srcProtectionType, VG_SESSION_CA_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetProtectionType, VG_SESSION_DRM_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetType, VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE);
}


static void test_VGSS_GetOperationDetails_Playback_CheckForDrmContent(void)
{
    SESSION_INFO session_info = {0};
    OPERATION_INFO oper_info = {0};

    session_info.sessionType = SESSION_TYPE_DRM_PLAYBACK;
		
    VGSS_GetOperationDetails(&session_info,&oper_info);

    NP_ASSERT_EQUAL(oper_info.operation_type, VG_SESSION_OPERATION_PLAYBACK);

    NP_ASSERT_EQUAL(oper_info.sourceType, VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE);

    NP_ASSERT_EQUAL(oper_info.srcProtectionType, VG_SESSION_DRM_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetProtectionType, VG_SESSION_NO_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetType, VG_SESSION_CONTENT_TARGET_VIEWING);
}

static void test_VGSS_GetOperationDetails_PlaybackExport_CheckForDrmContent(void)
{
    SESSION_INFO session_info = {0};
    OPERATION_INFO oper_info = {0};

    session_info.sessionType = SESSION_TYPE_PLAYBACK_EXPORT;
    session_info.drm_session_info.drm_protected = TRUE;	
	
    VGSS_GetOperationDetails(&session_info,&oper_info);

    NP_ASSERT_EQUAL(oper_info.operation_type, VG_SESSION_OPERATION_TRANSCODE);

    NP_ASSERT_EQUAL(oper_info.sourceType, VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE);

    NP_ASSERT_EQUAL(oper_info.srcProtectionType, VG_SESSION_DRM_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetProtectionType, VG_SESSION_DRM_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetType, VG_SESSION_CONTENT_TARGET_NETWORK);
}


static void test_VGSS_GetOperationDetails_PlaybackExport_CheckForCAContent(void)
{
    SESSION_INFO session_info = {0};
    OPERATION_INFO oper_info = {0};

    session_info.sessionType = SESSION_TYPE_PLAYBACK_EXPORT;
    session_info.drm_session_info.drm_protected = FALSE;	

    VGSS_GetOperationDetails(&session_info,&oper_info);

    NP_ASSERT_EQUAL(oper_info.operation_type, VG_SESSION_OPERATION_TRANSCODE);

    NP_ASSERT_EQUAL(oper_info.sourceType, VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE);

    NP_ASSERT_EQUAL(oper_info.srcProtectionType, VG_SESSION_CA_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetProtectionType, VG_SESSION_DRM_PROTECTION);

    NP_ASSERT_EQUAL(oper_info.targetType, VG_SESSION_CONTENT_TARGET_NETWORK);
}
