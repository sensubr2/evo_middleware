///////////////////////////////////////////////////////////////////////////////
//
//  Copyright (c) Microsoft Corporation.  All Rights Reserved.
//
//  This file is marked as "sample".
//
///////////////////////////////////////////////////////////////////////////////

/**@@@+++@@@@******************************************************************
**
** Microsoft (r) PlayReady (r)
** Copyright (c) Microsoft Corporation. All rights reserved.
**
***@@@---@@@@******************************************************************
*/

#pragma once


#include "IXDrm.h"
#include "PortableObjects.h"

typedef IXDRM_HRESULT (*XDrmPolicyCallbackPtr)(
    const void *f_pvCallbackData,
    uint32_t    f_dwCallbackType,
    const void *f_pv );

class CXDrm : public IXDrm
{
private:
    CXDrm();
    ~CXDrm();

public:
    static IXDRM_HRESULT _CreateInstance( IXDrm **ppXDrm );
    static IXDRM_HRESULT _DestroyInstance( IXDrm *pXDrm );
    static IXDRM_HRESULT DestroyVGCDRMObject(uint32_t objectHandle);

// IXDrm implementation:

/*===========================================================================*/
/**  @brief Init method of the CXDrm class.
  * Initialises the current instance using the supplied callback and callback context.
  * Calls the VGC_DRM API function: #VGC_DRM_License_CreateObjectByIdentifier
  *
  * @param[in] pfnCallback The output protection level policy callback.
  * @param[in] pvCallbackContext A pointer to the context (parameter object) used to call the policy callback.
  *
  * @retval #pkS_OK if the operation is successful; otherwise, a corresponding error code
  */
    IXDRM_HRESULT Init( XDrmOPLCallbackPtr pfnCallback, void* pvCallbackContext );


/*===========================================================================*/
/**  @brief SetRights method of the CXDrm class.
  * Originally intended to set the rights that the content license must satisfy in
  * order for the content to be played back.
  * Now this method always returns success and all parameters are ignored
  *
  * @param[in] ulRights A bitwise combination of the enumeration values that specify
  *                     the rights that must be satisfied for playback to occur.
  *                     The enumeration values are defined in the enumeration XDRM_RIGHTS
  *
  * @retval now returns #pkS_OK in all cases
  */
    IXDRM_HRESULT SetRights( unsigned long ulRights );


/*===========================================================================*/
/**  @brief SetEnhancedData method of the CXDrm class.
  * Sets the current DRM header and an optional key ID.
  * Calls the VGC_DRM API function: #VGC_DRM_License_PRSetProperty
  *
  * @param[in] cbHdr The size of the DRM header in bytes.
  * @param[in] pbHdr A pointer to a buffer containing the DRM header.
  * @param[in] cbKeyID The size of the optional key ID in bytes.
  * @param[in] pbKeyID A pointer to a buffer containing the key ID.
  *
  * @retval #pkS_OK if the operation is successful, or
  * @retval #pkE_INVALID_REQUEST if one or more parameters are invalid, or
  * @retval #pkE_FAIL if the operation failed.
  */
    IXDRM_HRESULT SetEnhancedData(
            size_t cbHdr,
            const uint8_t* pbHdr,
            size_t cbKeyID,
            const uint8_t* pbKeyID );


/*===========================================================================*/
/**  @brief AcquireDecryptContext method of the CXDrm class.
  * Originally intended to retrieve the decrypt context that is associated with the supplied key ID.
  * Now this method always returns success and all parameters are ignored
  *
  * @param[in] cbKeyID The size of the optional key ID in bytes.
  * @param[in] pbKeyID A pointer to a buffer containing the key ID.
  * @param[out] ppvDecryptContext When this method returns successfully, contains a pointer to the
  *                               decrypt context that is associated with the supplied key ID.
  *
  * @retval Now always returns #pkS_OK in all cases.
  */
    IXDRM_HRESULT AcquireDecryptContext(
            size_t cbKeyID,
            const uint8_t* pbKeyID,
            void **ppvDecryptContext );


/*===========================================================================*/
/**  @brief ReleaseDecryptContext method of the CXDrm class.
  * Originally intended to release the decrypt context that is associated with the supplied key ID.
  * Now this method always returns success and all parameters are ignored
  *
  * @param[in] cbKeyID The size of the key ID in bytes.
  * @param[in] pbKeyID A pointer to a buffer containing the key ID.
  *
  * @retval Now always returns #pkS_OK in all cases.
  */
    IXDRM_HRESULT ReleaseDecryptContext(
            size_t cbKeyID,
            const uint8_t* pbKeyID );


/*===========================================================================*/
/**  @brief CanDecrypt method of the CXDrm class.
  * Locates a license that has playback rights for a piece of content and binds it to the supplied decrypt context.
  * Calls the VGC_DRM API function: #VGC_DRM_License_GetStatus
  *
  * @param[in] pvDecryptContext A pointer to the decrypt context.
  * @param[in] fAbortPlayback true to abort playback if an error occurs; otherwise false.
  *
  * @retval #pkS_OK if the operation is successful; otherwise, a corresponding error code
  */
    IXDRM_HRESULT CanDecrypt(
            void *pvDecryptContext,
            bool fAbortPlayback );


/*===========================================================================*/
/**  @brief Decrypt method of the CXDrm class.
  * Decrypts a single subsample buffer.
  * Calls the ABR Bridge #ABR_ASYNC_PREPROCESS_CHUNK callback
  *
  * @param[in] pvDecryptContext A pointer to the decrypt context that is associated with the subsample.
  * @param[in] pbData A pointer to a buffer containing the subsample data.
  * @param[in] cbData The size of the subsample buffer in bytes.
  * @param[in] fIsAES true to indicate that the subsample is encrypted using Advanced Encryption Standard (AES) encryption; otherwise, false.
  * @param[in] qwSampleID The initialisation vector associated with the subsample.
  * @param[in] qwOffset The offset of the subsample within the buffer specified in the pbData parameter, in bytes.
  *
  * @retval #pkS_OK if the operation is successful; otherwise, a corresponding error code
  */
    IXDRM_HRESULT Decrypt(
            void *pvDecryptContext,
            uint8_t* pbData,
            size_t cbData,
            bool fIsAES,
            uint64_t qwSampleID,
            uint64_t qwOffset );


/*===========================================================================*/
/**  @brief DecryptBufferChain method of the CXDrm class.
  * Decrypts a chain of subsample buffers.
  *
  * The list parameters pInBufList and pOutBufList are formed as a singly-linked list
  * of IPTV_HAL_BUFFER nodes. Each IPTV_HAL_BUFFER instance contains a pointer to the
  * next instance in the list.
  * Because AES is the only encryption algorithm that is currently supported, the value
  * of the fIsAES parameter must be set to true; otherwise the operation fails.
  *
  * @param[in] pvDecryptContext A pointer to the decrypt context that is associated with the subsamples in the chain.
  * @param[in] pInBufList The list of subsample buffers to decrypt.
  * @param[in] pOutBufList When this method returns successfully, contains a list of subsample buffers that contain the decrypted subsample data.
  * @param[in] fIsAES true to indicate that the subsamples are encrypted using Advanced Encryption Standard (AES) encryption; otherwise, false.
  * @param[in] qwSampleID The initialization vector associated with the subsample.
  * @param[in] qwOffset The offset of the subsample within the buffer specified in IPTV_HAL_BUFFER node, in bytes.
  *
  * @retval Now returns #pkS_OK in all cases
  */
    IXDRM_HRESULT DecryptBufferChain(
            void *pvDecryptContext,
            void* pInBufList,
            void* pOutBufList,
            bool fIsAES,
            uint64_t qwSampleID,
            uint64_t qwOffset );


/*===========================================================================*/
/**  @brief Commit method of the CXDrm class.
  * Originally intended to commit the bind operation.
  * Now this method always returns success and all parameters are ignored
  *
  * @retval Now returns #pkS_OK in all cases
  */
    IXDRM_HRESULT Commit();


/*===========================================================================*/
/**  @brief GenerateChallenge method of the CXDrm class.
  * Generates a license acquisition challenge against the specified URL.
  * Calls the VGC_DRM API function: #VGC_DRM_License_Prepare
  *
  * @param[out] ppszUrl A pointer to a buffer where the license acquisition URL will be written.
  * @param[in] pszCustomData A string containing custom data that will be sent as part of the challenge.
  * @param[out] ppszChallenge A pointer to a buffer where the license acquisition challenge will be written.
  * @param[out] ppwszPostDataFileName Reserved.
  *
  * @retval #pkS_OK if the operation is successful; otherwise, a corresponding error code
  */
    IXDRM_HRESULT GenerateChallenge(
            char** ppszUrl,
            const char* pszCustomData,
            char** ppszChallenge,
            bool fAllowCustomDataOverride );


/*===========================================================================*/
/**  @brief ProcessResponse method of the CXDrm class.
  * Originally intended to process the response from a license acquisition challenge.
  * Now this method always returns success and all parameters are ignored
  *
  * @param[int] pszResponse The license acquisition response.
  * @param[int] ppoLicResponse Reserved.
  *
  * @retval now returns #pkS_OK in all cases.
  */
    IXDRM_HRESULT ProcessResponse( const char* pszResponse );


/*===========================================================================*/
/** @brief SendHttp method of the CXDrm class.
  * Originally intended to send an HTTP POST request to the specified URL.
  * Now this method always returns success and all parameters are ignored
  *
  * @param[in] szContentType The media type of the HTTP request.
  * @param[in] szRequest The body of the HTTP request.
  * @param[out] pszResponse When this method returns successfully, contains the HTTP response.
  * @param[in] szURL The URL that the HTTP request is sent to.
  * @param[in] bCookies Reserved.
  *
  * @retval now returns #pkS_OK in all cases.
  */
    IXDRM_HRESULT SendHttp(
            const char* szContentType,
            const char* szRequest,
            char** pszResponse,
            const char* szURL );

/*===========================================================================*/
/** @brief Reset method of the CXDrm class.
  * Originally intended to resets the DRM solution.
  * Now this method does nothing.
  */
    void Reset();


/*===========================================================================*/
/** @brief Reset method of the CXDrm class.
  * Originally intended to free a memory buffer which has been allocated internally
  * by a method of the derived class.
  * Now this method ignores all parameters and does nothing.
  */
    void MemFree( void* ptr );


/*===========================================================================*/
/** @brief SendHttp method of the CXDrm class.
  * Returns a version code which indicates the DRM solution that has been
  * implemented by the derived class.
  *
  * @retval XDRM_VERSION_CODE One of the enumeration values that indicates the DRM
  *         solution that has been implemented.
  */
    XDRM_VERSION_CODE GetDRMVersionCode();


/*===========================================================================*/
/**  @brief GetContentProperty method of the CXDrm class.
  * Retrieves the value of the specified property that is associated with the content.
  * Calls the VGC_DRM API function: #VGC_DRM_License_PRGetProperty
  *
  * @param[in] eProperty The property to retrieve.
  * @param[in] pbProperty A pointer to a buffer where the value of the property will be written.
  * @param[in/out] pcbProperty A pointer to an integer that initially contains the size of the
  *                            property buffer in bytes, and that will contain the number of bytes
  *                            used to store the property when this method returns successfully.
  *
  * @retval #pkS_OK if the operation is successful, or
  * @retval #pkE_INVALID_REQUEST if one or more parameters are invalid, or
  * @retval #pkE_FAIL if the operation failed.
  */
    IXDRM_HRESULT GetContentProperty(
            XDRM_CONTENT_PROPERTY eProperty,
            uint8_t* pbProperty,
            uint32_t* pcbProperty );


/*===========================================================================*/
/** @brief GetPropertyFromResponse method of the CXDrm class.
  * Originally intended to retrieves the value of the specified property from the DRM protocol response.
  * Now this method always returns success and all parameters are ignored
  *
  * @param[in] pbResponse The DRM protocol response.
  * @param[in] cbResponse The size of the DRM protocol response, in bytes.
  * @param[in] eProperty The property to retrieve.
  * @param[in] ppszPropertyData A pointer to a buffer where the property value will be written.
  *
  * @retval now returns #pkS_OK in all cases.
  */
    IXDRM_HRESULT GetPropertyFromResponse(
            const uint8_t *pbResponse,
            size_t cbResponse,
            XDRM_RESPONSE_PROPERTY eProperty,
            char **ppszPropertyData );


/*===========================================================================*/
/** @brief BeginTransaction method of the CXDrm class.
  * Begins a new transaction frame.
  *
  * Transactions are used to ensure that the state of the DRM solution can only
  * change at safe boundaries where the decryption engine can be kept in sync with
  * other parts of the playback pipeline, such as content decoding.
  * The implementation must ensure that only one transaction frame is active at a time
  * in order to ensure correct operation of the playback pipeline
  */
    void BeginTransaction();


/*===========================================================================*/
/** @brief EndTransaction method of the CXDrm class.
  * Ends the current transaction frame.
  *
  * Transactions are used to ensure that the state of the DRM solution can only
  * change at safe boundaries where the decryption engine can be kept in sync with
  * other parts of the playback pipeline, such as content decoding.
  * The implementation must ensure that only one transaction frame is active at a time
  * in order to ensure correct operation of the playback pipeline
  */
    void EndTransaction();


/*===========================================================================*/
/** @brief SetDiagDelegate method of the CXDrm class.
  * Associates the specified diagnostic object with the current instance.
  *
  * @param[in] poIXDrmDiagdelegate The IXDrmDiagDelegate object that will be associated with the current instance.
  *
  * @retval true if the IXDrmDiagDeleage object was successfully associated with the current instance; otherwise, false
  */
    bool SetDiagDelegate( IXDrmDiagDelegate* poIXDrmDiagDelegate );

    static CXDrm *s_poCXDrm;

    bool m_pendingLicenceChallenge;
    pkHANDLE m_licenceChallengeEvent;

private: // methods

    IXDRM_HRESULT _Init();
    IXDRM_HRESULT _InitDRMIfRequired( bool *f_pfJustInitialized );
    void _RequireTransaction();

private: // state

    XDrmOPLCallbackPtr m_pfnXDrmPolicyCallback;
    void *m_pfnXDrmPolicyCallbackContext;

    bool m_fInTransaction;
    bool m_fInit;
    bool m_fInitDRM;
    bool m_fPendingOnPreprocess;

    IXDrmDiagDelegate* m_poIXDrmDiagDelegate;

    //
    // Singleton reference tracking state:
    //
    static legacy_abr::porting::mutex s_FactoryLock;

    static int s_nRefCount;
    static IXDrm *s_poXDrm;

    // Method operation lock
    static legacy_abr::porting::mutex s_OperationLock;

    //
    typedef legacy_abr::porting::vector<uint32_t> VectorHandle;
    static VectorHandle m_objHandles;

};

