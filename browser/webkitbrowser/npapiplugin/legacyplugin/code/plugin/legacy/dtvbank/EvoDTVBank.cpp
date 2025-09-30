/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  NPAPI Plugin - TV pay plugin
*  File Name           :  EvoDTVBank.cpp
*  Author              :
*
*  Description         : This Plugin exposes secured TV PAY Banking related methods.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#define WK_DBG_LEVEL 3

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
// Unix Socket related headers
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <errno.h>

// C++ headers
#include <cstring>
#include <string>

extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicontext.h"
#include "apidld.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"
#include "appams.h"
#include "appevent.h"

#include "wkdebug.h"
#include "wkcfg.h"
#ifdef WEBKIT_BROWSER_ENABLE_DTVBANK_PLUGIN
#include "CRC8.h"
#include "TVPayTypes.h"
#endif // WEBKIT_BROWSER_ENABLE_DTVBANK_PLUGIN
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoLegacyPluginScript.h"
#include "EvoDTVBank.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_DTV_DBG(x)

/**********************************Defines****************************************************/

#ifdef WEBKIT_BROWSER_ENABLE_DTVBANK_PLUGIN

#define DTVBANK_responseString_READ_LENGTH (128)
#define DTVBANK_RESULT "result"
#define DTVBANK_RESPONSE_CODE "response_code"
#define DTVBANK_XML_RES "trans_out_xml"

// Default IPC socket timeout to be used.
#ifndef WEBKIT_DTVBANK_TRANSACT_TIMEOUT_SEC
#define WEBKIT_DTVBANK_TRANSACT_TIMEOUT_SEC 5
#endif

enum
{
    METHODID_TRANSACT,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8* f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "transact"
};

static int getLastError();
static LONG readTvPaySocket(ULONG desc, sockaddr_in* serverAddress,
    BOOLEAN* isValid, TVP_MSG_TRANS_RESPONSE* transactResponse);
static LONG handleTvpaySocketTransaction(TVP_MSG_TRANS_REQUEST* transactRequest,
    BOOLEAN* isValid, TVP_MSG_TRANS_RESPONSE* transactResponse);
static void addEscapeCharacter(UBYTE* src, UBYTE** replaced);
static bool validateTransactParams(const NPVariant* args, uint32_t argCount);

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoDTVBank, _npclass);

NPObject* EvoDTVBank::Allocate(NPP, NPClass*)
{
    WK_ENTRY_DBG();
    EvoDTVBank& obj = *new EvoDTVBank();
    WK_EXIT_DBG();
    return &obj;
}

EvoDTVBank::EvoDTVBank()
{
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;
    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                    NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
}

    WK_EXIT_DBG();
}

EvoDTVBank::~EvoDTVBank()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

bool EvoDTVBank::hasMethod(NPIdentifier name)
{
    bool returnValue = false;

    WK_ENTRY_DBG();
    WK_DBG(("NUM_METHOD_IDENTIFIERS : [%d] ",NUM_METHOD_IDENTIFIERS));

    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]) {
            returnValue = true;
            break;
        }
    }

    if (returnValue == false){
        WK_ERROR_DBG(("No Matching Method"));
}

    WK_EXIT_DBG();
    return returnValue;
}

bool EvoDTVBank::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
                    NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_TRANSACT]
            && validateTransactParams(args, argCount)) {
        retValue =  transact(args, result);
    } else {
        WK_ERROR_DBG(("NO Matching Method"));
}

    WK_EXIT_DBG();

    return retValue;
}

// Below portion of code is copied from NetFront's TVBank plugin.
//Little-bit flow changed for readability and adopted C++ coding guideliess

bool EvoDTVBank::transact(const NPVariant* args, NPVariant* result)
{
    TVP_MSG_TRANS_REQUEST* transactRequest = 0;
    TVP_MSG_TRANS_RESPONSE* transactResponse = 0;;

    // Initialize with null. Refer NetFront Plugin
    NULL_TO_NPVARIANT(*result);

    transactRequest = static_cast<TVP_MSG_TRANS_REQUEST*>(NPN_MemAlloc(sizeof(TVP_MSG_TRANS_REQUEST)));

    if (!transactRequest) {
        WK_ERROR_DBG(("Failed to allocate memory for "
            "TVP_MSG_TRANS_REQUEST size : [%d]",sizeof(TVP_MSG_TRANS_REQUEST)));
    } else {
        transactResponse = static_cast<TVP_MSG_TRANS_RESPONSE*>(NPN_MemAlloc(sizeof(TVP_MSG_TRANS_RESPONSE)));

        if (!transactResponse) {
            WK_ERROR_DBG(("Failed to allocate memory for "
                "TVP_MSG_TRANS_RESPONSE size : [%d]",sizeof(TVP_MSG_TRANS_RESPONSE)));
        } else {
            memset(transactRequest, 0x00, sizeof(TVP_MSG_TRANS_REQUEST));
            memset(transactResponse, 0x00, sizeof(TVP_MSG_TRANS_RESPONSE));

            strncpy(reinterpret_cast<char*>(transactRequest->request.tpp_addr),
                NPVARIANT_TO_STRING(args[0]).UTF8Characters, NPVARIANT_TO_STRING(args[0]).UTF8Length);
            if (NPVARIANT_IS_STRING(args[1])) {
                transactRequest->request.tpp_port = CovertNPStringToInteger(NPVARIANT_TO_STRING(args[1]));
            } else {
                transactRequest->request.tpp_port = static_cast<int>(NPVARIANT_TO_DOUBLE(args[1]));
            }            
            if (NPVARIANT_IS_STRING(args[2])) {
                transactRequest->request.time_out = CovertNPStringToInteger(NPVARIANT_TO_STRING(args[2]));
            } else {
                transactRequest->request.time_out = static_cast<int>(NPVARIANT_TO_DOUBLE(args[2]));      
            }
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_info.aucAccountOut),
                NPVARIANT_TO_STRING(args[3]).UTF8Characters, NPVARIANT_TO_STRING(args[3]).UTF8Length);
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_info.aucAccountIn),
                NPVARIANT_TO_STRING(args[4]).UTF8Characters, NPVARIANT_TO_STRING(args[4]).UTF8Length);
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_info.aucTransPassword),
                NPVARIANT_TO_STRING(args[5]).UTF8Characters, NPVARIANT_TO_STRING(args[5]).UTF8Length);
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_info.aucCardValidDate),
                NPVARIANT_TO_STRING(args[6]).UTF8Characters, NPVARIANT_TO_STRING(args[6]).UTF8Length);
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_info.aucDynamicPassword),
                NPVARIANT_TO_STRING(args[7]).UTF8Characters, NPVARIANT_TO_STRING(args[7]).UTF8Length);
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_info.aucRandomNum),
                NPVARIANT_TO_STRING(args[8]).UTF8Characters, NPVARIANT_TO_STRING(args[8]).UTF8Length);
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_info.aucCVN2),
                NPVARIANT_TO_STRING(args[9]).UTF8Characters, NPVARIANT_TO_STRING(args[9]).UTF8Length);
            strncpy(reinterpret_cast<char*>(transactRequest->request.trans_in_xml),
                NPVARIANT_TO_STRING(args[10]).UTF8Characters, NPVARIANT_TO_STRING(args[10]).UTF8Length);

            // magicNumber has two fields
            //    "request" - (0 - 8) bits
            //    "version" - (9 - 16)bits

            transactRequest->magic_num = (TVPAY_MSG_MAGIC_REQUEST << TVPAY_MSG_MAGIC_SHIFT_BITS)
                | (0x01 << TVPAY_MSG_VERSION_SHIFT_BITS);

            BOOLEAN isResponseValid = FALSE;

            LONG lengthOfMessage = handleTvpaySocketTransaction(transactRequest,
                &isResponseValid, transactResponse);
            if (lengthOfMessage > 0 && isResponseValid) {
                // addEscapeCharacter will replace " with \", incase input doesn't have any " then it will return
                // the string as is, otherwise allocates new responseString and returns it.
                UBYTE* escapedString = 0;
                addEscapeCharacter(transactResponse->response.trans_out_xml, &escapedString);
                if (escapedString) {
                    int responseStringLength = sizeof(transactResponse->response.trans_out_xml)
                        + DTVBANK_responseString_READ_LENGTH;
                    char* responseString = static_cast<char*>(NPN_MemAlloc(responseStringLength));
                    if (responseString) {
                        // snprintf will return the number of chars written
                        responseStringLength = snprintf(responseString, responseStringLength,
                                        "({\"%s\":\"%ld\",\"%s\":\"%s\",\"%s\":\"%s\"})",
                                        DTVBANK_RESULT, transactResponse->lib_fn_ret_val,
                                        DTVBANK_RESPONSE_CODE, transactResponse->response.response_code,
                                        DTVBANK_XML_RES, escapedString);
                        WK_DBG(("output responseString JSON :[%s]", responseString));
                        ConvertStringNToNPVariant(responseString, responseStringLength, result);
                        // Free intermediate buffer, because it was converted to NPVariant
                        NPN_MemFree(responseString);
                    } else {
                        WK_ERROR_DBG(("return string formation "
                            "responseString alloc. failed(%d)", responseStringLength));
                    }

                    // Retured string's address from addEscapeCharacter is not equal
                    // to then it is newly allocated. Free it.
                    if (escapedString && escapedString != transactResponse->response.trans_out_xml) {
                        NPN_MemFree(escapedString);
                    }

                } else {
                    WK_ERROR_DBG(("addEscapeCharacter escapedString is NULL"));
                }

            } else {
                WK_ERROR_DBG(("handleTvpaySocketTransaction "
                    "lengthOfMessage:[%ld] is_reponse_valid:[%d]", lengthOfMessage, isResponseValid));
            }
        }
    }

    // Done, free-up memory
    if (transactRequest) {
        NPN_MemFree(transactRequest);
    }

    if (transactResponse) {
        NPN_MemFree(transactResponse);
    }

    WK_EXIT_DBG();

    return true;
}

static LONG readTvPaySocket(ULONG desc, sockaddr_in* serverAddress, BOOLEAN* isValid,
    TVP_MSG_TRANS_RESPONSE* transactResponse)
{
    LONG serverAddressLength = sizeof(*serverAddress);
    LONG errorCode = -1;

    // This is blocking call and will return only after timeout if data is not available to read.
    LONG lengthOfMessage = recvfrom(desc, reinterpret_cast<char*>(transactResponse), sizeof(TVP_MSG_TRANS_RESPONSE), 0,
                        reinterpret_cast<sockaddr*>(serverAddress), reinterpret_cast<socklen_t *>(&serverAddressLength));
    if (lengthOfMessage > 0) {
        UBYTE checkSum = CRC8_CalcCheckSum(reinterpret_cast<UBYTE *>(&transactResponse->response),
                sizeof(transactResponse->response));
        ULONG magicNumber = (TVPAY_MSG_MAGIC_RESPONSE << TVPAY_MSG_MAGIC_SHIFT_BITS)
                | (0x01 << TVPAY_MSG_VERSION_SHIFT_BITS);

        // Validating the response parameters
        if ((transactResponse->ipc_status == TVPAY_IPC_STAT_OK) && (checkSum == transactResponse->check_sum)
                && magicNumber == transactResponse->magic_num) {
           *isValid = TRUE;
        }

        WK_DBG(("transactResponse->ipc_status:[%d]", transactResponse->ipc_status));
    } else if (lengthOfMessage == 0) {
        WK_ERROR_DBG(("Remote Socket Shutdown"));
    } else {
        errorCode = getLastError();
        WK_DBG(("recvfrom() failed ,getLastError errorCode:[%ld]", errorCode));
    }

    return lengthOfMessage;
}

// Complete copy of Netfront
static LONG handleTvpaySocketTransaction(TVP_MSG_TRANS_REQUEST* transactRequest,
    BOOLEAN* isValid, TVP_MSG_TRANS_RESPONSE* transactResponse)
{
    LONG status = -1;
    LONG numBytesSent = -1;
    LONG lengthOfMessage = -1;

    // Creating the Tvpay UDP blocking socket for IPC
    LONG  desc = socket(AF_INET, SOCK_DGRAM, 0);
    if (desc != -1) {
        sockaddr_in clientAddress = {0}, serverAddress = {0};
        timeval socketTimeout;

        WK_DBG(("Socket created Suuccessfully"));
        serverAddress.sin_family = AF_INET;
        serverAddress.sin_port = htons(TVPAY_IPC_PARAM_SERVER_PORT);
        serverAddress.sin_addr.s_addr = inet_addr(TVPAY_IPC_PARAM_SERVER_ADDR);

        clientAddress.sin_family = AF_INET;
        clientAddress.sin_port = htons(TVPAY_IPC_PARAM_CLIENT_PORT);
        clientAddress.sin_addr.s_addr = inet_addr(TVPAY_IPC_PARAM_CLIENT_ADDR);

        socketTimeout.tv_sec  = WEBKIT_DTVBANK_TRANSACT_TIMEOUT_SEC;
        socketTimeout.tv_usec = 0;

        // Setting the socket option with configurable Timeout value
        setsockopt(desc, SOL_SOCKET, SO_RCVTIMEO, (char*)&socketTimeout, sizeof(socketTimeout));

        status = bind(desc, reinterpret_cast<sockaddr*>(&clientAddress), sizeof(clientAddress));

        WK_DBG(("Socket bind() status : [%d]", status));

        if (status != -1) {
            transactRequest->check_sum = CRC8_CalcCheckSum(reinterpret_cast<unsigned char*>(&transactRequest->request),
                    sizeof(transactRequest->request));
            numBytesSent = sendto(desc, reinterpret_cast<char*>(transactRequest), sizeof(TVP_MSG_TRANS_REQUEST), 0,
                                        reinterpret_cast<sockaddr*>(&serverAddress), sizeof(serverAddress));
            if (numBytesSent != -1) {
                lengthOfMessage = readTvPaySocket(desc, &serverAddress, isValid, transactResponse);
                WK_DBG(("readTvPaySocket lengthOfMessage:[%ld]", lengthOfMessage));
            } else {
                WK_DBG(("sendto failed status:[%ld]", numBytesSent));
            }

        } else {
            WK_DBG(("Socket Binding failed status:[%ld]", status));
        }
        // Closing the socket
        close(desc);
    } else {
        WK_ERROR_DBG(("Socket Creation failed"));
    }

    return lengthOfMessage;
}

// Very small reduced version using C++ STL std::string
// Already unit-tested
static void addEscapeCharacter(UBYTE* src, UBYTE** replacedString)
{
    UBYTE* replaced = src;

    std::string srcString(reinterpret_cast<char*>(src));
    for (std::string::iterator it = srcString.begin(); it != srcString.end(); ++it) {
        if (*it == '\"') {
            it = srcString.insert(it,'\\');
            ++ it; // Now iterator is in inserted position, move it to next position.
        }
    }

    // Operator overloaded != will be called
    if (reinterpret_cast<char*>(src) != srcString) {
        replaced = static_cast<UBYTE*>(NPN_MemAlloc(srcString.length() + 1));
        if (replaced) {
            std::strncpy(reinterpret_cast<char*>(replaced), srcString.data(), srcString.length());
            replaced [srcString.length()] = '\0';
        } else {
            WK_ERROR_DBG(("New String Allocation Failed [%d]", srcString.length()+1));
        }
    }

    *replacedString = replaced;
}

// FIXME: Find more generic way of doing that. As like java native interface registration include signature as well.
static bool validateTransactParams(const NPVariant* args, uint32_t argCount)
{
    static const unsigned int argumentLength [] = {16, 6, 3, 29, 29, 9, 5, 9, 7, 4, 4096};
    bool status = true;

    // Param count checking
    if (argCount != EVO_NPAPI_ARRAY_SIZE(argumentLength)) {
        WK_ERROR_DBG(("Param Count is Wrong [%d != %d] ",
            EVO_NPAPI_ARRAY_SIZE(argumentLength), argCount));
        status =  false;
    }
    // Each param length must be checked
    for (int paramIndex = 0; paramIndex < EVO_NPAPI_ARRAY_SIZE(argumentLength); paramIndex++) {
        if((paramIndex == 1 || paramIndex == 2) && (NPVARIANT_IS_DOUBLE(args[paramIndex]))) {
            continue;   
        }
        // All params must be string here
        if (!NPVARIANT_IS_STRING(args[paramIndex]) || NPVARIANT_TO_STRING(args[paramIndex]).UTF8Length > argumentLength[paramIndex]) {
            WK_ERROR_DBG(("Invalid param index : [%d], string : [%d], len : [%d]",
                paramIndex, NPVARIANT_IS_STRING(args[paramIndex]), NPVARIANT_TO_STRING(args[paramIndex]).UTF8Length));
            status = false;
            break;
        }
    }

    return status;
}

static int getLastError()
{
    int tmpErrorNo = errno;
    if (tmpErrorNo != 0) {
        WK_ERROR_DBG(("Network error! errno  [%d] errorString [%s]", tmpErrorNo, strerror(tmpErrorNo)));
    }
    return tmpErrorNo;
}

#endif /*  WEBKIT_BROWSER_ENABLE_DTVBANK_PLUGIN */
