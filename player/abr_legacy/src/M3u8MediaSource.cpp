/*
 * Copyright (c) 2012: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8MediaSource.h"

namespace legacy_abr {

namespace m3u8 {

static const porting::string AT("@");

/**
 * this flag is used to allow the use of byte-range or not, right now due to a need of api extension
 * we are not going to used it, so while this flag is false, we will not serialize the byte-range info
 * and will add the sequence number to the url to be persisted.
 */
static const bool useByteRangeWhilePersisting = false;

M3u8MediaSource::M3u8MediaSource(porting::shared_ptr<ByteRangeUri>& uri, 
                const unsigned long mediaSequenceNo,
                const unsigned long durationMs,
                const UtcTimeInstant utcAsEpochMs,
                porting::shared_ptr<crypt::DecryptionKey> decryptionKey):
    m_uriDetails(uri),
    m_mediaSequenceNo(mediaSequenceNo),
    m_durationMs(durationMs),
    m_utcAsEpochMs(utcAsEpochMs),
    m_decryptionKey(decryptionKey) {
}


porting::string M3u8MediaSource::toText(unsigned long seqNumber, const M3u8MediaSource* lastDone, int versionNumber,  porting::string& hostUrl) const {

    static porting::map<crypt::EncryptionMethod,porting::string> type2String = porting::map_list_of<crypt::EncryptionMethod,porting::string>
            (crypt::ENCRYPTION_METHOD_UNKNOWN,"UNKNOWN")
            (crypt::ENCRYPTION_METHOD_NONE,"NONE")
            (crypt::ENCRYPTION_METHOD_AES_128,"AES-128");

    porting::string ret;
    if (m_decryptionKey.get() && !m_decryptionKey->m_keyUri.empty() ) {
        if(NULL == lastDone || lastDone->m_decryptionKey->m_initializationVector!=m_decryptionKey->m_initializationVector) {
            porting::string relative_uri = m_decryptionKey->m_keyUri.getFileName();
            porting::string hex_vector = m_decryptionKey->m_initializationVector.toString();
             porting::string dcm = type2String[m_decryptionKey->m_encryptionMethod];
            if (m_decryptionKey->m_encryptionMethod != crypt::ENCRYPTION_METHOD_NONE ) {
                ret += porting::string("#EXT-X-KEY:METHOD=") + dcm;
                ret += porting::string(",URI=\"") + relative_uri +
                        "\",IV=" +  hex_vector + "\n";
            }
        }
    }

    if( m_utcAsEpochMs != DEPRECATED_UTC_INSTANT_INDEFINITE && NULL != lastDone &&
            lastDone->m_utcAsEpochMs  != m_utcAsEpochMs &&
            lastDone->m_utcAsEpochMs + m_durationMs != m_utcAsEpochMs ) {
        ret += porting::string("#EXT-X-PROGRAM-DATE-TIME:") + m_utcAsEpochMs.toString() + "\n";
    }

    if (isRemoteInfo()) {
        if (m_mediaSequenceNo <=seqNumber ) {
            ret += porting::string("#EXTINF:") +durationMsToPlaylistDuration(m_remoteInfo.m_durationMs,versionNumber) + ",\n";
            if (m_uriDetails->hasByteRange() && useByteRangeWhilePersisting) {
                ret += porting::string("#EXT-X-BYTERANGE:") +
                        porting::lexical_cast<porting::string>(m_remoteInfo.m_byteRange.getLength());
                if (NULL != lastDone) {
                    if(lastDone->isRemoteInfo()) {
                        if (lastDone->m_remoteInfo.m_byteRange.getLength() + lastDone->m_remoteInfo.m_byteRange.getOffset() != m_remoteInfo.m_byteRange.getOffset()){
                            ret += AT + porting::lexical_cast<porting::string>(m_remoteInfo.m_byteRange.getOffset());
                        }
                    } else {
                        if (lastDone->m_uriDetails->getLength() + lastDone->m_uriDetails->getOffset() != m_remoteInfo.m_byteRange.getOffset()){
                            ret += AT + porting::lexical_cast<porting::string>(m_remoteInfo.m_byteRange.getOffset());
                        }
                    }
                } else {
                    ret += AT + porting::lexical_cast<porting::string>(m_remoteInfo.m_byteRange.getOffset());
                }
                ret += porting::string( "\n");
            }
            if (hostUrl.empty()) {
                hostUrl = *m_remoteInfo.m_uri;
            }
            ret += hostUrl;
        } else {
            ret += porting::string("#EXT-X-REMOTE:DURATION=") + durationMsToPlaylistDuration(m_remoteInfo.m_durationMs,versionNumber) +
               ",URI=\"" +  porting::string(*m_remoteInfo.m_uri) + "\"";
             if (m_remoteInfo.m_byteRange.isValid()) {
                 ret += porting::string(",BYTERANGE=\"") +
                        porting::lexical_cast<porting::string>(m_remoteInfo.m_byteRange.getLength());
                 ret += AT + porting::lexical_cast<porting::string>(m_remoteInfo.m_byteRange.getOffset());
                 ret+= porting::string("\"");
             }
        }
    } else {
        if (m_mediaSequenceNo <= seqNumber ) {
            ret += porting::string("#EXTINF:") + durationMsToPlaylistDuration(m_durationMs,versionNumber) + ",\n";
            if (m_uriDetails->hasByteRange() && useByteRangeWhilePersisting ) {
                ret += porting::string("#EXT-X-BYTERANGE:") +
                       porting::lexical_cast<porting::string>(m_uriDetails->getLength());
                if (NULL != lastDone) {
                    if (lastDone->m_uriDetails->getLength() + lastDone->m_uriDetails->getOffset() != m_uriDetails->getOffset()){
                        ret += AT + porting::lexical_cast<porting::string>(m_uriDetails->getOffset());
                    }
                } else {
                    ret += AT + porting::lexical_cast<porting::string>(m_uriDetails->getOffset());
                }
                ret += porting::string( "\n");
            }
            if (hostUrl.empty()) {
                hostUrl = m_uriDetails->getRelativeUri();
            }
            ret += hostUrl;
        } else {
            ret += porting::string("#EXT-X-REMOTE:DURATION=") + durationMsToPlaylistDuration(m_durationMs,versionNumber) +
               ",URI=\"" + static_cast<const porting::string&>(m_uriDetails->getRelativeUri()) + "\"";
            if (m_uriDetails->hasByteRange() ) {
                ret += porting::string(",BYTERANGE=\"") +
                       porting::lexical_cast<porting::string>(m_uriDetails->getLength());
                ret += AT + porting::lexical_cast<porting::string>(m_uriDetails->getOffset());
                ret+= porting::string("\"");
            }
        }
    }

    return ret;
 }


bool M3u8MediaSource::isRemoteInfo() const {
    return m_remoteInfo.m_uri.get() && m_remoteInfo.m_durationMs>0;
}


porting::string M3u8MediaSource::getAdjustedRelativeUrl() const {
    Uri uri;
    bool hasByteRange = false;
    if (isRemoteInfo()) {
        uri =  *m_remoteInfo.m_uri;
        hasByteRange = m_remoteInfo.m_byteRange.isValid();
    } else {
        uri = m_uriDetails->getRelativeUri();
        hasByteRange = m_uriDetails->hasByteRange();
    }
    porting::string ret = uri;
    if (hasByteRange) {
        porting::string name =  uri.getFileName();
        ret = uri.removeFilename();
        ret = ret + "_" + porting::lexical_cast<porting::string>(m_mediaSequenceNo)+ "_" + name;
    }
    return ret;
}


porting::string M3u8MediaSource::durationMsToPlaylistDuration(DurationMs value, int version) const {
    static const int MS_IN_SECONDS = 1000 ;

    porting::string ret;
    if (version < 3) {
        ret = porting::lexical_cast<porting::string>(value/MS_IN_SECONDS);
    }  else {
        char buffer[256];
        porting::abr_sprintf(buffer, "%.2f", float(value)/MS_IN_SECONDS);
        ret = porting::string(buffer);
    }
    return ret;
}


} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
