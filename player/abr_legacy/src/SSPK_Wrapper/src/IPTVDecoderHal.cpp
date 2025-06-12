
#include <assert.h>
#include <fcntl.h>
#include <semaphore.h>
#include <stdlib.h>
#include <unistd.h>

#include "HaltoABRBridge.h"

// #define HAL_TRACE_ENABLE_DECODER

#if defined(HAL_TRACE_ENABLE_DECODER)

#define HAL_DECODER_MSG( printf_exp ) ( Executive_DebugPrintf printf_exp )

#else

#define HAL_DECODER_MSG( printf_exp )   ( void ) 0

#endif

#define HAL_DECODER_ERRMSG( printf_exp ) ( Executive_DebugPrintf printf_exp )

#define HAL_DECODER_OUTPUT( printf_exp ) ( Executive_DebugPrintf printf_exp )



#define HAL_TRACE_ENABLE_CLOCK

#if defined(HAL_TRACE_ENABLE_CLOCK)

#define HAL_CLOCK_MSG( printf_exp ) ( Executive_DebugPrintf printf_exp )

#else

#define HAL_CLOCK_MSG( printf_exp )   ( void ) 0

#endif

#define HAL_CLOCK_ERRMSG( printf_exp ) ( Executive_DebugPrintf printf_exp )

#define HAL_CLOCK_OUTPUT( printf_exp ) ( Executive_DebugPrintf printf_exp )


#define HAL_TRACE_ENABLE_CLOCK_GETTIME

#define HAL_CLOCK_USE_DECODER_PTS 1

// Frame rate in trick modes is 4 frames per second, represented as a PTS frame interval.
#define HAL_DECODER_TRICK_FRAME_RATE (250 * 90) 

#define BIT_33_SET(x) (x & 0x0000000100000000ULL)

static UINT64 f_firstPartPts = 0;

typedef struct SDecoderContext
{
    SDecoderContext() :
        is_video(false),
        iframeOnly(false),
        clock(0),
        chain (),
        pts(0),
        deliveryMode(DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING)
    {
    }

    bool is_video;
    bool iframeOnly;
    struct SDecoderClockContext*    clock;
    PIPTV_HAL_BUFFER chain;
    IPTV_HAL_DECODER_TIME pts;
    DEPRECATED_ABR_DELIVERY_MODE deliveryMode;
    IPTV_HAL_DECODER_VALUE_VIDEO_PICTUREINFO_EX   pictInfo;
} SDECODERCONTEXT;

struct SDecoderClockContext
{
    SDecoderClockContext()
        : dtStart(0)
        , dtEpoch(0)
        , dtStoppedTime(0)
        , dtLastDisplayPts(0)
        , dtLastSuppliedPts(0)
        , isClockRunning(false)
        , uiInstance(0)
        , pBridge(NULL)
        , iframeOnly(false)
        , hasSeenValidPts(false)
    {
    }

    IPTV_HAL_DECODER_TIME dtStart;
    IPTV_HAL_DECODER_TIME dtEpoch;
    IPTV_HAL_DECODER_TIME dtStoppedTime;
    IPTV_HAL_DECODER_TIME dtLastDisplayPts;
    IPTV_HAL_DECODER_TIME dtLastSuppliedPts;
    bool isClockRunning;

    unsigned int uiInstance;
    void * pBridge;

    bool iframeOnly;
    bool hasSeenValidPts;

    legacy_abr::porting::mutex ckMutex;
    legacy_abr::porting::list<SDECODERCONTEXT> pendingIFrames;
    

};

#define BITS_30_TO_32 ((int64_t)0x1C0000000LLU)
#define SHIFT_B32_TO_B3 (29)
#define BITS_15_TO_29 ((int64_t)0x3FFF8000)
#define SHIFT_B29_TO_B15 (14)
#define BITS_0_TO_14  ((int64_t)0x00007FFF)

#define IPTV_HAL_PTS_UNDEFINED ((IPTV_HAL_DECODER_TIME)-1)

// Local method forward declarations
void sendChainToDecoder(const SDECODERCONTEXT * s, bool doDisplay);
void getLastDisplayPtsInternal(SDecoderClockContext* pDCC, IPTV_HAL_DECODER_TIME *pDecoderTimeResult);

iptv_hal_error IPTV_HAL_Decoder_HALInit()
{
    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_HALExit()
{

    return IPTV_HAL_ERROR_SUCCESS;
}

/* ------------------------------------------------------------------------------------------------------------------------- */

iptv_hal_error IPTV_HAL_Decoder_Acquire(PIPTV_HAL_DECODER_ACQUIRE pAcqParams, LPVOID *ppvDecoderContext)
{
    iptv_hal_error rc;

    if ( pAcqParams->eAudioType != IPTV_HAL_DECODER_AUDIOTYPE_NORMAL )
    {
        rc = IPTV_HAL_ERROR_FAILED;
    }
    else
    {
        SDECODERCONTEXT* s = NULL;

        switch( pAcqParams->eCodecType )
        {
        case IPTV_HAL_DECODER_CODECTYPE_VIDEO_H264:
            s = new SDECODERCONTEXT;
            if ( s == NULL )
            {
                rc = IPTV_HAL_ERROR_FAILED;
            }
            else
            {
                s->is_video = true;
                rc = IPTV_HAL_ERROR_SUCCESS;
            }
            break;
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_AAC:
            s = new SDECODERCONTEXT;
            if ( s == NULL )
            {
                rc = IPTV_HAL_ERROR_FAILED;
            }
            else
            {
                s->is_video = false;
                rc = IPTV_HAL_ERROR_SUCCESS;
            }
            break;
        case IPTV_HAL_DECODER_CODECTYPE_VIDEO_MPEG2:
        case IPTV_HAL_DECODER_CODECTYPE_VIDEO_VC1:
        case IPTV_HAL_DECODER_CODECTYPE_VIDEO_WMV9:
        case IPTV_HAL_DECODER_CODECTYPE_VIDEO_AVS:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_AC3:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_PCM:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_MPEG:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_WMASTD:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_WMATS:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_AVS:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_EAC3:
        case IPTV_HAL_DECODER_CODECTYPE_AUDIO_WMAPRO:
        default:
            HAL_DECODER_ERRMSG(("%s() unhandled codec type ????", __FUNCTION__ ));
            rc = IPTV_HAL_ERROR_DEVICEERROR;
            break;
        }

        ppvDecoderContext[0] = s;
    }

    return rc;
}

iptv_hal_error IPTV_HAL_Decoder_Init(LPVOID pvDecoderContext, PIPTV_HAL_DECODER_INIT pInitParams)
{
    /* AAC has a header */
    SDECODERCONTEXT *s = (SDECODERCONTEXT*)pvDecoderContext;
    s->clock = (struct SDecoderClockContext*)pInitParams->pClockContext;
    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_ReleaseDecoder(LPVOID pvDecoderContext)
{

    IPTV_HAL_Decoder_Flush(pvDecoderContext, false, false);
    delete (SDECODERCONTEXT*)pvDecoderContext;
    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_SetValue(
    LPVOID pvDecoderContext,
    IPTV_HAL_DECODER_VALUETYPE eValueType,
    const LPVOID pValueData,
    UINT32 nValueDataLength)
{
    iptv_hal_error rc;
    SDECODERCONTEXT* s = (SDECODERCONTEXT*)pvDecoderContext;

    switch( eValueType )
    {
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_WMV9:
        HAL_DECODER_MSG(("%s( VIDEO_WMV9 )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_MACROVISION:
        HAL_DECODER_MSG(("%s( VIDEO_MACROVISION )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_CGMSA:
        HAL_DECODER_MSG(("%s( VIDEO_CGMSA )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_CCPASSTHROUGH:
        HAL_DECODER_MSG(("%s( VIDEO_CCPASSTHROUGH )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_PICTUREINFO:
        /* ignore for now */
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_CURRENTPTS:
        HAL_DECODER_MSG(("%s( VIDEO_CURRENTPTS: Warning, should not have been called )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_ORIGPTS:
        HAL_DECODER_MSG(("%s( VIDEO_ORIGPTS )", __FUNCTION__ ));
        //s->pts = *(IPTV_HAL_DECODER_TIME *)pValueData;
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_PICTUREINFO_EX:
        {
            IPTV_HAL_DECODER_VALUE_VIDEO_PICTUREINFO_EX*   pictInfo;

            pictInfo = (IPTV_HAL_DECODER_VALUE_VIDEO_PICTUREINFO_EX*)pValueData;

            s->pictInfo = *pictInfo;
        }
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_WMA:
        HAL_DECODER_MSG(("%s( AUDIO_WMA )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_CURRENTPTS:
        HAL_DECODER_MSG(("%s( AUDIO_CURRENTPTS )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_KARAOKE:
        HAL_DECODER_MSG(("%s( AUDIO_KARAOKE )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_VOLUME:
        HAL_DECODER_MSG(("%s( AUDIO_VOLUME )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_PANNING:
        HAL_DECODER_MSG(("%s( AUDIO_PANNING )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_OUTPUTFORMAT:
        HAL_DECODER_MSG(("%s( AUDIO_OUTPUTFORMAT )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_SPDIFCHANNELSTATUS:
        HAL_DECODER_MSG(("%s( AUDIO_SPDIFCHANNELSTATUS )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_LINESTATE:
        HAL_DECODER_MSG(("%s( AUDIO_LINESTATE )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_DOLBYTB11:
        HAL_DECODER_MSG(("%s( AUDIO_DOLBYTB11 )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;

    /* stubs. called by library but the values are not needed for playready */
    case IPTV_HAL_DECODER_VALUETYPE_DRM_SETHANDLE:
    case IPTV_HAL_DECODER_VALUETYPE_DRM_SETKEYID:
    case IPTV_HAL_DECODER_VALUETYPE_DRM_SETSAMPLEID:
    case IPTV_HAL_DECODER_VALUETYPE_DRM_SETOPL:
        rc = IPTV_HAL_ERROR_SUCCESS;
        break;

    case IPTV_HAL_DECODER_VALUETYPE_STREAM_SET_EOS:
        {
            HAL_DECODER_MSG(("Ignoring variable STREAM_SET_EOS %s", ((bool*)pValueData)[0]?"True":"False"));
            rc = IPTV_HAL_ERROR_SUCCESS;
        }
        break;
    case IPTV_HAL_DECODER_VALUETYPE_STREAM_SET_PLAYRATE:
        {
            HAL_DECODER_MSG(("Ignoring variable STREAM_SET_PLAYRATE %f", ((float*)pValueData)[0] ));
            rc = IPTV_HAL_ERROR_SUCCESS;
        }
        break;
    default:
        HAL_DECODER_ERRMSG(("%s( ??? )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    }
    return rc;
}

iptv_hal_error IPTV_HAL_Decoder_GetValue(
    LPVOID                         pvDecoderContext,
    IPTV_HAL_DECODER_VALUETYPE     eValueType,
    const LPVOID                 pValueData,
    UINT32*                     pValueDataLength)
{
    iptv_hal_error rc;
    SDECODERCONTEXT* s = (SDECODERCONTEXT*)pvDecoderContext;

    switch( eValueType )
    {
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_WMV9:
        HAL_DECODER_ERRMSG(("%s( VIDEO_WMV9 )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_MACROVISION:
        HAL_DECODER_ERRMSG(("%s( VIDEO_MACROVISION )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_CGMSA:
        HAL_DECODER_ERRMSG(("%s( VIDEO_CGMSA )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_CCPASSTHROUGH:
        HAL_DECODER_ERRMSG(("%s( VIDEO_CCPASSTHROUGH )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_PICTUREINFO:
        HAL_DECODER_ERRMSG(("%s( VIDEO_PICTUREINFO )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;

    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_DIAGS:
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_DIAGS:
        /* The actual data is irrelevant, the caller can handle failure and
           the reference implementation didn't have anything in here - so
           I've removed my code too since it simplifies my interface for
           Fusion. */
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_ORIGPTS:
        HAL_DECODER_ERRMSG(("%s( VIDEO_ORIGPTS ) - error surely", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_CURRENTPTS:
        /* can treat audio and video PTS the same */
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_CURRENTPTS:
        {
            PIPTV_HAL_DECODER_VALUE_VIDEO_CURRENTPTS arg = (PIPTV_HAL_DECODER_VALUE_VIDEO_CURRENTPTS)pValueData;
            (void)IPTV_HAL_Decoder_Clock_GetTime(s->clock, &arg->CurrentPTS);
            rc = IPTV_HAL_ERROR_SUCCESS;
        }
        break;
    case IPTV_HAL_DECODER_VALUETYPE_STREAM_GET_DECODERSTALL:
        {
            bool* v = (bool*)pValueData;
            *v = false;
            rc = IPTV_HAL_ERROR_SUCCESS;
        }
        break;
    case IPTV_HAL_DECODER_VALUETYPE_STREAM_GET_RENDERDONE:  /* exhausted but not stalled? Used to signal end of rendering at EOS? */
        {
            // This is used by the SSPK to check that all data has been consumed at EOS, before the clock is stopped.
            // In trick modes, since we can be queueing up frames and pacing them out, we don't want to return that
            // rendering is done until our queue of frames has been consumed.
            // In normal playback we will return that rendering is done.
            bool* boolVal = (bool*)pValueData;
            if (s->iframeOnly && !s->clock->pendingIFrames.empty()) {
                *boolVal = false;
            } else {
                *boolVal = true;
            }
            rc = IPTV_HAL_ERROR_SUCCESS;
        }
        break;
    case IPTV_HAL_DECODER_VALUETYPE_VIDEO_PICTUREINFO_EX:
        HAL_DECODER_ERRMSG(("%s( VIDEO_PICTUREINFO_EX )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_WMA:
        HAL_DECODER_ERRMSG(("%s( AUDIO_WMA )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_KARAOKE:
        HAL_DECODER_ERRMSG(("%s( AUDIO_KARAOKE )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_VOLUME:
        HAL_DECODER_ERRMSG(("%s( AUDIO_VOLUME )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_PANNING:
        HAL_DECODER_ERRMSG(("%s( AUDIO_PANNING )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_OUTPUTFORMAT:
        HAL_DECODER_ERRMSG(("%s( AUDIO_OUTPUTFORMAT )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_SPDIFCHANNELSTATUS:
        HAL_DECODER_ERRMSG(("%s( AUDIO_SPDIFCHANNELSTATUS )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_LINESTATE:
        HAL_DECODER_ERRMSG(("%s( AUDIO_LINESTATE )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    case IPTV_HAL_DECODER_VALUETYPE_AUDIO_DOLBYTB11:
        HAL_DECODER_ERRMSG(("%s( AUDIO_DOLBYTB11 )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    default:
        HAL_DECODER_ERRMSG(("%s( ??? )", __FUNCTION__ ));
        rc = IPTV_HAL_ERROR_FAILED;
        break;
    }
    return rc;
}

iptv_hal_error IPTV_HAL_Decoder_SetPlayMode (LPVOID pvDecoderContext, bool bIFrameOnly)
{
    // The decoder context needs to store an IFrameOnly flag so that we know
    // to call renderdata at the end of each IPTV_HAL_Decoder_Decode
    SDECODERCONTEXT* s = (SDECODERCONTEXT*)pvDecoderContext;
    s->iframeOnly = bIFrameOnly;
    s->clock->iframeOnly = bIFrameOnly;
    return IPTV_HAL_ERROR_SUCCESS;
}

// ignore comment in original implementation - this code DOES NOT DO DECRYPTION and is only called as passthrough.
// the decrypt is done inplace before calling this. Both playready and pass paths go via this code whose
// job is to copy data from the input chain to the output chain.
//
// I could make this a noop and use the input chain in the prepare-decrypt-decode chain because the SDK preserves
// the input from prepare until decode is complete - making this copyless
iptv_hal_error IPTV_HAL_Crypto_DecryptAVPayload(PIPTV_HAL_BUFFER pInBufList,
                                                PIPTV_HAL_BUFFER pOutBufList,
                                                IPTV_HAL_CRYPTO_KEY_REGISTER_INDEX sourceBoundaryKeyRegisterId,
                                                UINT64 sampleID,
                                                UINT64 sampleByteOffset,
                                                PBYTE keyID,
                                                UINT32 keyIDLength)

{
    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_PrepareForDecode(
    LPVOID                     pvDecoderContext,
    PIPTV_HAL_BUFFER         pInBufList,
    bool                     bPTSValid,
    IPTV_HAL_DECODER_TIME     PTSTime90khz)
{
    SDECODERCONTEXT* s = (SDECODERCONTEXT*)pvDecoderContext;

    iptv_hal_error halErrorCode = IPTV_HAL_ERROR_DECODER_ESFIFO_FULL;
    PIPTV_HAL_BUFFER pOutBufList;

    // Check the AbrBridge status to make sure we still want to deliver data
    // If we don't, then by returning IPTV_HAL_ERROR_DECODER_ESFIFO_FULL
    // we can fool the SSPK into stopping delivery immediately.
    // We do this only if we are paused because we know that we will want to start 
    // again from the same position. In other modes we will allow the data
    // to be copied to our lists, but we may choose to discard it rather than 
    // write it to the decoders.
    s->deliveryMode = getCurrentDeliveryMode(s->clock->pBridge);
    if (s->deliveryMode != DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
        // Copy the data out of the SSPK buffer chain and into a bridge memory area
        if (copyBufferList(s->clock->pBridge, s->is_video, pInBufList, &pOutBufList)) {
            halErrorCode = IPTV_HAL_ERROR_SUCCESS;
            s->chain = pOutBufList;
            s->pts = bPTSValid ? PTSTime90khz : IPTV_HAL_PTS_UNDEFINED;
        }
    }

    return halErrorCode;
}

iptv_hal_error IPTV_HAL_Decoder_Decrypt(
    LPVOID             pvDecoderContext,
    LPFN_DECRYPTCB     pfnDecryptCallback,
    PVOID             pDecryptContext)
{
    iptv_hal_error retval = IPTV_HAL_ERROR_SUCCESS;

    SDECODERCONTEXT* s = (SDECODERCONTEXT*)pvDecoderContext;

    if ( s->chain != NULL )
    {
        retval = pfnDecryptCallback( s->chain, s->chain /* not used bc the decrpyt-av-payload op above is null */, pDecryptContext );
        // todo error trap
    }
    return IPTV_HAL_ERROR_SUCCESS;
}

void sendChainToDecoder(const SDECODERCONTEXT * s, bool doDisplay) {
    PIPTV_HAL_BUFFER chain = s->chain;

    // Walk through the chain to see if any of the blocks in it are encrypted.
    // If they are, all blocks will need to be queued to ensure they are delivered in the
    // original order. This will be done in the bridge class, based on the flags passed to
    // the intermediatePesHandler method.
    unsigned char encryptionFlags = IPTV_HAL_NO_DECRYPT;

    while ( chain != NULL ) {
        if (chain->u32Flags & IPTV_HAL_BUFFER_FLAG_DECRYPT) {
            encryptionFlags = IPTV_HAL_CHAIN_DECRYPT;
            break;
        }
        chain = chain->pNext;
    }

    // Reset chain pointer back to the start and actually go through and call the pes handler
    chain = s->chain;
    bool isFirst = true;
    while ( chain != NULL )
    {
        unsigned char blockFlags = encryptionFlags;
        if (chain->u32Flags & IPTV_HAL_BUFFER_FLAG_DECRYPT) {
            blockFlags |= IPTV_HAL_BLOCK_DECRYPT;
        }

        // If we're freeing the chain then this might happen in the intermediatePesHandler before context comes
        // back to the HAL, so we need to move our pointers on before that happens.
        PIPTV_HAL_BUFFER decodeBlock = chain;
        chain = chain->pNext;

        if (!doDisplay) {
            blockFlags |= IPTV_HAL_FLUSH_ONLY;
            decodeBlock->u32Flags = (IPTV_HAL_BUFFER_FLAGS)(decodeBlock->u32Flags & ~IPTV_HAL_BUFFER_FLAG_ENDFRAME);
        } else {
            if (isFirst && (s->pts != IPTV_HAL_PTS_UNDEFINED)) {
                s->clock->dtLastSuppliedPts = s->pts;
            }
        }

        // NOTE: the pes stream id will be reset in the bridge.
        intermediatePesHandler(s->clock->pBridge, isFirst ? s->pts : IPTV_HAL_PTS_UNDEFINED, s->is_video ? 1 : 0, decodeBlock, blockFlags);

        isFirst = false;

        // If we are in trickmode playback then call renderData to step the decoder
        // when we have an endframe flag set.
        if ((s->iframeOnly) && (decodeBlock->u32Flags & IPTV_HAL_BUFFER_FLAG_ENDFRAME)) {
            callRenderData(s->clock->pBridge, DEPRECATED_ABR_RENDER_TYPE_STEP);
        }

    }
}

iptv_hal_error IPTV_HAL_Decoder_Decode(LPVOID pvDecoderContext)
{
    SDECODERCONTEXT* s = (SDECODERCONTEXT*)pvDecoderContext;

    // In Iframe modes we will add the buffer chains to a vector (they have been added to the bridges memory space now)
    // but we won't call back to write them to the decoders until the display time for them has passed.
    if (s->iframeOnly) {
        legacy_abr::porting::mutex::scoped_lock l(s->clock->ckMutex);
        s->clock->pendingIFrames.push_back(*s);
    } else {
        if(s->chain != NULL) {
            // Discard data if the delivery mode for the chain is not ABR_DELIVERY_MODE_DELIVERING
            sendChainToDecoder(s, s->deliveryMode == DEPRECATED_ABR_DELIVERY_MODE_DELIVERING);
        }
    }
    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_Flush(LPVOID pvDecoderContext, bool bClearPicture, bool bClearDecoderStall)
{
    // We do actually want to flush here, so we need to call back to the bridge to free any memory allocated
    // but not yet delivered for pending Iframes...
    SDECODERCONTEXT* s = (SDECODERCONTEXT*)pvDecoderContext;

    // if we have any pending Iframes we'll flush these now.
    legacy_abr::porting::mutex::scoped_lock l(s->clock->ckMutex);

    while (!s->clock->pendingIFrames.empty()) {
        sendChainToDecoder(&s->clock->pendingIFrames.front(), false);
        s->clock->pendingIFrames.pop_front();
    }

    

    return IPTV_HAL_ERROR_SUCCESS;
}

/* ------------------------------------------------------------------------------------------------------------------------- */

iptv_hal_error IPTV_HAL_Decoder_Clock_Acquire(bool bAVSync, LPVOID *ppvClockContext)
{
    static unsigned int s_uiClockInstance = 0;

    if (NULL == ppvClockContext)
        return IPTV_HAL_ERROR_INVALID_PARAMETER;

    SDecoderClockContext* pSDecoderClockContext = new SDecoderClockContext;

    if (NULL == pSDecoderClockContext)
        return IPTV_HAL_ERROR_OUT_OF_MEMORY;

    pSDecoderClockContext->uiInstance = ++s_uiClockInstance;

    pSDecoderClockContext->pBridge = getBridge();

    *ppvClockContext = pSDecoderClockContext;

    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_Clock_Init(LPVOID pvClockContext)
{
    SDecoderClockContext* pDCC = (SDecoderClockContext*) pvClockContext;

    HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_Init(context %u)\n", pDCC->uiInstance));

    pDCC->dtStart = 0;
    pDCC->dtEpoch= 0;
    pDCC->dtStoppedTime = 0;
    pDCC->dtLastDisplayPts = 0;
    pDCC->dtLastSuppliedPts = 0;
    pDCC->isClockRunning = false;
    pDCC->hasSeenValidPts = false;
    
    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_Clock_SetTime(LPVOID pvClockContext, IPTV_HAL_DECODER_TIME u64Time90khz)
{
    f_firstPartPts = u64Time90khz & 0xFFFFFFFE00000000ULL; // Save first 31 bits

    SDecoderClockContext* pDCC = (SDecoderClockContext*) pvClockContext;

    HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_SetTime(context %u) %lld\n",
        pDCC->uiInstance, u64Time90khz ));

    // Record the new start time
    pDCC->dtStart = u64Time90khz;
    pDCC->dtEpoch = 0;
    pDCC->dtStoppedTime = 0;

    pDCC->dtLastDisplayPts = 0;
    pDCC->dtLastSuppliedPts  = 0;
    pDCC->hasSeenValidPts = false;
    pDCC->isClockRunning = false;

    return IPTV_HAL_ERROR_SUCCESS;
}

void getLastDisplayPtsInternal(SDecoderClockContext* pDCC, IPTV_HAL_DECODER_TIME *pDecoderTimeResult)
{
    // Call the bridge class to get the last PTS from the decoders. Decoders only return a 33 bit
    // PTS value, so we need to check whether we need to increment the full 64 bit PTS that the 
    // SSPK expects.
    UINT64 longPts = getLastDisplayPts(pDCC->pBridge);

    // If the 33rd bit has gone from being set to not being set, the PTS received from the decoders
    // has wrapped, and so we need to increment the upper part of the PTS that we return to the SSPK, 
    // to avoid the SSPK thinking that time has gone backwards.
    bool needToIncreaseBit = BIT_33_SET(pDCC->dtLastDisplayPts) && !BIT_33_SET(longPts);
    
    if (needToIncreaseBit) {
        f_firstPartPts = f_firstPartPts + 0x200000000ULL; // need to add 1 to the 30th bit.
    }

    *pDecoderTimeResult = f_firstPartPts | longPts;

    // We can't go back in time... Which may happen if we've not started presenting data yet...
    // So we check that the PTS we get back from the decoders is within the range of PTS values
    // that have been sent since the last restart.
    if ((*pDecoderTimeResult >= pDCC->dtStart) && (*pDecoderTimeResult <= pDCC->dtLastSuppliedPts)) {
        pDCC->hasSeenValidPts = true;
    }

    // If we've not had a valid PTS we clamp the value that is sent back.
    if (!pDCC->hasSeenValidPts) {
        *pDecoderTimeResult = pDCC->dtLastDisplayPts;
    } else {
        pDCC->dtLastDisplayPts = *pDecoderTimeResult;
    }

}

iptv_hal_error IPTV_HAL_Decoder_Clock_GetTime(LPVOID pvClockContext, IPTV_HAL_DECODER_TIME *pDecoderTimeResult)
{

    if (NULL == pDecoderTimeResult)
        return IPTV_HAL_ERROR_INVALID_PARAMETER;

    SDecoderClockContext* pDCC = (SDecoderClockContext*) pvClockContext;
    const unsigned long ptsRequestIntervalMs = 100;

    *pDecoderTimeResult = pDCC->dtLastDisplayPts;

    if (HAL_CLOCK_USE_DECODER_PTS) {
        if (pDCC->isClockRunning) { // running 
            // Don't call the decoders to check what the time is too often 
            if (getTimerElapsedMS(pDCC->pBridge) >= ptsRequestIntervalMs) {
                getLastDisplayPtsInternal(pDCC, pDecoderTimeResult);
                resetTimer(pDCC->pBridge);
            }

            // Fill in with system counter based time if we have not had a valid PTS back from the 
            // decoders.
            if (!pDCC->hasSeenValidPts && !pDCC->iframeOnly) {
                *pDecoderTimeResult = getSystemTime90kHz(pDCC->pBridge)
                    - pDCC->dtEpoch
                    + pDCC->dtStart;
            }
        } else {
            // In the HAL_CLOCK_USE_DECODER_PTS case, we set the stopped time to the last supplied PTS when 
            // the clock is stopped, so we don't need to mess around with epoch and start time.
            // If we've had a IPTV_HAL_Decoder_Clock_SetTime call the dtStoppedTime value will be 0 -
            // we don't want to return 0 in this case but rather the start time, otherwise the SSPK may 
            // start the decoders immediately without delivering sufficient data.
            *pDecoderTimeResult = (pDCC->dtStoppedTime == 0) ? pDCC->dtStart : pDCC->dtStoppedTime;           
        }


    } else {
        *pDecoderTimeResult =
            (pDCC->isClockRunning ? getSystemTime90kHz(pDCC->pBridge) : pDCC->dtStoppedTime)
            - pDCC->dtEpoch
            + pDCC->dtStart;
    }

    legacy_abr::porting::mutex::scoped_lock l(pDCC->ckMutex);

    // In trick modes, we need to pace out the data at the correct rate, since the upper layers cannot.
    if (pDCC->iframeOnly && pDCC->isClockRunning) {
        IPTV_HAL_DECODER_TIME playTime = (getSystemTime90kHz(pDCC->pBridge) - pDCC->dtEpoch + pDCC->dtStart);
        IPTV_HAL_DECODER_TIME targetPTS = (playTime / HAL_DECODER_TRICK_FRAME_RATE) * HAL_DECODER_TRICK_FRAME_RATE;

        if (HAL_CLOCK_USE_DECODER_PTS) {
            if (getCurrentDeliveryMode(pDCC->pBridge) == DEPRECATED_ABR_DELIVERY_MODE_DELIVERING) {
                
                while (!pDCC->pendingIFrames.empty() && 
                       ((*pDecoderTimeResult < targetPTS) || !pDCC->hasSeenValidPts)) {
                    sendChainToDecoder(&pDCC->pendingIFrames.front(),true);
                    pDCC->pendingIFrames.pop_front();
                    // If the front now has a valid PTS, it is the start of another frame so we will check the last 
                    // displayed PTS from the decoder at this point.
                    if (pDCC->pendingIFrames.empty() ||
                        (pDCC->pendingIFrames.front().pts != IPTV_HAL_PTS_UNDEFINED)) {
                        getLastDisplayPtsInternal(pDCC, pDecoderTimeResult);
                    }
                }
            }
            // Fool the SSPK that we have displayed all the frames it wants us to...
            *pDecoderTimeResult = targetPTS;
        } else {
            while (!pDCC->pendingIFrames.empty() && 
                  ((pDCC->pendingIFrames.front().pts == IPTV_HAL_PTS_UNDEFINED) || 
                   (playTime > pDCC->pendingIFrames.front().pts))) {
                sendChainToDecoder(&pDCC->pendingIFrames.front(),true);
                pDCC->pendingIFrames.pop_front();
            }
        }

    }

#ifdef HAL_TRACE_ENABLE_CLOCK_GETTIME

    HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_GetTime(context %u) %lld\n",
        pDCC->uiInstance, *pDecoderTimeResult));

#endif // HAL_TRACE_ENABLE_CLOCK_GETTIME

    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_Clock_Start(LPVOID pvClockContext)
{
    SDecoderClockContext* pDCC = (SDecoderClockContext*) pvClockContext;

    if (pDCC->isClockRunning)
    {
        HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_Start(context %u) **ALREADY RUNNING**\n", pDCC->uiInstance));
    }
    else // clock needs to be started
    {

        HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_Start(context %u) at %lld\n",
            pDCC->uiInstance, pDCC->dtEpoch));

        pDCC->dtEpoch += getSystemTime90kHz(pDCC->pBridge) - pDCC->dtStoppedTime;

        pDCC->isClockRunning = true;

        // Signal to media streamer to start the decoder
        if (callRenderData(pDCC->pBridge, DEPRECATED_ABR_RENDER_TYPE_PLAY)) {

            if (HAL_CLOCK_USE_DECODER_PTS && 0 == pDCC->dtStoppedTime) { // First time starting the clock
                // Reset our decoder access timer so that we won't call the decoders to get the time
                // for 100 ms.
                resetTimer(pDCC->pBridge);
            }
        }

    }

    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_Clock_Stop(LPVOID pvClockContext)
{

    SDecoderClockContext* pDCC = (SDecoderClockContext*) pvClockContext;

    if (!pDCC->isClockRunning)
    {
        HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_Stop(context %u) **ALREADY STOPPED**\n", pDCC->uiInstance));
    }
    else // clock needs to be stopped
    {
        if (HAL_CLOCK_USE_DECODER_PTS) {
            // Call getLastDisplayPtsInternal to fetch the last PTS that was actually displayed.
            IPTV_HAL_DECODER_TIME stopTime;
            getLastDisplayPtsInternal(pDCC, &stopTime);
            // If the clock is not running and we are in a paused state, then return the last displayed PTS,
            // so that the SSPK knows there is still data buffered in the decoders to be played out.
            // If we have been fully stopped then we will return the stop time, so that the SSPK knows that
            // it will have to start from scratch and fill the required buffer level before the decoders can be 
            // restarted.
            DEPRECATED_ABR_DELIVERY_MODE deliveryMode = getCurrentDeliveryMode(pDCC->pBridge);
            if (deliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
                pDCC->dtStoppedTime = stopTime;
            } else {
                // Set the stopped time to the last PTS that was delivered from the SSPK.
                pDCC->dtStoppedTime = pDCC->dtLastSuppliedPts;
            }

        } else {
            pDCC->dtStoppedTime = getSystemTime90kHz(pDCC->pBridge);
        }
        pDCC->isClockRunning = false;
        HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_Stop(context %u) Stop\n", pDCC->uiInstance));
        callRenderData(pDCC->pBridge, DEPRECATED_ABR_RENDER_TYPE_STOP);
    }

    return IPTV_HAL_ERROR_SUCCESS;
}

iptv_hal_error IPTV_HAL_Decoder_Clock_Release(LPVOID pvClockContext)
{
    SDecoderClockContext* pDCC = (SDecoderClockContext*) pvClockContext;

    HAL_CLOCK_MSG(("IPTV_HAL_Decoder_Clock_Release(context %u)\n", pDCC->uiInstance));

    // Stop first?

    delete pDCC;

    return IPTV_HAL_ERROR_SUCCESS;
}


