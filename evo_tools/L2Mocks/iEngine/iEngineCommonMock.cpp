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
 * iEngineCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
   for iEngine module. It uses Unique class object to handle C to CPP call transition.
 */

#include "iEngineCommonMock.h"

using namespace testing;

/* Global variable mock for g_epge_comp_id */
UBYTE g_epge_comp_id = 0;

static IEngineIxmlMockState g_ixml_mock_state;

extern "C" {

/* Mock Function Implementation - APPDebugRegisterCompXDebug */
STATUS APPDebugRegisterCompXDebug(const char* compName, UBYTE *compId)
{
    return (GetInstance<iEngineCommonMock>().APPDebugRegisterCompXDebug(compName, compId));
}

void iEngineIxmlMock_Reset(void)
{
    g_ixml_mock_state = IEngineIxmlMockState();
    ON_CALL(GetInstance<iEngineCommonMock>(), iEngineIxmlMock_SetParseSuccess(_))
        .WillByDefault([](BOOLEAN parse_success) {
            g_ixml_mock_state.parse_succeed = parse_success;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iEngineIxmlMock_SetPAITVersionNode(_, _))
        .WillByDefault([](const char *node_name, const char *ver_node_value) {
            g_ixml_mock_state.node_name = node_name;
            g_ixml_mock_state.ver_node_value = ver_node_value;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlParseBufferEx(_, _))
        .WillByDefault([](const char*, IXML_Document **ret_doc) -> int {
            if (g_ixml_mock_state.parse_succeed && ret_doc)
            {
                *ret_doc = &g_ixml_mock_state.doc;
                return 0;
            }
            return -1;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNode_getFirstChild(_))
        .WillByDefault([](IXML_Node*) -> IXML_Node* {
            return g_ixml_mock_state.parse_succeed ? &g_ixml_mock_state.pait_node : nullptr;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNode_getAttributes(_))
        .WillByDefault([](IXML_Node*) -> IXML_NamedNodeMap* {
            return g_ixml_mock_state.parse_succeed ? &g_ixml_mock_state.nn_map : nullptr;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNamedNodeMap_getNamedItem(_, _))
        .WillByDefault([](IXML_NamedNodeMap*, const char*) -> IXML_Node* {
            return g_ixml_mock_state.parse_succeed ? &g_ixml_mock_state.ver_attr_node : nullptr;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNode_getNodeName(_))
        .WillByDefault([](IXML_Node*) -> const char* {
            return g_ixml_mock_state.node_name;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNode_getNodeValue(_))
        .WillByDefault([](IXML_Node*) -> const char* {
            return g_ixml_mock_state.ver_node_value;
        });
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNode_getParentNode(_))
        .WillByDefault(Return(nullptr));
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNode_getChildNodes(_))
        .WillByDefault(Return(nullptr));
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNode_getNextSibling(_))
        .WillByDefault(Return(nullptr));
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNodeList_item(_, _))
        .WillByDefault(Return(nullptr));
    ON_CALL(GetInstance<iEngineCommonMock>(), iengine_ixmlNodeList_length(_))
        .WillByDefault(Return(0UL));
}

void iEngineIxmlMock_SetParseSuccess(BOOLEAN parse_success)
{
    GetInstance<iEngineCommonMock>().iEngineIxmlMock_SetParseSuccess(parse_success);
}

void iEngineIxmlMock_SetPAITVersionNode(const char *node_name,
                                        const char *ver_node_value)
{
    GetInstance<iEngineCommonMock>().iEngineIxmlMock_SetPAITVersionNode(node_name, ver_node_value);
}

/* Mock Function Implementations - iengine_ixml* */
IXML_Node *iengine_ixmlNode_getParentNode(IXML_Node *nodeptr)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNode_getParentNode(nodeptr));
}

const char *iengine_ixmlNode_getNodeName(IXML_Node *nodeptr)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNode_getNodeName(nodeptr));
}

const char *iengine_ixmlNode_getNodeValue(IXML_Node *nodeptr)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNode_getNodeValue(nodeptr));
}

IXML_NodeList *iengine_ixmlNode_getChildNodes(IXML_Node *nodeptr)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNode_getChildNodes(nodeptr));
}

IXML_Node *iengine_ixmlNode_getFirstChild(IXML_Node *nodeptr)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNode_getFirstChild(nodeptr));
}

IXML_Node *iengine_ixmlNode_getNextSibling(IXML_Node *nodeptr)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNode_getNextSibling(nodeptr));
}

IXML_NamedNodeMap *iengine_ixmlNode_getAttributes(IXML_Node *nodeptr)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNode_getAttributes(nodeptr));
}

void iengine_ixmlDocument_free(IXML_Document *doc)
{
    GetInstance<iEngineCommonMock>().iengine_ixmlDocument_free(doc);
}

IXML_Node *iengine_ixmlNamedNodeMap_getNamedItem(IXML_NamedNodeMap *nn_map,
                                                  const char *name)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNamedNodeMap_getNamedItem(nn_map, name));
}

void iengine_ixmlNamedNodeMap_free(IXML_NamedNodeMap *nn_map)
{
    GetInstance<iEngineCommonMock>().iengine_ixmlNamedNodeMap_free(nn_map);
}

IXML_Node *iengine_ixmlNodeList_item(IXML_NodeList *n_list, unsigned long index)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNodeList_item(n_list, index));
}

unsigned long iengine_ixmlNodeList_length(IXML_NodeList *n_list)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlNodeList_length(n_list));
}

void iengine_ixmlNodeList_free(IXML_NodeList *n_list)
{
    GetInstance<iEngineCommonMock>().iengine_ixmlNodeList_free(n_list);
}

void iengine_ixmlRelaxParser(char error_char)
{
    GetInstance<iEngineCommonMock>().iengine_ixmlRelaxParser(error_char);
}

int iengine_ixmlParseBufferEx(const char *buffer, IXML_Document **ret_doc)
{
    return (GetInstance<iEngineCommonMock>().iengine_ixmlParseBufferEx(buffer, ret_doc));
}

}
