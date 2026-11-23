/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */
#ifndef APPENGINE_SUBSCRIBERMANAGEMENT_MOCK_H
#define APPENGINE_SUBSCRIBERMANAGEMENT_MOCK_H

#include <gmock/gmock.h>

#include "commercialiconMock.h"
#include "periodicrebootMock.h"
#include "channelsegmentation/csprofileMock.h"
#include "recommendations/owrparserMock.h"

#include "type.h"
#include "apitype.h"

#ifndef _in_
#define _in_
#endif
#ifndef _out_
#define _out_
#endif

#ifdef __cplusplus
extern "C" {
#endif

#include "subscribermanagement.h"
#include "systemconfig.h"
#include "http_client.h"
#include "http_api.h"
#include "diagnostics.h"

#ifdef __cplusplus
}
#endif

/*
 * Subscriber-specific HTTP transport, smart-card ID and configuration are
 * mocked here. Existing AppEngine timer, status and allocation wrappers are
 * inherited so they dispatch through the same fixture.
 */
class AppEngine_subscribermanagementMock
    : public ::testing::NiceMock<AppEngine_commercialiconMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_OwrParserMock>
{
public:
    MOCK_METHOD(STATUS, HTTPCLIENT_Initialise, (), ());
    MOCK_METHOD(STATUS, HTTPCLIENT_CancelRequest,
                (HTTP_API_Handle_t *session_handle), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_GetSmartCardID, (ULONG *card_id), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetCaStbId,
                (UBYTE *ca_stb_id, ULONG *num_valid_bytes), ());
    MOCK_METHOD(HTTP_API_Slist_t *, HTTP_API_SlistAppend,
                (HTTP_API_Slist_t *list, const char *string), ());
    MOCK_METHOD(void, HTTP_API_SlistFreeAll, (HTTP_API_Slist_t *list), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_OpenFile,
                (const char *filename, SYSTEMCONFIG_HANDLE *handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_CloseFile,
                (SYSTEMCONFIG_HANDLE handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetStringValue,
                (SYSTEMCONFIG_HANDLE handle, const char *section,
                 const char *keyword, uint32_t *buffer_len, char *buffer), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetIntegerValue,
                (SYSTEMCONFIG_HANDLE handle, const char *section,
                 const char *keyword, uint32_t *value), ());
};

/* C entry points implemented by the test translation unit. */
#ifdef __cplusplus
extern "C" {
#endif
STATUS HTTPCLIENT_Initialise(void);
STATUS HTTPCLIENT_CancelRequest(HTTP_API_Handle_t *session_handle);
STATUS VIDEOGUARD_GetSmartCardID(ULONG *card_id);
STATUS ENGAPIDiagnosticsGetCaStbId(UBYTE *ca_stb_id, ULONG *num_valid_bytes);
HTTP_API_Slist_t *HTTP_API_SlistAppend(HTTP_API_Slist_t *list,
                                       const char *string);
void HTTP_API_SlistFreeAll(HTTP_API_Slist_t *list);
SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                   SYSTEMCONFIG_HANDLE *handle);
SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle);
SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(SYSTEMCONFIG_HANDLE handle,
                                          const char *section,
                                          const char *keyword,
                                          uint32_t *buffer_len,
                                          char *buffer);
SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue(SYSTEMCONFIG_HANDLE handle,
                                           const char *section,
                                           const char *keyword,
                                           uint32_t *value);
#ifdef __cplusplus
}
#endif

#endif /* APPENGINE_SUBSCRIBERMANAGEMENT_MOCK_H */
