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
 * iEngineCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock Class declaration for GTest L2 Test cases
   for iEngine module. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef IENGINE_COMMON_MOCK_H
#define IENGINE_COMMON_MOCK_H

#include <gmock/gmock.h>
#include "../EvoMockBase.h"

extern "C" {
#include "type.h"
#include "apitype.h"
#include "ixml.h"

void iEngineIxmlMock_Reset(void);
void iEngineIxmlMock_SetParseSuccess(BOOLEAN parse_success);
void iEngineIxmlMock_SetPAITVersionNode(const char *node_name, const char *ver_node_value);
}

typedef struct
{
    BOOLEAN           parse_succeed;
    IXML_Document     doc;
    IXML_Node         pait_node;
    IXML_NamedNodeMap nn_map;
    IXML_Node         ver_attr_node;
    const char       *node_name;
    const char       *ver_node_value;
} IEngineIxmlMockState;

class iEngineCommonMock : public EvoModuleMock
{
public:
    iEngineCommonMock() {}
    ~iEngineCommonMock() override {}

    /* Mock Method Declarations */
    MOCK_METHOD(STATUS, APPDebugRegisterCompXDebug, (const char* compName, UBYTE *compId), ());
    MOCK_METHOD(void, iEngineIxmlMock_SetParseSuccess, (BOOLEAN parse_success), ());
    MOCK_METHOD(void, iEngineIxmlMock_SetPAITVersionNode, (const char *node_name, const char *ver_node_value), ());
    MOCK_METHOD(IXML_Node*, iengine_ixmlNode_getParentNode, (IXML_Node *nodeptr), ());
    MOCK_METHOD(const char*, iengine_ixmlNode_getNodeName, (IXML_Node *nodeptr), ());
    MOCK_METHOD(const char*, iengine_ixmlNode_getNodeValue, (IXML_Node *nodeptr), ());
    MOCK_METHOD(IXML_NodeList*, iengine_ixmlNode_getChildNodes, (IXML_Node *nodeptr), ());
    MOCK_METHOD(IXML_Node*, iengine_ixmlNode_getFirstChild, (IXML_Node *nodeptr), ());
    MOCK_METHOD(IXML_Node*, iengine_ixmlNode_getNextSibling, (IXML_Node *nodeptr), ());
    MOCK_METHOD(IXML_NamedNodeMap*, iengine_ixmlNode_getAttributes, (IXML_Node *nodeptr), ());
    MOCK_METHOD(void, iengine_ixmlDocument_free, (IXML_Document *doc), ());
    MOCK_METHOD(IXML_Node*, iengine_ixmlNamedNodeMap_getNamedItem, (IXML_NamedNodeMap *nn_map, const char *name), ());
    MOCK_METHOD(void, iengine_ixmlNamedNodeMap_free, (IXML_NamedNodeMap *nn_map), ());
    MOCK_METHOD(IXML_Node*, iengine_ixmlNodeList_item, (IXML_NodeList *n_list, unsigned long index), ());
    MOCK_METHOD(unsigned long, iengine_ixmlNodeList_length, (IXML_NodeList *n_list), ());
    MOCK_METHOD(void, iengine_ixmlNodeList_free, (IXML_NodeList *n_list), ());
    MOCK_METHOD(void, iengine_ixmlRelaxParser, (char error_char), ());
    MOCK_METHOD(int, iengine_ixmlParseBufferEx, (const char *buffer, IXML_Document **ret_doc), ());
};

#endif // IENGINE_COMMON_MOCK_H
