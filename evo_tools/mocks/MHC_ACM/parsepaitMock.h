/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * parsepaitMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 06-08-2026
 *
 * @brief Mock class header for GTest L1 test cases for parsepait.c.
 *        Provides mock methods for all external dependencies called from
 *        the public functions added/modified by PRs 1702, 1707, and 1718:
 *          - PAIT_updatePaitVersionCheckStatus()  [PR-1707]
 *          - PAIT_getNumberOfAppsInPAIT()         [PR-1707]
 *          - PAIT_getActiveEpgAppID()             [PR-1702]
 *          - PAIT_storePAITXml()                  [PR-1702/1707]
 *          - ReadStoredPaitXmlData()              [PR-1702]
 *          - FindTranspondersNode()               [PR-1702]
 *          - FindFirstTranspondersNode()          [PR-1702]
 *          - FindApplicationNode()                [PR-1702]
 *          - ExtractTransponderNames()            [PR-1702]
 *          - ExtractTransponderDefaultIndex()     [PR-1702]
 *          - ExtractTransponderTuningData()       [PR-1718]
 */

#ifndef PARSEPAIT_MOCK_HEADER
#define PARSEPAIT_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"
#include "ciscosafecMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MHC_ACM */
#include "appinfo.h"
#include "datasource.h"
#include "ixml.h"
#include "acmpaitdata.h"
#include "appcatalog.h"
#include "applog.h"

/* AppEngine */
#include "appevent.h"
#include "mhcclient.h"

/* -------------------------------------------------------------------------
 * Forward declarations for public parsepait.c APIs under test.
 * These functions are defined in parsepait.c (SOURCE_FILE) and do not have
 * a dedicated header of their own.
 * -------------------------------------------------------------------- */
void   PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status);
int    PAIT_getNumberOfAppsInPAIT(void);
STATUS PAIT_getActiveEpgAppID(UBYTE *activeEpgId);
void   PAIT_storePAITXml(UBYTE *fileData, ULONG fileLength);
BOOLEAN PAIT_checkVersion(UBYTE *paitData);
STATUS ReadStoredPaitXmlData(UBYTE **xml_data, ULONG *xml_length);
IXML_Node *FindTranspondersNode(IXML_Node *node, const char *target_type);
IXML_Node *FindFirstTranspondersNode(IXML_Node *node);
IXML_Node *FindApplicationNode(IXML_Node *applications_node,
                               UBYTE app_type, UBYTE app_id);
STATUS ExtractTransponderNames(IXML_Node *transponders_node,
                               UBYTE *entry_point_names,
                               USHORT entry_point_size,
                               USHORT capacity,
                               USHORT *out_count);
STATUS ExtractTransponderDefaultIndex(IXML_Node *transponders_node,
                                      USHORT *default_index);
PAIT_TRNSPONDER_PARSE_STATUS ExtractTransponderTuningData(
    IXML_Node *transponders_node,
    SATELLITE_DELIVERY *default_entry_point,
    USHORT capacity);

#ifdef __cplusplus
}
#endif

/**
 * @brief Mock class for all external functions called by parsepait.c
 *        (specifically the functions introduced/modified by PRs 1702, 1707, 1718).
 */
class MHC_ACM_parsepaitMock
    : public virtual EvoModuleMock,
      public ciscosafecMock
{
public:
    /* -----------------------------------------------------------------------
     * Memory management
     * -------------------------------------------------------------------- */
    MOCK_METHOD(void *, APIMalloc, (size_t size), ());
    MOCK_METHOD(void,   APIFree,   (void *ptr), ());

    /* -----------------------------------------------------------------------
     * Flash file system (FFS)
     * -------------------------------------------------------------------- */
    MOCK_METHOD(FFS_ERROR, APIFFS_Open,
        (const UBYTE *filename, OPEN_MODE open_mode,
         ULONG file_size, BOOLEAN create,
         ULONG *file_id, ULONG open_flag), ());

    MOCK_METHOD(FFS_ERROR, APIFFS_GetFileInfo,
        (const UBYTE *filename, ULONG *file_id, ULONG *file_size), ());

    MOCK_METHOD(FFS_ERROR, APIFFS_Read,
        (ULONG file_id, ULONG offset, UBYTE *buf, ULONG *length), ());

    MOCK_METHOD(FFS_ERROR, APIFFS_Write,
        (ULONG file_id, ULONG offset, const UBYTE *buf,
         ULONG length, ULONG write_flag), ());

    MOCK_METHOD(FFS_ERROR, APIFFS_Close,   (ULONG file_id), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_Delete,  (const UBYTE *filename), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_CreateDirectory, (UBYTE *dir_name), ());

    /* -----------------------------------------------------------------------
     * Event dispatch
     * -------------------------------------------------------------------- */
    MOCK_METHOD(STATUS, APISendSelfEvent,
        (ULONG event, void *payload, int payload_length), ());

    /* -----------------------------------------------------------------------
     * Storage API
     * -------------------------------------------------------------------- */
    MOCK_METHOD(STATUS, STORAGE_API_PutPAITTransponderListVersionInfo,
        (STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info), ());

    /* -----------------------------------------------------------------------
     * Local datasource
     * -------------------------------------------------------------------- */
    MOCK_METHOD(STATUS, LocalDataSource_Open,              (), ());
    MOCK_METHOD(STATUS, LocalDataSource_Close,             (), ());
    MOCK_METHOD(STATUS, LocalDataSource_DeleteOrphanFiles, (), ());

    /* -----------------------------------------------------------------------
     * AppInfo
     * -------------------------------------------------------------------- */
    MOCK_METHOD(ListError, AppInfoList_Create, (AppInfoList **list), ());
    MOCK_METHOD(ListError, AppInfoList_AddElement,
        (AppInfoList *list, ApplicationInfo *appInfo), ());
    MOCK_METHOD(void, CloneString, (char **dst, char *src), ());

    /* -----------------------------------------------------------------------
     * client_cfg
     * -------------------------------------------------------------------- */
    MOCK_METHOD(STATUS, CLIENT_GetDcssReprogrammingConfiguration,
        (DCSS_REPROGRAMMING_CONFIGURATION *config), ());

    /* -----------------------------------------------------------------------
     * IXML node operations
     * -------------------------------------------------------------------- */
    MOCK_METHOD(const char *, iengine_ixmlNode_getNodeName,
        (IXML_Node *nodeptr), ());

    MOCK_METHOD(const char *, iengine_ixmlNode_getNodeValue,
        (IXML_Node *nodeptr), ());

    MOCK_METHOD(IXML_Node *, iengine_ixmlNode_getParentNode,
        (IXML_Node *nodeptr), ());

    MOCK_METHOD(IXML_NodeList *, iengine_ixmlNode_getChildNodes,
        (IXML_Node *nodeptr), ());

    MOCK_METHOD(IXML_Node *, iengine_ixmlNode_getFirstChild,
        (IXML_Node *nodeptr), ());

    MOCK_METHOD(IXML_Node *, iengine_ixmlNode_getNextSibling,
        (IXML_Node *nodeptr), ());

    MOCK_METHOD(IXML_NamedNodeMap *, iengine_ixmlNode_getAttributes,
        (IXML_Node *nodeptr), ());

    /* -----------------------------------------------------------------------
     * IXML named-node-map operations
     * -------------------------------------------------------------------- */
    MOCK_METHOD(IXML_Node *, iengine_ixmlNamedNodeMap_getNamedItem,
        (IXML_NamedNodeMap *nnMap, const char *name), ());

    MOCK_METHOD(void, iengine_ixmlNamedNodeMap_free,
        (IXML_NamedNodeMap *nnMap), ());

    /* -----------------------------------------------------------------------
     * IXML node-list operations
     * -------------------------------------------------------------------- */
    MOCK_METHOD(ULONG,      iengine_ixmlNodeList_length,
        (IXML_NodeList *nList), ());

    MOCK_METHOD(IXML_Node *, iengine_ixmlNodeList_item,
        (IXML_NodeList *nList, ULONG index), ());

    MOCK_METHOD(void, iengine_ixmlNodeList_free,
        (IXML_NodeList *nList), ());

    /* -----------------------------------------------------------------------
     * IXML document / parser operations
     * -------------------------------------------------------------------- */
    MOCK_METHOD(void, iengine_ixmlRelaxParser, (char errorChar), ());

    MOCK_METHOD(int,  iengine_ixmlParseBufferEx,
        (const char *buffer, IXML_Document **retDoc), ());

    MOCK_METHOD(void, iengine_ixmlDocument_free, (IXML_Document *doc), ());

};

#endif /* PARSEPAIT_MOCK_HEADER */
