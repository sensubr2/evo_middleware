/**@@@+++@@@@******************************************************************
**
** Microsoft (r) PlayReady (r)
** Copyright (c) Microsoft Corporation. All rights reserved.
**
***@@@---@@@@******************************************************************
*/

#ifndef __AVCU_CDM_INTERFACE_IMP_HPP__
#define __AVCU_CDM_INTERFACE_IMP_HPP__

#ifdef __cplusplus
#include "cdmi.h"

// Note: Remove the following block
// if building from Visual Studio is
// unsupported.
// DRM_BUILD_PROFILE_OEM
#define DRM_BUILD_PROFILE   10
#include <drmbuild_oem.h>

#include <pr_drmtypes.h>
#include <drmcommon.h>
#include <drmmanager.h>

namespace PRCDMi
{

// Defines the state of a PlayreadyDRMSessionState.
enum PlayreadyDRMSessionState
{
    /**
     * `LicenseAcquisitionState` is state where DrmSession is working on license
     * acquisition. Since there can be multiple license acquisitions in
     * flight for multiple video playback, and there is nccp transaction
     * involvement that can take time, when license response arrives, we
     * need to identify which session we were working on from this queue
     */

    LicenseAcquisitionState = 0,
    /**
     * InactiveDecryptionSession holds DrmSessions which already have
     * acquired license, but not bound. It does not have decryption context
     * yet
     */

    InactiveDecryptionState = 1,
    /**
     * ActiveDecryptionSession holds DrmSessions which is bound to license,
     * and decryption context is created
     */

    ActiveDecryptionState = 2,
    /**
     * DrmSession in this state should not be used. For example, regular
     * duration license arrives for new DrmSession while limited duration
     * license were used, DrmSession with limited duration license should be
     * put in InvalidState so that new DrmSession can be used
     */

    InvalidState = 3,
};

// Defines the state of a MediaKeySession.
enum KeyState
{
    // Has been initialized.
    KEY_INIT = 0,
    // Has a key message pending to be processed.
    KEY_PENDING = 1,
    // Has a usable key.
    KEY_READY = 2,
    // Has an error.
    KEY_ERROR = 3,
    // Has been closed.
    KEY_CLOSED = 4
};

// Defines the license type.
enum PlayReady_DrmLicenseType
{
    // Invalid license
    LICENSE_TYPE_INVALID_LICENSE = 0,

    // limited duration license
    LICENSE_TYPE_LIMITED_DURATION_LICENSE = 1,

    // standard license
    LICENSE_TYPE_STANDARD_LICENSE = 2,
};

// Class that implements the IMediaKeySession interface.
class CMediaKeySession : public IMediaKeySession
{
public:
    // Constructor.
    CMediaKeySession(void);

    // Destructor.
    virtual ~CMediaKeySession(void);

    // Trigger the license acquisition workflow.
    virtual void Run(
        __in uint8_t ui8LDL,
        __in const IMediaKeySessionCallback *f_piMediaKeySessionCallback);

    // Process a license acquisition response.
    virtual void Update(
        __in_bcount(f_cbKeyMessageResponse) const uint8_t *f_pbKeyMessageResponse,
        __in uint32_t f_cbKeyMessageResponse);

    // Shutdown the media key session.
    virtual void Close(void);

    // Return a 16-bytes ID of the current media key session.
    virtual const char *GetSessionId(void) const ;

#if 0
    // Return the key system string.
    virtual const char *GetKeySystem(void) const;
#endif

    // Initialize the current media key session instance.
    CDMi_RESULT Init(
        __in_bcount_opt(f_cbInitData) const uint8_t *f_pbInitData,
        __in uint32_t f_cbInitData,
        __in_bcount_opt(f_cbCDMData) const uint8_t *f_pbCDMData,
        __in uint32_t f_cbCDMData,
        __in const DRM_CHAR *f_pchDRMStoragePath);

    // Decrypt is not an IMediaKeySession interface method therefore it can only be
    // accessed from code that has internal knowledge of CMediaKeySession.
    CDMi_RESULT Decrypt(
        __in_bcount(f_cbSessionKey) const DRM_BYTE *f_pbSessionKey,
        __in DRM_DWORD f_cbSessionKey,
        __in_bcount(f_cbIV) const uint8_t *f_pbIV,
        __in uint32_t f_cbIV,
        __inout_bcount(f_cbData) uint8_t *f_pbData,
        __in uint32_t f_cbData,
        __in_ecount_opt(f_cdwSubSampleMapping) const uint32_t *f_pdwSubSampleMapping,
        __in uint32_t f_cdwSubSampleMapping);

    bool CompareKid(uint8_t* kid, uint32_t len);
    bool CompareKidAndSessionState(uint8_t* kid, uint32_t len, PlayreadyDRMSessionState sessionstate);
    PlayreadyDRMSessionState GetPlayReadyDRMSessionState(void) { return m_ePlayreadyDRMSessionState; }

private:
    // Retrieve PRO from init data.
    CDMi_RESULT _GetPROFromInitData(
        __in_bcount(f_cbInitData) const DRM_BYTE *f_pbInitData,
        __in DRM_DWORD f_cbInitData,
        __out DRM_DWORD *f_pibPRO,
        __out DRM_DWORD *f_pcbPRO);

    // Parse init data to retrieve PRO from it.
    CDMi_RESULT _ParseInitData(
        __in_bcount(f_cbInitData) const uint8_t *f_pbInitData,
        __in uint32_t f_cbInitData);

    // Parse CDM data to retrieve key ID and custom data (if exists).
    CDMi_RESULT _ParseCDMData(
        __in_bcount(f_cbCDMData) const uint8_t *f_pbCDMData,
        __in uint32_t f_cbCDMData);

    // Build a key message using the supplied license challenge.
    CDMi_RESULT _BuildKeyMessage(
        __in_bcount(f_cbChallenge) const DRM_BYTE *f_pbChallenge,
        __in DRM_DWORD f_cbChallenge,
        __deref_out_bcount(*f_pcbKeyMessage) DRM_BYTE **f_ppbKeyMessage,
        __out DRM_DWORD *f_pcbKeyMessage);

    // Encrypt a block of data in place using the supplied AES session key.
    CDMi_RESULT _EncryptDataUsingSessionKey(
        __in_bcount(f_cbSessionKey) const DRM_BYTE *f_pbSessionKey,
        __in DRM_DWORD f_cbSessionKey,
        __inout_bcount(f_cbData) uint8_t *f_pbData,
        __in uint32_t f_cbData);

    // Map PlayReady specific CDMi error to one of the EME errors.
    int16_t _MapCDMiError(
        __in CDMi_RESULT f_crError);

    static DRM_RESULT DRM_CALL _PolicyCallback(
        __in const DRM_VOID *f_pvOutputLevelsData,
        __in DRM_POLICY_CALLBACK_TYPE f_dwCallbackType,
        __in const DRM_VOID *f_pv);

private:
    DRM_APP_CONTEXT *m_poAppContext;
    DRM_DECRYPT_CONTEXT m_oDecryptContext;

    DRM_BYTE *m_pbOpaqueBuffer;
    DRM_DWORD m_cbOpaqueBuffer;

    DRM_BYTE *m_pbRevocationBuffer;

    DRM_BYTE *m_pbPRO;
    DRM_DWORD m_cbPRO;

    DRM_BYTE *m_pbKID;
    DRM_DWORD m_cbKID;

    DRM_ID m_oKeyId;
    DRM_BOOL m_fKeyIdSet;

    DRM_CHAR *m_pchCustomData;
    DRM_DWORD m_cchCustomData;

    IMediaKeySessionCallback *m_piCallback;

    KeyState m_eKeyState;

    DRM_CHAR m_rgchSessionID[CCH_BASE64_EQUIV(SIZEOF(DRM_ID)) + 1];

    DRM_BYTE m_pbSessionID[TEE_SESSION_ID_LEN];
	
    DRM_BYTE uuid[TEE_SESSION_ID_LEN];

    PlayreadyDRMSessionState m_ePlayreadyDRMSessionState;
    PlayReady_DrmLicenseType m_eLicenseType;

    DRM_BOOL m_fCommit;
    DRM_BOOL m_fBind;

};

	
class CMediaKeySession_NFX : public IMediaKeySession
{
public:
    // Constructor.
    CMediaKeySession_NFX(void);

    // Destructor.
    virtual ~CMediaKeySession_NFX(void);

    // Trigger the license acquisition workflow.
    virtual void Run(
        __in uint8_t ui8LDL,
        __in const IMediaKeySessionCallback *f_piMediaKeySessionCallback);

    // Process a license acquisition response.
    virtual void Update(
        __in_bcount(f_cbKeyMessageResponse) const uint8_t *f_pbKeyMessageResponse,
        __in uint32_t f_cbKeyMessageResponse);

    // Shutdown the media key session.
    virtual void Close(void);

    // Return a 16-bytes ID of the current media key session.
    virtual const char *GetSessionId(void) const ;

    // Initialize the current media key session instance.
    CDMi_RESULT Init(
        __in_bcount_opt(f_cbInitData) const uint8_t *f_pbInitData,
        __in uint32_t f_cbInitData,
        __in_bcount_opt(f_cbCDMData) const uint8_t *f_pbCDMData,
        __in uint32_t f_cbCDMData,
        __in const DRM_CHAR *f_pchDRMStoragePath);

    // Decrypt is not an IMediaKeySession interface method therefore it can only be
    // accessed from code that has internal knowledge of CMediaKeySession.
    CDMi_RESULT Decrypt(
        __in_bcount(f_cbSessionKey) const DRM_BYTE *f_pbSessionKey,
        __in DRM_DWORD f_cbSessionKey,
        __in_bcount(f_cbIV) const uint8_t *f_pbIV,
        __in uint32_t f_cbIV,
        __inout_bcount(f_cbData) uint8_t *f_pbData,
        __in uint32_t f_cbData,
        __in_ecount_opt(f_cdwSubSampleMapping) const uint32_t *f_pdwSubSampleMapping,
        __in uint32_t f_cdwSubSampleMapping);

    bool CompareKid(uint8_t* kid, uint32_t len);
    bool CompareKidAndSessionState(uint8_t* kid, uint32_t len, PlayreadyDRMSessionState sessionstate);
    PlayreadyDRMSessionState GetPlayReadyDRMSessionState(void) { return m_ePlayreadyDRMSessionState; }

private:
    // Retrieve PRO from init data.
    CDMi_RESULT _GetPROFromInitData(
        __in_bcount(f_cbInitData) const DRM_BYTE *f_pbInitData,
        __in DRM_DWORD f_cbInitData,
        __out DRM_DWORD *f_pibPRO,
        __out DRM_DWORD *f_pcbPRO);

    // Parse init data to retrieve PRO from it.
    CDMi_RESULT _ParseInitData(
        __in_bcount(f_cbInitData) const uint8_t *f_pbInitData,
        __in uint32_t f_cbInitData);

    // Parse CDM data to retrieve key ID and custom data (if exists).
    CDMi_RESULT _ParseCDMData(
        __in_bcount(f_cbCDMData) const uint8_t *f_pbCDMData,
        __in uint32_t f_cbCDMData);

    // Build a key message using the supplied license challenge.
    CDMi_RESULT _BuildKeyMessage(
        __in_bcount(f_cbChallenge) const DRM_BYTE *f_pbChallenge,
        __in DRM_DWORD f_cbChallenge,
        __deref_out_bcount(*f_pcbKeyMessage) DRM_BYTE **f_ppbKeyMessage,
        __out DRM_DWORD *f_pcbKeyMessage);

    // Encrypt a block of data in place using the supplied AES session key.
    CDMi_RESULT _EncryptDataUsingSessionKey(
        __in_bcount(f_cbSessionKey) const DRM_BYTE *f_pbSessionKey,
        __in DRM_DWORD f_cbSessionKey,
        __inout_bcount(f_cbData) uint8_t *f_pbData,
        __in uint32_t f_cbData);

    // Map PlayReady specific CDMi error to one of the EME errors.
    int16_t _MapCDMiError(
        __in CDMi_RESULT f_crError);

    static DRM_RESULT DRM_CALL _PolicyCallback(
        __in const DRM_VOID *f_pvOutputLevelsData,
        __in DRM_POLICY_CALLBACK_TYPE f_dwCallbackType,
        __in const DRM_VOID *f_pv);

private:
    DRM_APP_CONTEXT *m_poAppContext;
    DRM_DECRYPT_CONTEXT *m_oDecryptContext;
    DRM_LICENSE_RESPONSE *m_oLicenseResponse;

    DRM_BYTE *m_pbOpaqueBuffer;
    DRM_DWORD m_cbOpaqueBuffer;

    DRM_BYTE *m_pbRevocationBuffer;

    DRM_BYTE *m_pbPRO;
    DRM_DWORD m_cbPRO;

    DRM_BYTE *m_pbKID;
    DRM_DWORD m_cbKID;

    DRM_ID m_oKeyId;
    DRM_BOOL m_fKeyIdSet;

    DRM_CHAR *m_pchCustomData;
    DRM_DWORD m_cchCustomData;

    IMediaKeySessionCallback *m_piCallback;

    KeyState m_eKeyState;

    DRM_CHAR m_rgchSessionID[CCH_BASE64_EQUIV(SIZEOF(DRM_ID)) + 1];

    DRM_BYTE m_pbSessionID[TEE_SESSION_ID_LEN];
	
    DRM_BYTE uuid[TEE_SESSION_ID_LEN];

    PlayreadyDRMSessionState m_ePlayreadyDRMSessionState;
    PlayReady_DrmLicenseType m_eLicenseType;

    DRM_BOOL m_fCommit;
    DRM_BOOL m_LicenseUpdate;
    DRM_BOOL m_fBind;
    
    struct PlayLevels {
        uint16_t compressedDigitalVideoLevel_;   //!< Compressed digital video output protection level.
        uint16_t uncompressedDigitalVideoLevel_; //!< Uncompressed digital video output protection level.
        uint16_t analogVideoLevel_;              //!< Analog video output protection level.
        uint16_t compressedDigitalAudioLevel_;   //!< Compressed digital audio output protection level.
        uint16_t uncompressedDigitalAudioLevel_; //!< Uncompressed digital audio output protection level.
    };
    
    struct PlayLevels levels_;
};

} // namespace PRCDMi

#endif   /* _cplusplus_ */
#endif  // __AVCU_CDM_INTERFACE_IMP_HPP__
