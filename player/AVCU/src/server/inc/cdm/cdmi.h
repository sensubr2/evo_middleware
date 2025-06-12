/**@@@+++@@@@******************************************************************
**
** Microsoft (r) PlayReady (r)
** Copyright (c) Microsoft Corporation. All rights reserved.
**
***@@@---@@@@******************************************************************
*/

#ifndef __AVCU_CDM_INTERFACE_HPP__
#define __AVCU_CDM_INTERFACE_HPP__

#ifdef __cplusplus
extern "C"
{
#endif

// For the support of portable data types such as uint8_t.
#include <stdint.h>
#ifdef __cplusplus
}
#endif

//#define __GNUC__

#ifdef __cplusplus
namespace PRCDMi
{

// EME error code to which CDMi errors are mapped. Please
// refer to the EME spec for details of the errors
// https://dvcs.w3.org/hg/html-media/raw-file/tip/encrypted-media/encrypted-media.html
#define MEDIA_KEYERR_UNKNOWN        1
#define MEDIA_KEYERR_CLIENT         2
#define MEDIA_KEYERR_SERVICE        3
#define MEDIA_KEYERR_OUTPUT         4
#define MEDIA_KEYERR_HARDWARECHANGE 5
#define MEDIA_KEYERR_DOMAIN         6

// The status code returned by CDMi APIs.
typedef int32_t CDMi_RESULT;

#define CDMi_SUCCESS            ((CDMi_RESULT)0)
#define CDMi_S_FALSE            ((CDMi_RESULT)1)
#define CDMi_E_OUT_OF_MEMORY    ((CDMi_RESULT)0x80000002)
#define CDMi_E_FAIL             ((CDMi_RESULT)0x80004005)
#define CDMi_E_INVALID_ARG      ((CDMi_RESULT)0x80070057)

#define CDMi_E_SERVER_INTERNAL_ERROR    ((CDMi_RESULT)0x8004C600)
#define CDMi_E_SERVER_INVALID_MESSAGE   ((CDMi_RESULT)0x8004C601)
#define CDMi_E_SERVER_SERVICE_SPECIFIC  ((CDMi_RESULT)0x8004C604)

// More CDMi status codes can be defined. In general
// CDMi status codes should use the same PK error codes.

#define CDMi_FAILED(Status)     ((CDMi_RESULT)(Status)<0)
#define CDMi_SUCCEEDED(Status)  ((CDMi_RESULT)(Status) >= 0)

// IMediaKeySessionCallback defines the callback interface to receive
// events originated from MediaKeySession.
class IMediaKeySessionCallback
{
public:
    virtual ~IMediaKeySessionCallback(void) {}

    // Event fired when a key message is successfully created.
    virtual void OnKeyMessage(
        const uint8_t *f_pbKeyMessage,
        uint32_t f_cbKeyMessage,
        char *f_pszUrl) = 0;

    // Event fired when MediaKeySession has found a usable key.
    virtual void OnKeyReady(void) = 0;

    // Event fired when MediaKeySession encounters an error.
    virtual void OnKeyError(
        int16_t f_nError,
        CDMi_RESULT f_crSysError) = 0;
};

// IMediaKeySession defines the MediaKeySession interface.
class IMediaKeySession
{
public:
    virtual ~IMediaKeySession(void) {}

    // Kicks off the process of acquiring a key. A MediaKeySession callback is supplied
    // to receive notifications during the process.
    virtual void Run(
        uint8_t ui8LDL,
        const IMediaKeySessionCallback *f_piMediaKeySessionCallback) = 0;

    // Process a key message response.
    virtual void Update(
        const uint8_t *f_pbKeyMessageResponse,
        uint32_t f_cbKeyMessageResponse) = 0;

    // Explicitly release all resources associated with the MediaKeySession.
    virtual void Close(void) = 0;

    // Return the session ID of the MediaKeySession. The returned pointer
    // is valid as long as the associated MediaKeySession still exists.
    virtual const char *GetSessionId(void) const = 0;

#if 0
    // Return the key system of the MediaKeySession.
    virtual const char *GetKeySystem(void) const = 0;
#endif
};

} // namespace PRCDMi

#endif   /* _cplusplus_ */
#endif  // __AVCU_CDM_INTERFACE_HPP__
