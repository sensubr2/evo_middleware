///////////////////////////////////////////////////////////////////////////////
//
//  Copyright (c) Microsoft Corporation.  All Rights Reserved.
//
//  This file is marked as "sample".
//
///////////////////////////////////////////////////////////////////////////////

// Stub implementation of IXDrm

// NOTE: This is a stub implementation for the purpose of verifying code flow
//       with *NO DECRYPTION* actually taking place.

#include "pkPAL.h"
#include "pkExecutive.h"

#include "ABRBridgeSmoothStream.h"

#include "strsafe.h"

#include <new>
#include <map>
#include <string>

#include "IPTVDecoderHal.h"
#include "vgc_drm.h"
#include "vgc_drm_playready.h"
#include "ABR_legacy.h"

#include "Endianness.h"
#include "BitstreamTypes.h"

#include "CXHttp.h"

#include "CXDrm.h"

#ifdef DEBUG
#define CXDRM_TRACE_ENABLE
#endif
// #define CXDRM_TRACE_VERBOSE

#if defined(CXDRM_TRACE_ENABLE)
#define CXDRM_LOG_MESSAGE( printf_exp ) ( Executive_DebugPrintf printf_exp )
#else
#define CXDRM_LOG_MESSAGE( printf_exp )   ( void ) 0
#endif

#if defined(CXDRM_TRACE_VERBOSE)
#define CXDRM_LOG_MESSAGE_VERBOSE( printf_exp ) ( Executive_DebugPrintf printf_exp )
#else
#define CXDRM_LOG_MESSAGE_VERBOSE( printf_exp )   ( void ) 0
#endif

static const uint32_t DRM_TRANSACTION_LOOP_DELAY = 200;

#define ABR_LICENCE_CHALLENGE_TIMEOUT (10000U)

// ================================================================
// Normally defined in DRM porting kit
// ================================================================

#define Oem_MemAlloc( size ) Executive_Alloc(size, false)

#define Oem_MemFree( ptr ) Executive_Free(ptr)

#define DRM_ID_SIZE  16

typedef struct _tagDRM_ID
{
    uint8_t rgb [DRM_ID_SIZE];
} DRM_ID;

// ================================================================

// Decrypt context handling

struct CompareDRMID
{
    bool operator() ( const DRM_ID &lhs, const DRM_ID &rhs ) const
    {
        return memcmp( &lhs, &rhs, sizeof( DRM_ID ) ) < 0;
    }
};

typedef struct
{
    DRM_ID oKID;
    uint32_t crc32PSSH;
    legacy_abr::AbrBridgeSmoothStream * pBridge;
} _DRM_DECRYPT_CONTEXT;

typedef std::map<DRM_ID, _DRM_DECRYPT_CONTEXT*, CompareDRMID> DecryptorMap;

// singleton Decryptor map
static DecryptorMap g_oDecryptorMap;

// ================================================================
// Class statics
// ================================================================

// lock for pending operations

// lock for method operation:
legacy_abr::porting::mutex CXDrm::s_OperationLock;

// Singleton operation:
legacy_abr::porting::mutex CXDrm::s_FactoryLock;
int CXDrm::s_nRefCount = 0;
IXDrm* CXDrm::s_poXDrm = NULL;
CXDrm* CXDrm::s_poCXDrm = NULL;

legacy_abr::porting::vector<uint32_t> CXDrm::m_objHandles;

VGC_DRM_STATUS ClientNotify(VGC_DRM_HANDLE obj_handle) {
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    if (obj_handle != VGC_DRM_INVALID_OBJECT_HANDLE) {
        uint32_t status_flags = 0;
        uint32_t reserved = 0;

        if (NULL != CXDrm::s_poCXDrm) {

            status = VGC_DRM_PLAYREADY_GetStatus(obj_handle, &status_flags, &reserved);

            if (CXDrm::s_poCXDrm->m_pendingLicenceChallenge) {
                Executive_SetEvent( CXDrm::s_poCXDrm->m_licenceChallengeEvent );
            }

            if (status == VGC_DRM_STATUS_OK) {
                if (status_flags != VGC_DRM_LICENSE_STATUS_FLAGS_OK) {
                    // Licence challenge (and hence status notification) will only occur in initial
                    // acquisition, so we can call back to the bridge to get the instance pointer.
                    legacy_abr::AbrBridgeSmoothStream* bridge = (legacy_abr::AbrBridgeSmoothStream*) getBridge();

                    if (bridge->retrieveDRMObjectHandle() == obj_handle) {
                        bridge->handleStatusNotification(DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED);
                    }
                }
            }
        }
    }
    return status;
}





//
// Factory method that creates an IXDrm instance. XDrm is implemented
// as a singleton so if it has already been created before, a reference
// to the existing instance is returned and the reference count is
// incremented.
//
//
IXDRM_HRESULT CXDrm::_CreateInstance( IXDrm **ppXDrm )
{
    legacy_abr::porting::mutex::scoped_lock lock(s_FactoryLock);

    if ( s_poXDrm == NULL )
    {
        s_poXDrm = NEW_NO_THROW CXDrm;
        if (NULL == s_poXDrm)
        {
            return (IXDRM_HRESULT) pkE_UNEXPECTED;
        }
    }

    s_nRefCount++;
    *ppXDrm = s_poXDrm;
    s_poCXDrm = static_cast<CXDrm*>(s_poXDrm);

    return (IXDRM_HRESULT) pkS_OK;
}

//
// Destroy an IXDrm instance. First the reference count is decremented
// and if is reaches 0, the singleton XDrm instance is destroyed,
// otherwise the singleton XDrm instance is left alone.
//
IXDRM_HRESULT CXDrm::_DestroyInstance( IXDrm *pXDrm )
{
    legacy_abr::porting::mutex::scoped_lock lock(s_FactoryLock);

    if( pXDrm == NULL || pXDrm != s_poXDrm )
    {
        return (IXDRM_HRESULT) pkE_UNEXPECTED;
    }

    s_nRefCount--;
    if ( s_nRefCount == 0 )
    {
        delete s_poXDrm;
        s_poXDrm = NULL;
    }

    return (IXDRM_HRESULT) pkS_OK;
}

//
// Destroys a VGC_DRM_PLAYREADY object
//
IXDRM_HRESULT CXDrm::DestroyVGCDRMObject(uint32_t objectHandle) {
    IXDRM_HRESULT result = (IXDRM_HRESULT) pkE_FAIL;

    if (VGC_DRM_STATUS_OK == VGC_DRM_PLAYREADY_DestroyObject(static_cast<VGC_DRM_HANDLE>(objectHandle))) {
        result = (IXDRM_HRESULT) pkS_OK;
        // remove the handler for the list of active handles.
        VectorHandle::iterator it  = m_objHandles.begin();
        bool found = false;
        while(it != m_objHandles.end() && !found) {
            if (*it == objectHandle) {
                found = true;
            } else {
                ++it;
            }
        }
        if (found) {
            m_objHandles.erase(it);
        }

    }
    return result;
}

// ================================================================
// Private methods
// ================================================================

// Constructor/destructor

CXDrm::CXDrm()
    : m_pfnXDrmPolicyCallback(NULL)
    , m_pfnXDrmPolicyCallbackContext(NULL)
    , m_fInTransaction(false)
    , m_fInit(false)
    , m_fInitDRM(false)
    , m_fPendingOnPreprocess(false)
    , m_pendingLicenceChallenge(false)
    , m_poIXDrmDiagDelegate(NULL)
    , m_licenceChallengeEvent(NULL)

{
    if (VGC_DRM_PLAYREADY_Init() != VGC_DRM_STATUS_OK) {
        CXDRM_LOG_MESSAGE( ("%s Failed VGC_DRM_PLAYREADY_Init()\n", __FUNCTION__) );
    } else {
        pkRESULT pkResult = Executive_CreateEvent ( NULL, false, false, &m_licenceChallengeEvent );
    }
    CXDRM_LOG_MESSAGE( ("CXDrm::CXDrm IXDrm object CREATED\n" ) );
}

CXDrm::~CXDrm() {
    int nDecryptorsFreed = g_oDecryptorMap.size();

    DecryptorMap::iterator it;
    for ( it = g_oDecryptorMap.begin(); it != g_oDecryptorMap.end(); ++it )
    {
        Oem_MemFree(it->second);
    }

    g_oDecryptorMap.clear();

    // destroy all handles that has not been destroyed yet.
    for (VectorHandle::const_iterator it = m_objHandles.begin(); it != m_objHandles.end(); ++it) {
        VGC_DRM_PLAYREADY_DestroyObject(static_cast<VGC_DRM_HANDLE>(*it));
    }
    m_objHandles.clear();

    VGC_DRM_PLAYREADY_Term();

    if( m_licenceChallengeEvent != NULL )
    {
        Executive_SetEvent( m_licenceChallengeEvent );
        Executive_CloseEvent( m_licenceChallengeEvent );
        m_licenceChallengeEvent = NULL;
    }

    CXDRM_LOG_MESSAGE( ("CXDrm::~CXDrm Decryptor count = %d\n", nDecryptorsFreed) );
}

// ================================================================
// IXDrm implementation methods
// ================================================================

IXDRM_HRESULT CXDrm::Init( XDrmOPLCallbackPtr pfnCallback, void* pvCallbackContext )
{
    // pfnCallback and pvCallbackContext are ignored

    legacy_abr::AbrBridgeSmoothStream* bridge = (legacy_abr::AbrBridgeSmoothStream*) getBridge();
    IXDRM_HRESULT status = pkE_FAIL;

    DEPRECATED_ABR_SESSION_CONFIG config = bridge->getAbrSessionConfig();

    if (config._sessionType == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD) {
        status = pkS_OK;
        CXDRM_LOG_MESSAGE( ("%s SEGMENTED_DOWNLOAD session, so returning pks_OK status", __FUNCTION__) );
    } else {
        VGC_DRM_STATUS vgdrm_status = VGC_DRM_STATUS_FAIL;

        if (config._decrypt._blockSizeStep == 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeStep must be non-zero");
        } else if (config._decrypt._blockAddressAlignment == 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _blockAddressAlignment must be non-zero");
        } else if (config._decrypt._blockSizeMax == 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeMax must be non-zero");
        } else if (config._decrypt._inPlace == 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _inPlace must be non-zero");
        } else if (config._decrypt._blockSizeMax % config._decrypt._blockSizeStep > 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeMax must be an exact multiple of _blockSizeStep");
        } else if (config._decrypt._blockSizeMin % config._decrypt._blockSizeStep > 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeMin must be an exact multiple of _blockSizeStep");
        } else if (config._decrypt._drm_decrypt_buffer_len % config._decrypt._blockSizeStep > 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _drm_decrypt_buffer_len must be an exact multiple of _blockSizeStep");
        } else if (config._decrypt._blockSizeStep % config._decrypt._blockAddressAlignment > 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _blockSizeStep must be an exact multiple of _blockAddressAlignment");
        } else if ((long long)(config._decrypt._drm_decrypt_buffer) % (long long)(config._decrypt._blockAddressAlignment) > 0) {
            LOG_WARNING("ABRBridgeSmoothStream Decrypt configuration ERROR: _drm_decrypt_buffer is not aligned to _blockAddressAlignment");
        } else {
            // pointer to the license object handle to be returned to a client
            uint32_t objHandle;
            uint8_t *identifier = config._decrypt._drm_license_id;
            uint32_t identifier_len = (uint32_t)config._decrypt._drm_license_id_len;

            vgdrm_status = VGC_DRM_PLAYREADY_CreateObject(&objHandle);

            if (vgdrm_status == VGC_DRM_STATUS_OK) {
                vgdrm_status = VGC_DRM_PLAYREADY_AssignLicenseByIdentifier(objHandle, identifier, identifier_len);
                vgdrm_status = vgdrm_status | VGC_DRM_SetObjectClientNotify(objHandle, &ClientNotify);
                bridge->storeDRMObjectHandle(objHandle);
                m_objHandles.push_back(objHandle);
            }

            status = (vgdrm_status == VGC_DRM_STATUS_OK) ? pkS_OK : pkE_FAIL;
        }
    }

    return status;
}

IXDRM_HRESULT CXDrm::SetRights( unsigned long ulRights )
{
    return pkS_OK; // ALWAYS SUCCEED
}

IXDRM_HRESULT CXDrm::SetEnhancedData(
        size_t cbHdr,
        const uint8_t* pbHdr,
        size_t cbKeyID,
        const uint8_t* pbKeyID )
{
    IXDRM_HRESULT status = pkE_FAIL;

    legacy_abr::AbrBridgeSmoothStream* bridge = (legacy_abr::AbrBridgeSmoothStream*) getBridge();

    DEPRECATED_ABR_SESSION_CONFIG config = bridge->getAbrSessionConfig();

    if (config._sessionType == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD) {
        status = pkS_OK;
        CXDRM_LOG_MESSAGE( ("%s SEGMENTED_DOWNLOAD session, so returning pks_OK status", __FUNCTION__) );
    } else {
        VGC_DRM_STATUS vgdrm_status = VGC_DRM_STATUS_FAIL;
        uint32_t objHandle = bridge->retrieveDRMObjectHandle();

        legacy_abr::porting::string customDataString(bridge->getPlayreadyCustomData());

        uint32_t custom_data_len = customDataString.length();
        const uint8_t * custom_data = (const uint8_t *)(customDataString.c_str());

        CXDRM_LOG_MESSAGE( ("%s SetCustomData as \"%s\"\n", __FUNCTION__, customDataString.c_str()) );

        vgdrm_status = VGC_DRM_PLAYREADY_SetCustomData(objHandle, custom_data, custom_data_len);

        if (vgdrm_status == VGC_DRM_STATUS_OK)
        {
            vgdrm_status = VGC_DRM_PLAYREADY_SetProperty (objHandle, pbHdr, (uint32_t)cbHdr, pbKeyID, (uint32_t)cbKeyID);
        }

        switch(vgdrm_status) {
        case VGC_DRM_STATUS_OK:
            status = pkS_OK;
            break;
        case VGC_DRM_STATUS_INVALID_REQUEST:
            status = pkE_INVALID_REQUEST;
            break;
        case VGC_DRM_STATUS_FAIL:
        default:
            status = pkE_FAIL;
            break;
        }
    }

    return status;
}

IXDRM_HRESULT CXDrm::AcquireDecryptContext(
        size_t cbKeyID,
        const uint8_t* pbKeyID,
        void **ppvDecryptContext )
{
    IXDRM_HRESULT result = pkS_OK;

    DecryptorMap::iterator it;
    DRM_ID oKID;

    if ( pbKeyID != NULL )
    {
        if (cbKeyID == sizeof(DRM_ID)) {
            memcpy( &oKID, pbKeyID, cbKeyID );
        } else {
            CXDRM_LOG_MESSAGE(("cbKeyID did not match size of DRM_ID type"));
            result = pkE_FAIL;
        }
    } else {
        memset(&oKID, 0, sizeof(DRM_ID));
    }

    if (result == pkS_OK) {
        it = g_oDecryptorMap.find(oKID);

        _DRM_DECRYPT_CONTEXT *poContext = NULL;

        if (it != g_oDecryptorMap.end()) {
            poContext = it->second;
            if (poContext != NULL) {
                *ppvDecryptContext = poContext;
            } else {
                CXDRM_LOG_MESSAGE(("Found a NULL Decrypt Context"));
                result = pkE_FAIL;
            }
        } else {
            poContext = (_DRM_DECRYPT_CONTEXT *)Oem_MemAlloc(sizeof(_DRM_DECRYPT_CONTEXT));
            if (poContext == NULL) {
                CXDRM_LOG_MESSAGE(("failed to allocate memory for Decrypt Context"));
                result = pkE_FAIL;
            } else {
                memset(poContext, 0, sizeof(_DRM_DECRYPT_CONTEXT));
                g_oDecryptorMap.insert(std::make_pair(oKID, poContext));
                *ppvDecryptContext = poContext;

                CXDRM_LOG_MESSAGE(("CXDrm::AcquireDecryptContext Decryptor count = %d\n", g_oDecryptorMap.size()));
            }
        }

        if (result == pkS_OK) {
            poContext->pBridge = (legacy_abr::AbrBridgeSmoothStream *) getBridge();
        }
    }

    return result;
}

IXDRM_HRESULT CXDrm::ReleaseDecryptContext(
        size_t cbKeyID,
        const uint8_t* pbKeyID )
{
    IXDRM_HRESULT result = pkS_OK;

    DecryptorMap::iterator it;
    DRM_ID oKID;

    if ( pbKeyID != NULL ) {
        if(cbKeyID == sizeof(DRM_ID)) {
            memcpy(&oKID, pbKeyID, cbKeyID);
        } else {
            CXDRM_LOG_MESSAGE(("cbKeyID did not match size of DRM_ID type"));
            result = pkE_FAIL;
        }
    } else {
        memset(&oKID, 0, sizeof(DRM_ID));
    }

    if (result == pkS_OK) {
        it = g_oDecryptorMap.find(oKID);

        if (it != g_oDecryptorMap.end()) {
            _DRM_DECRYPT_CONTEXT *poContext = it->second;
            Oem_MemFree(poContext);
            g_oDecryptorMap.erase(it);

            CXDRM_LOG_MESSAGE(("CXDrm::ReleaseDecryptContext Decryptor count = %d\n", g_oDecryptorMap.size()));
        } else {
            CXDRM_LOG_MESSAGE( ("CXDrm::ReleaseDecryptContext FAILED TO FIND KID [%02X%02X%02X%02X]\n",
                oKID.rgb[3], oKID.rgb[2], oKID.rgb[1], oKID.rgb[0] ) );
        }
    }

    return result;
}

IXDRM_HRESULT CXDrm::CanDecrypt( void *pvDecryptContext, bool fAbortPlayback )
{
    IXDRM_HRESULT status = pkE_FAIL;
    uint32_t status_flags = 0;
    uint32_t reserved = 0;
    _DRM_DECRYPT_CONTEXT *decryptCtx_ptr = static_cast<_DRM_DECRYPT_CONTEXT *>(pvDecryptContext);

    // ignoring the fAbortPlayback parameter
    legacy_abr::AbrBridgeSmoothStream* bridge = decryptCtx_ptr->pBridge;

    DEPRECATED_ABR_SESSION_CONFIG sessionConfig = bridge->getAbrSessionConfig();

    if (sessionConfig._sessionType == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD) {
        status = pkS_OK;
        CXDRM_LOG_MESSAGE( ("%s SEGMENTED_DOWNLOAD session, so returning pks_OK status", __FUNCTION__) );
    } else {
        VGC_DRM_STATUS vgdrm_status;
        uint32_t objHandle = bridge->retrieveDRMObjectHandle();

        if (m_pendingLicenceChallenge) {
            // Wait for a pending licence challenge to complete.
            Executive_WaitForEvent(m_licenceChallengeEvent, ABR_LICENCE_CHALLENGE_TIMEOUT);
            // Whether we succeeded or not, we're not waiting for this licence challenge any more.
            m_pendingLicenceChallenge = false;
        }
        vgdrm_status = VGC_DRM_PLAYREADY_GetStatus (objHandle, &status_flags, &reserved);
        CXDRM_LOG_MESSAGE( ("%s PLAYBACK session, VGC_DRM returns status 0x%x and flags 0x%x", __FUNCTION__, vgdrm_status, status_flags) );

        switch (vgdrm_status) {
        case VGC_DRM_STATUS_OK:
            if (status_flags & VGC_DRM_PLAYREADY_STATUS_FLAGS_OK) {
                status = pkS_OK;
                // fill in the key ID of the decrypt context with licence object handle if the licence is good
                memcpy(&(decryptCtx_ptr->oKID), &objHandle, 4);
            }
            break;
        case VGC_DRM_STATUS_OBJECT_NOT_FOUND:
        case VGC_DRM_STATUS_INVALID_REQUEST:
        case VGC_DRM_STATUS_FAIL:
        default:
            status = pkE_FAIL;
            break;
        }
    }

    return status;
}

IXDRM_HRESULT CXDrm::Decrypt(
        void *pvDecryptContext,
        uint8_t* pbData,
        size_t cbData,
        bool fIsAES,
        uint64_t qwSampleID,
        uint64_t qwOffset )
{
    _DRM_DECRYPT_CONTEXT *decryptCtx_ptr = static_cast<_DRM_DECRYPT_CONTEXT *>(pvDecryptContext);
    legacy_abr::AbrBridgeSmoothStream* bridge = decryptCtx_ptr->pBridge;
    // ignoring fIsAES

    IXDRM_HRESULT status = pkS_OK;


    CXDRM_LOG_MESSAGE_VERBOSE( ("CXDrm::Decrypt [%p] cbData: %u iv:%llu offset:%llu\n",
        pvDecryptContext, cbData, qwSampleID, qwOffset ) );

    // ABR_PREPROCESS_RESULT result = ABR_PREPROCESS_RESULT_FAILED;
    int decrypt_status = DEPRECATED_PREPROCESSING_NO_CALLBACK;

    unsigned char IV[16];

    // qwSampleID and qwOffset should be presented in Big Endian format
    // DRM only want the block offset, not the byte offset, so we divide our
    // offset value by 16.
    qwOffset /= 16;
#ifdef IS_LITTLE_ENDIAN
    bitstream::endian_swap(qwSampleID);
    bitstream::endian_swap(qwOffset);
#endif

    memcpy(&IV[0], &qwSampleID, 8); // qwSampleID should be in the first 8 bytes of the IV
    memcpy(&IV[8], &qwOffset, 8);   // qwOffset should be in the last 8 bytes of the IV
    decrypt_status = bridge->addDecryptRequest(IV, static_cast<unsigned char *>(pbData), cbData);

    status = (decrypt_status == DEPRECATED_PREPROCESSING_SUCCESSFUL) ? pkS_OK : pkE_FAIL;

    return status;
}

IXDRM_HRESULT CXDrm::DecryptBufferChain(
        void *pvDecryptContext,
        void* pInBufList,
        void* pOutBufList,
        bool fIsAES,
        uint64_t qwSampleID,
        uint64_t qwOffset )
{
    _DRM_DECRYPT_CONTEXT *decryptCtx_ptr = static_cast<_DRM_DECRYPT_CONTEXT *>(pvDecryptContext);
    legacy_abr::AbrBridgeSmoothStream* bridge = decryptCtx_ptr->pBridge;
    // ignoring fIsAES
    uint64_t subsample_qwOffset = qwOffset;
    uint64_t cumulative_qwOffset = qwOffset;
    uint8_t *subsample_ptr = NULL;
    uint32_t subsample_size = 0U;
    IXDRM_HRESULT status = pkS_OK;
    IXDRM_HRESULT subsample_decrypt_status;

    CXDRM_LOG_MESSAGE_VERBOSE( ("CXDrm::DecryptBufferChain [%p] in:%p out:%p iv:%llu offset:%llu\n",
        pvDecryptContext, pInBufList, pOutBufList, qwSampleID, qwOffset ) );

    // loop through the input buffer chain
    PIPTV_HAL_BUFFER pBufListItem = (PIPTV_HAL_BUFFER) pInBufList;

    while (NULL != pBufListItem) {
        if (((pBufListItem->u32Flags & IPTV_HAL_BUFFER_FLAG_DECRYPT) != 0)) {
            // When we copied the encrypted data, we put all encrypted data for this list into
            // a single contiguous block (if we could). All buffers in the list point to the same 
            // start point in the buffer, so we can take the last encrypted block in the list and 
            // use that to get the size of the block to decrypt.
            // If we had to split the encrypted data over more than one block we check for a change
            // of pointers and do an interim decrypt.
            // We know that we have copied the data to the correct offset within the buffer
            // in the Decoder calls, so we supply a pointer to the start of the buffer (not the
            // start of the data) to the decrypt call.
            if (subsample_ptr && pBufListItem->pBuf != subsample_ptr) {

                subsample_decrypt_status = Decrypt(pvDecryptContext, subsample_ptr, subsample_size,
                        fIsAES, qwSampleID, subsample_qwOffset);

                if (subsample_decrypt_status != pkS_OK) {
                    status = subsample_decrypt_status;
                }
                subsample_qwOffset = cumulative_qwOffset;
            }
            subsample_ptr = pBufListItem->pBuf;
            // We need to decrypt the whole of the buffer.
            subsample_size = pBufListItem->u32DataEnd;

            cumulative_qwOffset += pBufListItem->u32DataEnd - pBufListItem->u32DataStart;
        }
       pBufListItem = pBufListItem->pNext;
    }

    if (subsample_ptr != NULL) {
        subsample_decrypt_status = Decrypt(pvDecryptContext, subsample_ptr, subsample_size,
                fIsAES, qwSampleID, subsample_qwOffset);

        if (subsample_decrypt_status != pkS_OK) {
            status = subsample_decrypt_status;
        }
    }

    return status;
}

IXDRM_HRESULT CXDrm::Commit()
{
    return pkS_OK;
}

IXDRM_HRESULT CXDrm::GenerateChallenge(
        char** ppszUrl,
        const char* pszCustomData,
        char** ppszChallenge,
        bool fAllowCustomDataOverride )
{
    // All parameters are ignored */

    IXDRM_HRESULT status = pkS_OK;

    legacy_abr::AbrBridgeSmoothStream* bridge = (legacy_abr::AbrBridgeSmoothStream*) getBridge();

    VGC_DRM_STATUS st = VGC_DRM_PLAYREADY_Prepare ( bridge->retrieveDRMObjectHandle() );

    m_pendingLicenceChallenge = true;

    switch (st)
    {
    case VGC_DRM_STATUS_OK:
        status = pkS_OK;
        break;
    case VGC_DRM_STATUS_OBJECT_NOT_FOUND:
    case VGC_DRM_STATUS_FAIL:
    default:
        status = pkE_FAIL;
        break;
    }

    return status;
}

IXDRM_HRESULT CXDrm::ProcessResponse( const char* pszResponse )
{
    // ignoring all parameters

    return pkS_OK;
}

IXDRM_HRESULT CXDrm::SendHttp(
        const char* szContentType,
        const char* szRequest,
        char** pszResponse,
        const char* szURL)
{
    // ignoring all parameters

    return pkS_OK;
}

void CXDrm::Reset()
{
    /* do nothing */
}

void CXDrm::MemFree( void* ptr )
{
    if (ptr)
    {
        Oem_MemFree(ptr);
    }
}

XDRM_VERSION_CODE CXDrm::GetDRMVersionCode()
{
    return XDRM_VERSIONCODE_PLAYREADY;
}

IXDRM_HRESULT CXDrm::GetContentProperty(
        XDRM_CONTENT_PROPERTY eProperty,
        uint8_t* pbProperty,
        uint32_t* pcbProperty )
{
    IXDRM_HRESULT status = pkE_FAIL;
    bool property_is_valid = true;

    VGC_DRM_PR_GET_PROPERTY property;
    switch (eProperty)
    {
    case XDRM_PROP_DECRYPTORSETUP:
        property = DRM_PR_CGP_DECRYPTORSETUP;
        CXDRM_LOG_MESSAGE( ("CXDrm::GetContentProperty recognised XDRM_PROP_DECRYPTORSETUP property (%d)\n", eProperty) );
        break;

    default:
        property_is_valid = false;
        CXDRM_LOG_MESSAGE( ("CXDrm::GetContentProperty invalid property (%d)\n", eProperty) );
    }

    if (property_is_valid)
    {
        legacy_abr::AbrBridgeSmoothStream* bridge = (legacy_abr::AbrBridgeSmoothStream*) getBridge();

        DEPRECATED_ABR_SESSION_CONFIG config = bridge->getAbrSessionConfig();

        if (config._sessionType == DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD) {
            status = pkS_OK;
            CXDRM_LOG_MESSAGE( ("%s SEGMENTED_DOWNLOAD session, so returning pks_OK status", __FUNCTION__) );
        } else {
            VGC_DRM_STATUS vgdrm_status = VGC_DRM_PLAYREADY_GetProperty (bridge->retrieveDRMObjectHandle(), property, pbProperty, pcbProperty);

            switch (vgdrm_status)
            {
            case VGC_DRM_STATUS_OK:
                status = pkS_OK;
                break;
            case VGC_DRM_STATUS_INVALID_REQUEST:
                status = pkE_INVALID_REQUEST;
                break;
            case VGC_DRM_STATUS_FAIL:
                status = pkE_FAIL;
                break;
            default:
                status = pkE_FAIL;
            }
        }
    }
    else
    {
        status = pkE_INVALID_REQUEST;
    }

    return status;
}


IXDRM_HRESULT CXDrm::GetPropertyFromResponse(
            const uint8_t *pbResponse,
            size_t cbResponse,
            XDRM_RESPONSE_PROPERTY eProperty,
            char **ppszPropertyData )
{
    // ignoring all parameters

    return pkS_OK;
}


void CXDrm::BeginTransaction()
{
    //
    // Wait for any existing transaction to complete before starting another one
    //
    legacy_abr::porting::mutex::scoped_lock lock(s_OperationLock);

    while( m_fInTransaction )
    {
        lock.unlock();
        Executive_Sleep( DRM_TRANSACTION_LOOP_DELAY );
        lock.lock();
    }
    m_fInTransaction = true;
}

void CXDrm::EndTransaction()
{
    legacy_abr::porting::mutex::scoped_lock lock(s_OperationLock);

    if( !m_fInTransaction )
    {
        pkASSERT( false );
    }
    m_fInTransaction = false;
}

void CXDrm::_RequireTransaction()
{
    bool fInTransaction = false;
    legacy_abr::porting::mutex::scoped_lock lock(s_OperationLock);

    fInTransaction = m_fInTransaction;
    if( !fInTransaction )
    {
        pkASSERT( false );
    }
}

bool CXDrm::SetDiagDelegate( IXDrmDiagDelegate* poIXDrmDiagDelegate )
{
    legacy_abr::porting::mutex::scoped_lock lock(s_OperationLock);
    m_poIXDrmDiagDelegate = poIXDrmDiagDelegate;

    return true;
}


//
// ========================================================================
// IXDrm factory API implementation
// ========================================================================

IXDRM_HRESULT WINAPI XDRM_CreateInstance( IXDrm **ppXDrm )
{
    return CXDrm::_CreateInstance(ppXDrm);
}

//
// Destroy an IXDrm instance. First the reference count is decremented
// and if is reaches 0, the singleton XDrm instance is destroyed,
// otherwise the singleton XDrm instance is left alone.
//
IXDRM_HRESULT WINAPI XDRM_DestroyInstance( IXDrm *pXDrm )
{
    return CXDrm::_DestroyInstance(pXDrm);
}

