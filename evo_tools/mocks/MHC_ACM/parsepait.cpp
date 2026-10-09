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
 * parsepait.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 06-08-2026
 *
 * @brief Mock function implementations for parsepait.c L1 test cases.
 *        Delegates all external C function calls to
 *        MHC_ACM_parsepaitMock singleton via GetInstance<>.
 *
 *        Functions covered by the 3 PRs under test:
 *          PR-1702: PAIT_getActiveEpgAppID, ReadStoredPaitXmlData,
 *                   FindTranspondersNode, FindFirstTranspondersNode,
 *                   FindApplicationNode, ExtractTransponderNames,
 *                   ExtractTransponderDefaultIndex
 *          PR-1707: PAIT_updatePaitVersionCheckStatus, PAIT_getNumberOfAppsInPAIT
 *          PR-1718: ExtractTransponderTuningData
 */

#include "parsepaitMock.h"

/* All definitions wrapped in extern "C" to guarantee C linkage. */
extern "C" {

/* -------------------------------------------------------------------------
 * Memory management
 * ------------------------------------------------------------------------- */

void *APIMalloc(size_t size)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APIMalloc(size);
}

void APIFree(void *ptr)
{
    GetInstance<MHC_ACM_parsepaitMock>().APIFree(ptr);
}

/* -------------------------------------------------------------------------
 * Flash file system (FFS)
 * ------------------------------------------------------------------------- */

FFS_ERROR APIFFS_Open(const UBYTE *filename, OPEN_MODE open_mode,
    const ULONG file_size, const BOOLEAN create,
    ULONG *file_id, const ULONG open_flag)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APIFFS_Open(
        filename, open_mode, file_size, create, file_id, open_flag);
}

FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
    ULONG *file_size)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APIFFS_GetFileInfo(
        filename, file_id, file_size);
}

FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,
    UBYTE *buf, ULONG *length)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APIFFS_Read(
        file_id, offset, buf, length);
}

FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,
    const UBYTE *buf, const ULONG length, const ULONG write_flag)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APIFFS_Write(
        file_id, offset, buf, length, write_flag);
}

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APIFFS_Close(file_id);
}

FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APIFFS_Delete(filename);
}

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .APIFFS_CreateDirectory(dir_name);
}

/* -------------------------------------------------------------------------
 * Event dispatch
 * ------------------------------------------------------------------------- */

STATUS APISendSelfEvent(ULONG event, void *payload, int payload_length)
{
    return GetInstance<MHC_ACM_parsepaitMock>().APISendSelfEvent(
        event, payload, payload_length);
}

/* -------------------------------------------------------------------------
 * Storage API
 * ------------------------------------------------------------------------- */

STATUS STORAGE_API_PutPAITTransponderListVersionInfo(
    _in_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .STORAGE_API_PutPAITTransponderListVersionInfo(info);
}

/* -------------------------------------------------------------------------
 * Local datasource
 * ------------------------------------------------------------------------- */

STATUS LocalDataSource_Open(void)
{
    return GetInstance<MHC_ACM_parsepaitMock>().LocalDataSource_Open();
}

STATUS LocalDataSource_Close(void)
{
    return GetInstance<MHC_ACM_parsepaitMock>().LocalDataSource_Close();
}

STATUS LocalDataSource_DeleteOrphanFiles(void)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .LocalDataSource_DeleteOrphanFiles();
}

/* -------------------------------------------------------------------------
 * AppInfo
 * ------------------------------------------------------------------------- */

ListError AppInfoList_Create(AppInfoList **list)
{
    return GetInstance<MHC_ACM_parsepaitMock>().AppInfoList_Create(list);
}

ListError AppInfoList_AddElement(AppInfoList *list, ApplicationInfo *appInfo)
{
    return GetInstance<MHC_ACM_parsepaitMock>().AppInfoList_AddElement(
        list, appInfo);
}

void CloneString(char **dst, char *src)
{
    GetInstance<MHC_ACM_parsepaitMock>().CloneString(dst, src);
}

STATUS CLIENT_GetDcssReprogrammingConfiguration(
    DCSS_REPROGRAMMING_CONFIGURATION *config)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .CLIENT_GetDcssReprogrammingConfiguration(config);
}

/* -------------------------------------------------------------------------
 * IXML node operations
 * ------------------------------------------------------------------------- */

const DOMString iengine_ixmlNode_getNodeName(IXML_Node *nodeptr)
{
    return (DOMString)GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNode_getNodeName(nodeptr);
}

const DOMString iengine_ixmlNode_getNodeValue(IXML_Node *nodeptr)
{
    return (DOMString)GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNode_getNodeValue(nodeptr);
}

IXML_Node *iengine_ixmlNode_getParentNode(IXML_Node *nodeptr)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNode_getParentNode(nodeptr);
}

IXML_NodeList *iengine_ixmlNode_getChildNodes(IXML_Node *nodeptr)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNode_getChildNodes(nodeptr);
}

IXML_Node *iengine_ixmlNode_getFirstChild(IXML_Node *nodeptr)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNode_getFirstChild(nodeptr);
}

IXML_Node *iengine_ixmlNode_getNextSibling(IXML_Node *nodeptr)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNode_getNextSibling(nodeptr);
}

IXML_NamedNodeMap *iengine_ixmlNode_getAttributes(IXML_Node *nodeptr)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNode_getAttributes(nodeptr);
}

/* -------------------------------------------------------------------------
 * IXML named-node-map operations
 * ------------------------------------------------------------------------- */

IXML_Node *iengine_ixmlNamedNodeMap_getNamedItem(
    IXML_NamedNodeMap *nnMap, const char *name)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNamedNodeMap_getNamedItem(nnMap, name);
}

void iengine_ixmlNamedNodeMap_free(IXML_NamedNodeMap *nnMap)
{
    GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNamedNodeMap_free(nnMap);
}

/* -------------------------------------------------------------------------
 * IXML node-list operations
 * ------------------------------------------------------------------------- */

unsigned long iengine_ixmlNodeList_length(IXML_NodeList *nList)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNodeList_length(nList);
}

IXML_Node *iengine_ixmlNodeList_item(IXML_NodeList *nList, ULONG index)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlNodeList_item(nList, index);
}

void iengine_ixmlNodeList_free(IXML_NodeList *nList)
{
    GetInstance<MHC_ACM_parsepaitMock>().iengine_ixmlNodeList_free(nList);
}

/* -------------------------------------------------------------------------
 * IXML document / parser operations
 * ------------------------------------------------------------------------- */

void iengine_ixmlRelaxParser(char errorChar)
{
    GetInstance<MHC_ACM_parsepaitMock>().iengine_ixmlRelaxParser(errorChar);
}

int iengine_ixmlParseBufferEx(const char *buffer, IXML_Document **retDoc)
{
    return GetInstance<MHC_ACM_parsepaitMock>()
        .iengine_ixmlParseBufferEx(buffer, retDoc);
}

void iengine_ixmlDocument_free(IXML_Document *doc)
{
    GetInstance<MHC_ACM_parsepaitMock>().iengine_ixmlDocument_free(doc);
}

} /* extern "C" */
