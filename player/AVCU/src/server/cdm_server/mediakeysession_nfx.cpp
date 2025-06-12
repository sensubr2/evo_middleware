/**@@@+++@@@@******************************************************************
**
** Microsoft (r) PlayReady (r)
** Copyright (c) Microsoft Corporation. All rights reserved.
**
***@@@---@@@@******************************************************************
*/

extern "C" {
#include <string.h>
#include <new>
#include "diag_log.h"
#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_mem.h"
#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "cdmi_imp.h"
#include <stdlib.h>
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"


/** AVCU CDM Server segment ID for DIAG */
extern  uint32_t                gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId


/* Analog Copy Protection Levels for Netflix */
#define NETFLIX_ANALOG_CP_LEVEL_BEST_EFFORT      150
#define NETFLIX_ANALOG_CP_LEVEL_NO_BEST_EFFORT   100

DRM_APP_CONTEXT* AVCU_UTIL_DRM_GetAppContext (void);
}

#include <drmrevocation.h>
#include <drmxmlparser.h>
// Note: Remove the following block
// if building from Visual Studio is
// unsupported.
#include <byteorder.h>
#include <drmmathsafe.h>
#include <drmmanagertypes.h>
#include "drmstrings.h"



namespace PRCDMi
{

// The default location of CDM DRM store.
extern const DRM_WCHAR g_rgwchCDMDrmStoreName[];
extern DRM_CONST_STRING g_dstrCDMDrmStoreName;

extern const DRM_WCHAR playRights[];
extern const DRM_CONST_STRING  rgpdstrRights;

extern const DRM_CONST_STRING  *g_rgpdstrRights[1];
//const DRM_CONST_STRING  *g_rgpdstrRights[1];

static const DRM_BYTE g_dbDrmInitializeRetryCount = 1;

//#define AVCU_CDM_DIAG_LOG_INFO(param) printf ("%s INFO ",__FUNCTION__); printf param; printf ("\n"); 
//#define AVCU_CDM_DIAG_LOG_ERROR(param) printf ("%s ERR ",__FUNCTION__); printf param; printf ("\n");

extern void MediaKeySessionDumpData (char *dumptxt, unsigned char *dumpdata, uint32_t dumpsize );

/*extern const char *g_pszPLAYREADY_KEYSYSTEM;*/

#define SAFE_MEM_FREE( p )                  \
    if ( (p) != NULL )                      \
    {                                       \
        AVCU_CDM_MEM_free( ( void * )(p) );   \
        (p) = NULL;                         \
    }

// Constructor.
CMediaKeySession_NFX::CMediaKeySession_NFX(void) :
    m_pbOpaqueBuffer(NULL),
    m_cbOpaqueBuffer(0),
    m_pbRevocationBuffer(NULL),
    m_pbPRO(NULL),
    m_cbPRO(0),
    m_fKeyIdSet(FALSE),
    m_poAppContext(NULL),
    m_oDecryptContext(NULL),
    m_oLicenseResponse(NULL),
    m_piCallback(NULL),
    m_eKeyState(KEY_CLOSED),
    m_fCommit(FALSE),
    m_ePlayreadyDRMSessionState(InvalidState),
    m_eLicenseType(LICENSE_TYPE_INVALID_LICENSE)
{
    ZEROMEM(&m_oKeyId, SIZEOF(m_oKeyId));
}

// Destructor.
CMediaKeySession_NFX::~CMediaKeySession_NFX(void)
{
    Close();
}

#define ChkBufferSize(a,b) do { \
    ChkBOOL((a) <= (b), DRM_E_FAIL); \
} while(FALSE)

// The standard PlayReady protection system ID.
static DRM_ID CLSID_PlayReadyProtectionSystemID =
    {0x79, 0xf0, 0x04, 0x9a,
     0x40, 0x98,
     0x86, 0x42,
     0xab, 0x92, 0xe6, 0x5b, 0xe0, 0x88, 0x5f, 0x95};

// The standard ID of the PSSH box wrapped inside of a UUID box.
static DRM_ID PSSH_BOX_GUID =
    {0x18, 0x4f, 0x8a, 0xd0,
     0xf3, 0x10,
     0x82, 0x4a,
     0xb6, 0xc8, 0x32, 0xd8, 0xab, 0xa1, 0x83, 0xd3};

// Retrieve PRO from init data.
CDMi_RESULT CMediaKeySession_NFX::_GetPROFromInitData(
    __in_bcount(f_cbInitData) const DRM_BYTE *f_pbInitData,
    __in DRM_DWORD f_cbInitData,
    __out DRM_DWORD *f_pibPRO,
    __out DRM_DWORD *f_pcbPRO)
{
    DRM_RESULT dr = DRM_SUCCESS;
    return dr;
}


// Parse init data to retrieve PRO from it.
CDMi_RESULT CMediaKeySession_NFX::_ParseInitData(
    __in_bcount(f_cbInitData) const uint8_t *f_pbInitData,
    __in uint32_t f_cbInitData)
{
    DRM_RESULT dr = DRM_SUCCESS;
    DRM_DWORD ibPRO = 0;
    DRM_BYTE *pbPRO = NULL;
    DRM_DWORD cbPRO = 0;

    ChkArg(f_pbInitData != NULL && f_cbInitData > 0);

    // If key ID is already specified by CDM data then PRO is
    // not allowed to be specified in init data.
    // In the current implementation this should never happen
    // since init data is always processed before CDM data.
    DRMASSERT(!m_fKeyIdSet);

    // Parse init data to retrieve PRO.
    ChkDR(_GetPROFromInitData(f_pbInitData,
                              f_cbInitData,
                              &ibPRO,
                              &cbPRO));
    ChkBOOL(cbPRO > 0, DRM_E_FAIL);
    ChkMem(pbPRO = (DRM_BYTE *)AVCU_CDM_MEM_malloc(cbPRO));

    MEMCPY(pbPRO, f_pbInitData + ibPRO, cbPRO);

    m_cbPRO = cbPRO;
    m_pbPRO = pbPRO;

ErrorExit:
    return dr;
}

bool CMediaKeySession_NFX::CompareKid(uint8_t* kid, uint32_t len)
{
    bool match = false;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::CompareKid");

    if((kid == NULL) || (len == 0U) || (len > m_cbKID))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid KID (%p) or len=%d",kid,len));
    }
    else if(0 == memcmp((const void*)kid, (void*)m_pbKID, len))
    {
        match = true;
        AVCU_CDM_DIAG_LOG_INFO(("KIDs match..."));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KID does not match len %u", len));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(match);
    return match;
}

bool CMediaKeySession_NFX::CompareKidAndSessionState(uint8_t* kid, uint32_t len, PlayreadyDRMSessionState sessionstate)
{
    bool match = false;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::CompareKidAndSessionState");

    if((kid == NULL) || (len == 0U) || (len > m_cbKID))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Invalid KID (%p) or len=%d",kid,len));
    }
    else if( (0 == memcmp((const void*)kid, (void*)m_pbKID, len)) && (sessionstate == m_ePlayreadyDRMSessionState) )
    {
        match = true;
        AVCU_CDM_DIAG_LOG_INFO(("KIDs & Session ID match..."));
    }
    else
    {
        AVCU_CDM_DIAG_LOG_ERROR(("KID & Session ID does not match len %u", len));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(match);
    return match;
}

static DRM_ANSI_CONST_STRING g_dastrCDMDataKeyIdPath = CREATE_DRM_ANSI_STRING("LicenseAcquisition/KeyIDs/KeyID");
static DRM_ANSI_CONST_STRING g_dastrCDMDataCustomDataPath = CREATE_DRM_ANSI_STRING("LicenseAcquisition/CustomData");

static DRM_CHAR				g_chForwardSlash; /* dummy definition */

//
// Sample PlayReady key system CDMData:
// <PlayReadyCDMData type="LicenseAcquisition">
//     <LicenseAcquisition version="1.0" Proactive="true">
//         <KeyIDs>
//             <KeyID>B64 encoded key ID</KeyID>
//         </KeyIDs>
//         <CustomData encoding="base64encoded">
//             B64 encoded custom data
//         </CustomData>
//     </LicenseAcquisition>
// </PlayReadyCDMData>
//
// Note:
// * CDM data uses UTF-8 encoding.
// * The Proactive attribute is ignored.
// * Only a single KeyID is allowed (Win8.1 allows more than one).
//
// Parse CDM data to retrieve key ID and custom data (if exists).
//
CDMi_RESULT CMediaKeySession_NFX::_ParseCDMData(
    __in_bcount(f_cbCDMData) const uint8_t *f_pbCDMData,
    __in uint32_t f_cbCDMData)
{
    DRM_RESULT dr = DRM_SUCCESS;
    return dr;
}

static DRM_CHAR *g_pszKeyMessagePrefix = const_cast<DRM_CHAR *> ("<PlayReadyKeyMessage type=\"LicenseAcquisition\"><LicenseAcquisition version=\"1.0\"><Challenge encoding=\"base64encoded\">");
static DRM_CHAR *g_pszKeyMessageSuffix = const_cast<DRM_CHAR *> ("</Challenge><HttpHeaders><HttpHeader><name>Content-Type</name><value>text/xml; charset=utf-8</value></HttpHeader><HttpHeader><name>SOAPAction</name><value>http://schemas.microsoft.com/DRM/2007/03/protocols/AcquireLicense</value></HttpHeader></HttpHeaders></LicenseAcquisition></PlayReadyKeyMessage>");

//
// Sample key message:
// <PlayReadyKeyMessage type="LicenseAcquisition">
//     <LicenseAcquisition version="1.0">
//         <Challenge encoding="base64encoded">
//             B64 encoded license acquisition challenge
//         </Challenge>
//         <HttpHeaders>
//             <HttpHeader>
//                <name>Content-Type</name>
//                <value>text/xml; charset=utf-8</value>
//             </HttpHeader>
//             <HttpHeader>
//                <name>SOAPAction</name>
//                <value>http://schemas.microsoft.com/DRM/2007/03/protocols/AcquireLicense</value>
//             </HttpHeader>
//         </HttpHeaders>
//     </LicenseAcquisition>
// </PlayReadyKeyMessage>
//
// Build a key message using the supplied license challenge.
//

CDMi_RESULT CMediaKeySession_NFX::_BuildKeyMessage(
    __in_bcount(f_cbChallenge) const DRM_BYTE *f_pbChallenge,
    __in DRM_DWORD f_cbChallenge,
    __deref_out_bcount(*f_pcbKeyMessage) DRM_BYTE **f_ppbKeyMessage,
    __out DRM_DWORD *f_pcbKeyMessage)
{
    DRM_RESULT dr = DRM_SUCCESS;
    return dr;
}

// Encrypt a block of data in place using the supplied AES session key.
CDMi_RESULT CMediaKeySession_NFX::_EncryptDataUsingSessionKey(
    __in_bcount(f_cbSessionKey) const DRM_BYTE *f_pbSessionKey,
    __in DRM_DWORD f_cbSessionKey,
    __inout_bcount(f_cbData) uint8_t *f_pbData,
    __in uint32_t f_cbData)
{
    DRM_RESULT dr = DRM_SUCCESS;
    return dr;
}

// Map PlayReady specific CDMi error to one of the EME errors.
int16_t CMediaKeySession_NFX::_MapCDMiError(
    __in CDMi_RESULT f_crError)
{
    int16_t nError = MEDIA_KEYERR_UNKNOWN;

    switch (f_crError)
    {
        case CDMi_E_SERVER_INTERNAL_ERROR:
        case CDMi_E_SERVER_INVALID_MESSAGE:
        case CDMi_E_SERVER_SERVICE_SPECIFIC:
            nError = MEDIA_KEYERR_SERVICE;
            break;

        case CDMi_SUCCESS:
        case CDMi_S_FALSE:
            nError = 0;
            break;
    }

    return nError;
}

// PlayReady license policy callback which should be
// customized for platform/environment that hosts the CDM.
// It is currently implemented as a place holder that
// does nothing.
DRM_RESULT DRM_CALL CMediaKeySession_NFX::_PolicyCallback(
    __in const DRM_VOID *f_pvOutputLevelsData,
    __in DRM_POLICY_CALLBACK_TYPE f_dwCallbackType,
    __in const DRM_VOID *f_pv)
{
    STATUS status;
    uint32_t width,height; 
    BOOLEAN IsBestEffortForHDCP = (BOOLEAN)FALSE;
    BOOLEAN IsBestEffortForAnalog = (BOOLEAN)FALSE;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::_PolicyCallback");

    // We only care about the play callback.
    if (f_dwCallbackType != DRM_PLAY_OPL_CALLBACK)
        return DRM_SUCCESS;

    // Pull out the protection levels.
    CMediaKeySession_NFX::PlayLevels* levels = static_cast<CMediaKeySession_NFX::PlayLevels*>(const_cast<DRM_VOID*>(f_pv));
    if (levels != NULL )
    {
        const DRM_PLAY_OPL_EX* playLevels = static_cast<const DRM_PLAY_OPL_EX*>(f_pvOutputLevelsData);
        if(playLevels != NULL)
        {
            levels->compressedDigitalVideoLevel_ = playLevels->minOPL.wCompressedDigitalVideo;
            levels->uncompressedDigitalVideoLevel_ = playLevels->minOPL.wUncompressedDigitalVideo;
            levels->analogVideoLevel_ = playLevels->minOPL.wAnalogVideo;
            levels->compressedDigitalAudioLevel_ = playLevels->minOPL.wCompressedDigitalAudio;
            levels->uncompressedDigitalAudioLevel_ = playLevels->minOPL.wUncompressedDigitalAudio;

            // At actual device, enable/disable device output protection will be needed
            // upon receiving this protection information.
            AVCU_CDM_DIAG_LOG_INFO(("Output Protection Level : compressed digital = %d, uncompressed digital = %d, analog video = %d \n",
               levels->compressedDigitalVideoLevel_,
               levels->uncompressedDigitalVideoLevel_,
               levels->analogVideoLevel_));
            status = get_current_video_resolution(&width,&height);
                /*Table */
                /*Content            Level           Policy                TV HDCP supported              TV HDCP unsupported
                             SD                   250             BestEffort                     SD                                    SD
                                                    270             BestEffort                     SD                                   SD
                                                    300             HDCP_Any                    SD                                    Block
                                                                                                                                                      
                             HD                    250            BestEffort                     HD                                    HD
                                                    270             HDCP_Any                    HD                                    Block 
                                                    300             HDCP_Any                    HD                                    Block */
            if(((levels->uncompressedDigitalVideoLevel_ == NETFLIX_HDCP_LEVEL_250)||(levels->uncompressedDigitalVideoLevel_ == NETFLIX_HDCP_LEVEL_270))&&(width <= MAX_SD_VIDEO_RESOLUTION_WIDTH))
            {
                IsBestEffortForHDCP = (BOOLEAN)TRUE;
            }
            else if((levels->uncompressedDigitalVideoLevel_ == NETFLIX_HDCP_LEVEL_250)&&(width > MAX_SD_VIDEO_RESOLUTION_WIDTH))
            {
                IsBestEffortForHDCP = (BOOLEAN)TRUE;
            }
            /* Best Effort, Set Copy Protection level as Copy Never if Analog Level is 150 */
            if (NETFLIX_ANALOG_CP_LEVEL_BEST_EFFORT == levels->analogVideoLevel_)
            {
                IsBestEffortForAnalog = (BOOLEAN)TRUE;
            }
            /* Best Effort is not required, if Analog Level is 100 */
            else if (NETFLIX_ANALOG_CP_LEVEL_NO_BEST_EFFORT == levels->analogVideoLevel_)
            {
                IsBestEffortForAnalog = (BOOLEAN)FALSE;
            }
            status = set_current_besteffort(IsBestEffortForHDCP);
            status = set_current_netflix_opl(levels->uncompressedDigitalVideoLevel_);
            AVCU_CDM_DIAG_LOG_INFO(("Netflix DRM policy to be applied : IsBestEffortForHDCP = %d IsBestEffortForAnalog = %d\n ", IsBestEffortForHDCP, IsBestEffortForAnalog));
            APISetNetflixOutputCopyProtection(IsBestEffortForHDCP, IsBestEffortForAnalog);
        }
     }

    // All done.
    return DRM_SUCCESS;
}

// Init media key session using supplied init data and CDM data
// (both are optional).
CDMi_RESULT CMediaKeySession_NFX::Init(
    __in_bcount_opt(f_cbInitData) const uint8_t *f_pbInitData,
    __in uint32_t f_cbInitData,
    __in_bcount_opt(f_cbCDMData) const uint8_t *f_pbCDMData,
    __in uint32_t f_cbCDMData,
    __in const DRM_CHAR *f_pchDRMStoragePath)
{
    DRM_RESULT dr = DRM_SUCCESS, dStatus;
    DRM_ID oSessionID;
    DRM_DWORD cchEncodedSessionID = SIZEOF(m_rgchSessionID);
    int fpDRMStorage;
    DRM_BYTE db_retryCount = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::Init");

    // The current state MUST be KEY_CLOSED otherwise error out.
    ChkBOOL(m_eKeyState == KEY_CLOSED, DRM_E_INVALIDARG);

    ChkArg((f_pbInitData == NULL) == (f_cbInitData == 0));
    ChkArg((f_pbCDMData == NULL) == (f_cbCDMData == 0));

    if (f_pbInitData != NULL)
    {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Init => f_cbInitData  %d", f_cbInitData));

	   m_cbPRO = f_cbInitData;
	   ChkMem(m_pbPRO = (DRM_BYTE *)AVCU_CDM_MEM_malloc(m_cbPRO));
	   memcpy(m_pbPRO, f_pbInitData, f_cbInitData);
	   AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Init => m_cbPRO  %d", m_cbPRO));

       MediaKeySessionDumpData ("CMediaKeySession_NFX::Init => Header Dump", m_pbPRO, m_cbPRO);
    }

    if (f_pbCDMData != NULL)
    {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Init => f_cbCDMData  %d", f_cbCDMData));

        m_cbKID = f_cbCDMData;
        ChkMem(m_pbKID = (DRM_BYTE *)AVCU_CDM_MEM_malloc(m_cbKID+1));
        memcpy(m_pbKID, f_pbCDMData, m_cbKID);
        m_pbKID[m_cbKID]= '\0';

        MediaKeySessionDumpData ("CMediaKeySession_NFX::Init => ContentID Dump", m_pbKID, m_cbKID);
    }

    // Generate a random media session ID.
    ChkDR(Oem_Random_GetBytes(NULL, (DRM_BYTE *)&oSessionID, SIZEOF(oSessionID)));

    ZEROMEM(m_rgchSessionID, SIZEOF(m_rgchSessionID));
    // Store the generated media session ID in base64 encoded form.
    ChkDR(DRM_B64_EncodeA((DRM_BYTE *)&oSessionID,
                          SIZEOF(oSessionID),
                          m_rgchSessionID,
                          &cchEncodedSessionID,
                          0));

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Init => m_rgchSessionID = %s\n", m_rgchSessionID));

    m_eKeyState = KEY_INIT;

ErrorExit:
    if (DRM_FAILED(dr))
    {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Init => Failed dr = 0x%x\n", dr));
        m_eKeyState = KEY_ERROR;
    }
    AVCU_CDM_DIAG_LOG_FN_EXIT(dr);
    return dr;
}

// Decrypt a block of data in place and immediately re-encrypt it
// using a supplied session key before returning the data to the
// caller.
CDMi_RESULT CMediaKeySession_NFX::Decrypt(
    __in_bcount(f_cbSessionKey) const DRM_BYTE *f_pbSessionKey,
    __in DRM_DWORD f_cbSessionKey,
    __in_bcount(f_cbIV) const uint8_t *f_pbIV,
    __in uint32_t f_cbIV,
    __inout_bcount(f_cbData) uint8_t *f_pbData,
    __in uint32_t f_cbData,
    __in_ecount_opt(f_cdwSubSampleMapping) const uint32_t *f_pdwSubSampleMapping,
    __in uint32_t f_cdwSubSampleMapping)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::Decrypt");
    DRM_RESULT dr = DRM_SUCCESS;
    DRM_AES_COUNTER_MODE_CONTEXT oAESContext = {0};
    DRM_BYTE *pbData = NULL;
    DRM_DWORD cbData = 0;

    //AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession::Decrypt => m_rgchSessionID = %s contentID = %s m_eKeyState = %d f_cbIV = %d f_cbData = %d\n", m_rgchSessionID, m_pbKID, m_eKeyState, f_cbIV, f_cbData));
    // The current state MUST be KEY_READY otherwise error out.
    //ChkBOOL(m_eKeyState == KEY_READY, DRM_E_INVALIDARG);

    if (m_eKeyState != KEY_READY )
    {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => KEY NOT READY m_rgchSessionID = %s contentID = %s & m_eLicenseType = %d\n", m_rgchSessionID, m_pbKID, m_eLicenseType));
        dr = m_eKeyState;
        goto ErrorExit;
    }

    //ChkArg(f_pbSessionKey != NULL && f_cbSessionKey == DRM_AES_KEYSIZE_128);
    ChkArg(f_pbIV != NULL && f_cbIV == SIZEOF(DRM_UINT64));
    ChkArg(f_pbData != NULL && f_cbData > 0);

    pbData = f_pbData;
    cbData = f_cbData;

    // Call bind during the decryption of the first sample.
    if (!m_fCommit)
    {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => m_rgchSessionID = %s contentID = %s & m_eLicenseType = %d\n", m_rgchSessionID, m_pbKID, m_eLicenseType));
        ChkArg(AVCU_UTIL_DRM_GetAppContext()!= NULL);

        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Drm_Reinitialize Enter\n"));
        ChkDR(Drm_Reinitialize(AVCU_UTIL_DRM_GetAppContext()));
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Drm_Reinitialize Exit dr = 0x%x\n", dr));

        if ( m_cbPRO > 0)
        {
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Entry Drm_Content_SetProperty m_cbPRO = %d\n", m_cbPRO));
                                    ChkDR(Drm_Content_SetProperty(AVCU_UTIL_DRM_GetAppContext(),
                                    DRM_CSP_AUTODETECT_HEADER,
                                    (DRM_BYTE*)&m_pbPRO[0],
                                    m_cbPRO));

            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Exit Drm_Content_SetProperty dr = 0x%x\n", dr));
        }

        ChkMem(m_oDecryptContext = (DRM_DECRYPT_CONTEXT*)AVCU_CDM_MEM_malloc(SIZEOF(DRM_DECRYPT_CONTEXT)));
        memset (m_oDecryptContext,0,SIZEOF(DRM_DECRYPT_CONTEXT));
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Enter Drm_Reader_Bind_Netflix Rights = %d\n", NO_OF(g_rgpdstrRights)));

        MediaKeySessionDumpData ("CMediaKeySession_NFX::Decrypt => uuid Dump", uuid, TEE_SESSION_ID_LEN);

        ChkDR(Drm_Reader_Bind_Netflix(AVCU_UTIL_DRM_GetAppContext(),
                                        g_rgpdstrRights,
                                        NO_OF(g_rgpdstrRights),
                                        _PolicyCallback,
                                        &levels_,
                                        &uuid[0],
                                        m_oDecryptContext));
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Exit Drm_Reader_Bind_Netflix dr = 0x%x\n", dr));

        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Drm_Reader_Commit Enter\n"));
        ChkDR(Drm_Reader_Commit(AVCU_UTIL_DRM_GetAppContext(), _PolicyCallback, NULL));
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Drm_Reader_Commit Exit dr = 0x%x\n", dr));
        m_fCommit = TRUE;
    }

    if (f_pbIV && f_cbIV == 8) {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => 8 Byte IV\n"));
        NETWORKBYTES_TO_QWORD(oAESContext.qwInitializationVector, f_pbIV, 0);
        oAESContext.qwBlockOffset = 0;
        oAESContext.bByteOffset = 0;
    } else if (f_cbIV && f_cbIV == 16) {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => 16 Byte IV\n"));
        NETWORKBYTES_TO_QWORD(oAESContext.qwInitializationVector, f_pbIV, 0);
        //NETWORKBYTES_TO_QWORD(byteOffset, f_pbIV, 8);
        oAESContext.qwBlockOffset = 0;
        oAESContext.bByteOffset = 0;
    } else  {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Unknown IV\n"));
        oAESContext.qwInitializationVector = 0;
        //oAESContext.qwBlockOffset = byteOffset >> 4;
        //oAESContext.bByteOffset = (DRM_BYTE)(byteOffset & 0xf);
    }

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Drm_Reader_Decrypt Enter\n"));

    //MediaKeySessionDumpData ("CMediaKeySession_NFX::Decrypt => IV Dump", (unsigned char *)f_pbIV, f_cbIV);
    //MediaKeySessionDumpData ("CMediaKeySession_NFX::Decrypt => Encrypted Data Dump", pbData, cbData);

    ChkDR(Drm_Reader_Decrypt(m_oDecryptContext, &oAESContext, pbData, cbData));

    //MediaKeySessionDumpData ("CMediaKeySession_NFX::Decrypt => Decrypted Data Dump", pbData, cbData);

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Drm_Reader_Decrypt Exit\n"));
    m_ePlayreadyDRMSessionState = ActiveDecryptionState;

    ErrorExit:
    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Decrypt => Exit dr = 0x%x\n", dr));

    return dr;
}

// Kick off the license acquisition workflow. Caller is supposed
// to receive status callback via the supplied callback interface.
void CMediaKeySession_NFX::Run(
    __in uint8_t ui8LDL,
    __in const IMediaKeySessionCallback *f_piMediaKeySessionCallback)
{
    DRM_RESULT dr = DRM_SUCCESS;
    DRM_BYTE *pbChallenge = NULL;
    DRM_DWORD cbChallenge = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::Run");
    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => m_rgchSessionID = %s contentID = %s & ui8LDL = %d\n", m_rgchSessionID, m_pbKID, ui8LDL));
    // The current state MUST be KEY_INIT otherwise error out.
    ChkBOOL(m_eKeyState == KEY_INIT, DRM_E_INVALIDARG);

    ChkArg(f_piMediaKeySessionCallback != NULL);

    ChkArg(AVCU_UTIL_DRM_GetAppContext()!= NULL);

    m_piCallback = const_cast<IMediaKeySessionCallback *>(f_piMediaKeySessionCallback);

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => m_cbPRO = %d, m_fKeyIdSet = %d\n", m_cbPRO, m_fKeyIdSet));

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Drm_Reinitialize Enter\n"));
    ChkDR(Drm_Reinitialize(AVCU_UTIL_DRM_GetAppContext()));
    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Drm_Reinitialize Exit dr = 0x%x\n", dr));

    if ( m_cbPRO > 0)
    {
        // If PRO is supplied (via init data) then it is used
        // to create the content header inside of the app context.

        MediaKeySessionDumpData ("CMediaKeySession_NFX::Run => Header Dump", m_pbPRO, m_cbPRO);

		AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Entry Drm_Content_SetProperty m_cbPRO = %d\n", m_cbPRO));
        ChkDR(Drm_Content_SetProperty(AVCU_UTIL_DRM_GetAppContext(),
                                      DRM_CSP_AUTODETECT_HEADER,
                                      (DRM_BYTE*)&m_pbPRO[0],
                                      m_cbPRO));
		AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Exit Drm_Content_SetProperty dr = 0x%x\n", dr));

    }
    else
    {
        // Nothing is specified to prepare for the context of
        // license acquisition. Should fail here.
       // ChkDR(DRM_E_FAIL);
    }

	AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession::Run => Enter Drm_LicenseAcq_GenerateChallenge_Netflix ui8LDL = %d\n", ui8LDL));
    // Try to figure out the size of the license acquisition
    // challenge to be returned.
	memset(m_pbSessionID, 0, TEE_SESSION_ID_LEN);
    dr = Drm_LicenseAcq_GenerateChallenge_Netflix(AVCU_UTIL_DRM_GetAppContext(),
                                          g_rgpdstrRights,
                                          NO_OF(g_rgpdstrRights),
                                          NULL,
                                          NULL,
                                          0,
                                          NULL,
                                          NULL, // m_fKeyIdSet ? NULL : &cchSilentURL,// KARUN - removed
                                          NULL,
                                          NULL,
                                          NULL, // pbChallenge, //KARUN - removed
                                          &cbChallenge, 
                                          &m_pbSessionID[0],ui8LDL);

	AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Exit Drm_LicenseAcq_GenerateChallenge_Netflix dr = 0x%x\n", dr));
	MediaKeySessionDumpData ("CMediaKeySession_NFX::Run => mNounce Dump", m_pbSessionID, TEE_SESSION_ID_LEN);

    //AVCU_CDM_DIAG_LOG_INFO(("Challenge %p - size %d", pbChallenge, cbChallenge ));
	
    if (dr == DRM_E_BUFFERTOOSMALL)
    {
        // mallocate buffer that is sufficient to store the license acquisition
        // challenge.
        if (cbChallenge > 0)
        {
            ChkMem(pbChallenge = (DRM_BYTE *)AVCU_CDM_MEM_malloc(cbChallenge));
        }
        dr = DRM_SUCCESS;
    }
    else
    {
        ChkDR(dr);
    }

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Enter Drm_LicenseAcq_GenerateChallenge_Netflix ui8LDL = %d cbChallenge =%d\n", ui8LDL,cbChallenge));

    // Supply a buffer to receive the license acquisition challenge.
    ChkDR(Drm_LicenseAcq_GenerateChallenge_Netflix(AVCU_UTIL_DRM_GetAppContext(),
                                           g_rgpdstrRights,
                                           NO_OF(g_rgpdstrRights),
                                           NULL,
                                           NULL,
                                           0,
                                           NULL, // m_fKeyIdSet ? NULL : pchSilentURL, //KARUN - removed
                                           NULL, // m_fKeyIdSet ? NULL : &cchSilentURL, //KARUN - removed
                                           NULL,
                                           NULL,
                                           pbChallenge,
                                           &cbChallenge, 
                                           &m_pbSessionID[0],ui8LDL));

	AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Exit Drm_LicenseAcq_GenerateChallenge cbChallenge =%d\n", cbChallenge));

	//AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run =>  Challenge Data '%s'\n", pbChallenge ));

	MediaKeySessionDumpData ("CMediaKeySession_NFX::Run => mNounce Dump", m_pbSessionID, TEE_SESSION_ID_LEN);


    m_eKeyState = KEY_PENDING;
    m_ePlayreadyDRMSessionState = LicenseAcquisitionState;
    m_eLicenseType = (ui8LDL == LICENSE_TYPE_LIMITED_DURATION_LICENSE)? LICENSE_TYPE_LIMITED_DURATION_LICENSE : LICENSE_TYPE_STANDARD_LICENSE;

    // Everything is OK and trigger a callback to let the caller
    m_piCallback->OnKeyMessage(pbChallenge, cbChallenge, NULL ); //pchSilentURL); //KARUN - removed

	AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession::Run => Exit OnKeyMessage\n"));

ErrorExit:
    if (DRM_FAILED(dr))
    {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Run => Failed dr = 0x%x\n", dr));
        if (m_piCallback != NULL)
        {
            m_piCallback->OnKeyError(_MapCDMiError(dr), dr);
            m_eKeyState = KEY_ERROR;
        }
    }

    SAFE_MEM_FREE(pbChallenge);
}

// Process license acquisition response wrapped inside
// of the key message response. Caller receives the result
// of processing via the IMediaKeySessionCallback interface
// (supplied when CMediaKeySession_NFX::Run is called).
void CMediaKeySession_NFX::Update(
    __in_bcount(f_cbKeyMessageResponse) const uint8_t *f_pbKeyMessageResponse,
    __in uint32_t f_cbKeyMessageResponse)
{
    DRM_RESULT dr = DRM_SUCCESS;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::Update");

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => m_rgchSessionID = %s contentID = %s & m_eLicenseType = %d\n", m_rgchSessionID, m_pbKID, m_eLicenseType));

    AVCU_CDM_DIAG_LOG_INFO(("f_pbKeyMessageResponse: %p, size %d", f_pbKeyMessageResponse, f_cbKeyMessageResponse));

    // The current state MUST be KEY_PENDING otherwise error out.
    ChkBOOL(m_eKeyState == KEY_PENDING, DRM_E_INVALIDARG);

    ChkArg(f_pbKeyMessageResponse != NULL && f_cbKeyMessageResponse > 0);

    ChkArg(AVCU_UTIL_DRM_GetAppContext()!= NULL);

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => Drm_Reinitialize Enter\n"));
    ChkDR(Drm_Reinitialize(AVCU_UTIL_DRM_GetAppContext()));
    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => Drm_Reinitialize Exit dr = 0x%x\n", dr));

    if ( m_cbPRO > 0)
    {
	MediaKeySessionDumpData ("CMediaKeySession_NFX::Update => Header Dump", m_pbPRO, m_cbPRO);

	AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => Entry Drm_Content_SetProperty m_cbPRO = %d\n", m_cbPRO));
	ChkDR(Drm_Content_SetProperty(AVCU_UTIL_DRM_GetAppContext(),
									  DRM_CSP_AUTODETECT_HEADER,
									  (DRM_BYTE*)&m_pbPRO[0],
									  m_cbPRO));
		AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => Exit Drm_Content_SetProperty dr = 0x%x\n", dr));

    }

    memset(uuid, 0, TEE_SESSION_ID_LEN);
    ChkMem(m_oLicenseResponse = (DRM_LICENSE_RESPONSE*)AVCU_CDM_MEM_malloc(SIZEOF(DRM_LICENSE_RESPONSE)));
    memset(m_oLicenseResponse, 0, sizeof (DRM_LICENSE_RESPONSE) );

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => Entry Drm_LicenseAcq_ProcessResponse_Netflix LicenseDataSize = %u\n", f_cbKeyMessageResponse));

    ChkDR(Drm_LicenseAcq_ProcessResponse_Netflix(AVCU_UTIL_DRM_GetAppContext(),
                                         DRM_PROCESS_LIC_RESPONSE_NO_FLAGS, /*DRM_PROCESS_LIC_RESPONSE_SIGNATURE_NOT_REQUIRED,*/
                                         NULL,
                                         NULL,
                                         const_cast<DRM_BYTE *>(f_pbKeyMessageResponse),
                                         f_cbKeyMessageResponse,
                                         uuid,
                                         m_oLicenseResponse));
    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => Exit Drm_LicenseAcq_ProcessResponse_Netflix m_eType = %d\n", m_oLicenseResponse->m_eType));

    MediaKeySessionDumpData ("CMediaKeySession_NFX::Update => uuid Dump", uuid, TEE_SESSION_ID_LEN);
	
    m_ePlayreadyDRMSessionState = InactiveDecryptionState;

    // Everything is OK and trigger a callback to let the caller uuid
    m_piCallback->OnKeyReady();

    m_piCallback->OnKeyMessage(uuid, TEE_SESSION_ID_LEN, NULL );

ErrorExit:
    if (DRM_FAILED(dr))
    {
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Update => Failed dr = 0x%x\n", dr));
        m_piCallback->OnKeyError(_MapCDMiError(dr), dr);
        m_eKeyState = KEY_ERROR;
    }
    else
    {
        // Everything is OK and trigger a callback to let the caller uuid
        m_piCallback->OnKeyReady();
        m_eKeyState = KEY_READY;
    }
    return;
}

// Shut down a media key session by releasing all the associated
// resources.
void CMediaKeySession_NFX::Close(void)
{
    DRM_RESULT dr = DRM_SUCCESS;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("CMediaKeySession_NFX::Close");

    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => m_eKeyState = %d m_ePlayreadyDRMSessionState = %d m_rgchSessionID = %s \n", m_eKeyState, m_ePlayreadyDRMSessionState, m_rgchSessionID));
    AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => m_rgchSessionID = %s contentID = %s & m_eLicenseType = %d\n", m_rgchSessionID, m_pbKID, m_eLicenseType));
    m_eLicenseType = LICENSE_TYPE_INVALID_LICENSE;

    if (m_eKeyState != KEY_CLOSED)
    {
        if (m_ePlayreadyDRMSessionState == LicenseAcquisitionState)
        {
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_LicenseAcq_CancelChallenge_Netflix Enter\n"));
            dr = Drm_LicenseAcq_CancelChallenge_Netflix(AVCU_UTIL_DRM_GetAppContext(), &m_pbSessionID[0]);
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_LicenseAcq_CancelChallenge_Netflix Exit dr = 0x%x\n", dr));
        }
        else if ( m_ePlayreadyDRMSessionState != InvalidState && m_fCommit == TRUE )
        {
        
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Unbind Enter\n"));
            dr = Drm_Reader_Unbind(AVCU_UTIL_DRM_GetAppContext(), m_oDecryptContext);
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Unbind Exit dr = 0x%x\n", dr));
            
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Commit Enter\n"));
            dr = Drm_Reader_Commit(AVCU_UTIL_DRM_GetAppContext(), NULL, NULL);
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Commit Exit dr = 0x%x\n", dr));
        }
        else if (m_ePlayreadyDRMSessionState != InvalidState && m_fCommit == FALSE )
        {
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => cleanupDecryptContext without m_oDecryptContext\n"));

            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reinitialize Enter\n"));
            ChkDR(Drm_Reinitialize(AVCU_UTIL_DRM_GetAppContext()));
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reinitialize Exit dr = 0x%x\n", dr));

            if ( m_cbPRO > 0)
            {
                AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Entry Drm_Content_SetProperty m_cbPRO = %d\n", m_cbPRO));
                                    ChkDR(Drm_Content_SetProperty(AVCU_UTIL_DRM_GetAppContext(),
                                    DRM_CSP_AUTODETECT_HEADER,
                                    (DRM_BYTE*)&m_pbPRO[0],
                                    m_cbPRO));

                AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Exit Drm_Content_SetProperty dr = 0x%x\n", dr));
            }

            ChkMem(m_oDecryptContext = (DRM_DECRYPT_CONTEXT*)AVCU_CDM_MEM_malloc(SIZEOF(DRM_DECRYPT_CONTEXT)));
            memset (m_oDecryptContext,0,SIZEOF(DRM_DECRYPT_CONTEXT));

            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Enter Drm_Reader_Bind_Netflix Rights = %d\n", NO_OF(g_rgpdstrRights)));

            MediaKeySessionDumpData ("CMediaKeySession_NFX::Close => uuid Dump", uuid, TEE_SESSION_ID_LEN);

            ChkDR(Drm_Reader_Bind_Netflix(AVCU_UTIL_DRM_GetAppContext(),
                                        g_rgpdstrRights,
                                        NO_OF(g_rgpdstrRights),
                                        _PolicyCallback,
                                        &levels_,
                                        &uuid[0],
                                        m_oDecryptContext));
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Exit Drm_Reader_Bind_Netflix dr = 0x%x\n", dr));

            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Unbind Enter\n"));
            dr = Drm_Reader_Unbind(AVCU_UTIL_DRM_GetAppContext(), m_oDecryptContext);
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Unbind Exit dr = 0x%x\n", dr));

            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Commit Enter\n"));
            ChkDR(Drm_Reader_Commit(AVCU_UTIL_DRM_GetAppContext(), _PolicyCallback, NULL));
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Drm_Reader_Commit Exit dr = 0x%x\n", dr));
        }

ErrorExit:

        if (DRM_FAILED(dr))
            AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Exit dr = 0x%x\n", dr));

        SAFE_MEM_FREE(m_pbPRO);
        m_cbPRO = 0;

        SAFE_MEM_FREE(m_pbKID);
        m_cbKID = 0;
        
        m_piCallback = NULL;

        m_eKeyState = KEY_CLOSED;
        m_ePlayreadyDRMSessionState = InvalidState;

        SAFE_MEM_FREE(m_oDecryptContext);
        SAFE_MEM_FREE(m_oLicenseResponse);

        m_fCommit = FALSE;
        AVCU_CDM_DIAG_LOG_INFO(("CMediaKeySession_NFX::Close => Exit\n"));
    }
}

// Return a base64 encoded session ID.
const char *CMediaKeySession_NFX::GetSessionId(void) const
{
    return (const char *)m_rgchSessionID;
}

} // namespace PRCDMi
