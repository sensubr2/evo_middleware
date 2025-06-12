/*
 * Copyright (c) 2011: NDS Limited 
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
#include "Endianness.h"

#include "PointerFileParser.h"
#include "AbrCommon.h"
#include "BinaryPointerFileParser.h"
#include "ContentDownloader.h"
#include "PointerFileAssetDetail.h"
#include "FileParserVistor.h"
#include "LabelStreams.h"

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashCommon.h"
#include "DashConstants.h"
#include "DashMPD.h"
#include "PortableObjectsXML.h"


#endif

#include <stdlib.h>

namespace legacy_abr {

const int PointerFileParser::m_numGuardChunksPointerDefault = 2;
const char *const PointerFileParser::m_liveStr = "Live";

static porting::vector<int> goodIndexVectorInitializer() {
    //I know it's hideous to look at but it's the only way to get it to compile in all configurations + maximum warning level :(
    return porting::list_of<int>(5)(8)(0)(37).operator porting::vector<int>();
}
// Good indexes start from core version 5.8.0.37
const Static<porting::vector<int>, ABR_STATIC_POLICY> PointerFileParser::m_goodIndexVector(goodIndexVectorInitializer);

const unsigned int PointerFileParser::m_bitrateMultiplier = 1000;

/*
Expected format:
    Server Information
    Blank Line
    Subchannel Information
    Blank Line
    Binary Loop
*/

PointerFileParser::PointerFileParser(
        const porting::string &filePath,
        const porting::string &fileName,
        const ParserRegister::TokenType,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs) :
    FileParserBase(livePointGuardMs),
    m_pointerFilePath(filePath + fileName),
    m_subChannelInfoLineOffset(porting::string::npos),
    m_ptsBurstAdaptationMs(ptsBurstAdaptationMs) {

}



void PointerFileParser::accept(IFileParserVisitor& visitor){
    visitor.visit(*this);
}


bool PointerFileParser::parseDocument(const porting::vector<char> &doc, const porting::string &filePath, const porting::string &lastBitrate) {

    const int noOfBlankLinesToBinaryLoop = 2; // number of blank lines that must be passed before reaching the binary loop (see expected format above).
    size_t sizeOfCrLf = 2; // size of  "\r\n".
    int blankLinesPassed = 0;
    size_t lineEnd = 0;
    size_t lineStart = 0;
    if (!doc.empty()){
        while (blankLinesPassed != noOfBlankLinesToBinaryLoop && readLines(lineEnd, doc)){  // while inside the text ptr section
            porting::string sTemp;
            // make a string from doc[start] to doc[end]
            if (lineEnd - lineStart >= sizeOfCrLf) {
                sTemp.assign(&doc[lineStart], lineEnd - lineStart - sizeOfCrLf);
            }
            m_lineList.push_back(sTemp);
            if(sTemp.empty()) {
                ++blankLinesPassed;
                if(m_subChannelInfoLineOffset == porting::string::npos) {
                    m_subChannelInfoLineOffset = m_lineList.size(); // after the first blank line, the subchannel info is stored.
                }
            }
            lineStart = lineEnd;
        }
    }

    // Discard any extra empty lines following the subchannel structure
    while (readLines(lineEnd, doc) && (lineEnd == lineStart + sizeOfCrLf)) {
        lineStart = lineEnd;
    }
    
    // Was there any content in the last line we read?
    if (lineEnd > (lineStart + sizeOfCrLf)) {
        
        // Attempt to read in a value for the binary-loop-size
        porting::string sizeString;
        sizeString.assign(&doc[lineStart], lineEnd - lineStart - sizeOfCrLf);
        const size_t theSize = atoi(sizeString.c_str());
        
        // Sanity check
        if (theSize > 0) {
        
            // Read in the binary loop
            const size_t endOfBinary = lineEnd + theSize;
            m_binaryLoop.reserve(theSize);
            while(lineEnd != endOfBinary && lineEnd != doc.size()){
                m_binaryLoop.push_back(doc[lineEnd++]);
            }
            
            // Set a flag if we read in any binary data
            if (!m_binaryLoop.empty()) {
                m_binaryAttached = true;          
            }
            
            // Log a warning if we did not read in as much as expected
            if (m_binaryLoop.size() != theSize) {
                LOG_WARNING("Binary loop size mismatch(Expected " +
                          porting::lexical_cast<porting::string>(theSize) +
                          " bytes but read " +
                          porting::lexical_cast<porting::string>(m_binaryLoop.size()) +
                          " bytes)");
            }
        }
    }
    m_parseOk = parseSubChannelStructure();
    return m_parseOk;
}

bool PointerFileParser::parseSubChannelStructure() const {
    enum {
        SUB_CHANNEL_STRUCTURE_MIN = 0,
        SUB_CHANNEL_STRUCTURE_MAX = 31
    };

    bool parseOk = false;

    if (m_subChannelStructure == SUBCHANNEL_STRUCTURE_NOT_READ) {
        // We will default to zero on error.
        m_subChannelStructure = 0;
        // Check the retrieved file has enough data in it.
        if (m_lineList.size() > m_subChannelStructureLineNo) {
            porting::vector<porting::string> tokens;
            tokenizeString(m_lineList[m_subChannelStructureLineNo], tokens);
            const porting::string &subChanStructureStr = getToken(tokens, 0);
            if (!subChanStructureStr.empty()) {
                bool numeric = true;
                for (porting::string::const_iterator i = subChanStructureStr.begin(); i != subChanStructureStr.end(); ++i) {
                    numeric &= (*i >= '0') && (*i <= '9');
                }
                if (numeric) {
                    const int subChannelStructure = porting::lexical_cast<int>(subChanStructureStr);
                    if (subChannelStructure >= SUB_CHANNEL_STRUCTURE_MIN && subChannelStructure <= SUB_CHANNEL_STRUCTURE_MAX) {
                        m_subChannelStructure = subChannelStructure;
                        parseOk = true;
                    } else {
                        LOG_WARNING("Subchannel structure entry in pointer file is out of range.  Will assume 0.");
                    }

                } else {
                    LOG_WARNING("Subchannel structure entry in pointer file is non-numeric.  Will assume 0.");
                }
            } else {
                LOG_WARNING("No subchannel structure value found.  Will assume 0.");
            }
        } else {
            LOG_WARNING("Pointer file does not contain mandatory subchannel structure.  Will assume 0.");
        }
    } else {
        parseOk = true;
    }

    return parseOk;
}

int PointerFileParser::getSubChannelStructure() const {
    return m_subChannelStructure;
}

porting::string PointerFileParser::getExtensionDetails() {
    return "ptr";
}

porting::string PointerFileParser::getContentTypeDetails() {
    return "text/plain";
}

unsigned int PointerFileParser::getBitrateMultiplier() const {
    return m_bitrateMultiplier;
}

bool PointerFileParser::readLines(size_t& lineEnd, const porting::vector<char> &doc) {
    bool success = true;
    if(lineEnd == doc.size()){
        success = false;
    }else{
        enum {
            NO_CHARS,
            CARRIAGE_RETURN,
            LINE_FEED
        } endCharsFound = NO_CHARS;
        while (lineEnd < doc.size() && endCharsFound != LINE_FEED) {
            switch (doc[lineEnd]) {
                case '\r':
                    endCharsFound = CARRIAGE_RETURN;
                    break;
                case '\n':
                    endCharsFound = endCharsFound == CARRIAGE_RETURN ? LINE_FEED : NO_CHARS;
                    break;
                default:
                    endCharsFound = NO_CHARS;
                    break;
            }
            ++lineEnd;
        }

      success = lineEnd <= doc.size();
    }

    return success;
}

porting::string PointerFileParser::getVersionNumber() const {
    return getToken(m_lineList, m_versionLineNo);
}

porting::string PointerFileParser::getSessionId() const {
    return getToken(m_lineList, m_sessionIdLineNo);
}

DEPRECATED_ABR_ASSET_TYPE PointerFileParser::getAssetType() const {
    return ::_stricmp(getToken(m_lineList, m_chunkTypeLineNo).c_str(), m_liveStr) == 0 ?
        DEPRECATED_ABR_ASSET_TYPE_LIVE :
        DEPRECATED_ABR_ASSET_TYPE_VOD;
}

bool PointerFileParser::getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate) const {
    // Tokenize the chunk info line on spaces.
    porting::vector<porting::string> chunkInfoTokens;
    tokenizeString(getToken(m_lineList, m_chunkInfoLineNo), chunkInfoTokens);

    // Tokenize the chank range entry on dashes.
    porting::vector<porting::string> segmentRangeTokens;
    tokenizeString(getToken(chunkInfoTokens, m_chunkInfoLineSegmentRangeTokenNo), segmentRangeTokens, "-");

    const bool segmentRangeValid = segmentRangeTokens.size() == 2;
    if (segmentRangeValid) {
        startChunk = ::strtoul(segmentRangeTokens[0].c_str(), NULL, 16);
        endChunk = ::strtoul(segmentRangeTokens[1].c_str(), NULL, 16);
    }
    
    return segmentRangeValid;
}

int PointerFileParser::getSegmentLengthMs(const porting::string& labelledBitrate) const {
  
    using namespace legacy_abr::porting;

    // Tokenize the chunk info line on spaces.
    porting::vector<porting::string> chunkInfoTokens;
    tokenizeString(getToken(m_lineList, m_chunkInfoLineNo), chunkInfoTokens);

    // The spec says that the default chunk duration shall be 2 seconds, and
    // this is also the minimum chunk duration acceptable.
    return 
        max(
            static_cast<unsigned long>(m_defaultSegmentLengthMs),
            ::strtoul(getToken(chunkInfoTokens, m_chunkInfoLineChunkDurationTokenNo).c_str(), 0, 10));
}

int PointerFileParser::getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const {
    using namespace legacy_abr::porting;

    // Tokenize the chunk info line on spaces.
    porting::vector<porting::string> chunkInfoTokens;
    tokenizeString(getToken(m_lineList, m_chunkInfoLineNo), chunkInfoTokens);

    return 
        ::strtoul(getToken(chunkInfoTokens, m_chunkInfoLineReviewBufferDepthTokenNo).c_str(), 0, 10);
}

void PointerFileParser::getFullSubChannelDetails(porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const {

    if (m_lineList.size() > m_subChannelInfoLineOffset){
        for(
            LINE_LIST::const_iterator n = m_lineList.begin() + m_subChannelInfoLineOffset;
            n != m_lineList.end() && !n->empty();
            ++n) {

            enum {
                BITRATE_INDEX = 1,
                HORIZONTAL_RES_INDEX = 2,
                VERTICAL_RES_INDEX = 3
            };
            
            DEPRECATED_ABR_SUBCHANNEL_DETAIL theChannel;

            // tokenise the substring details.
            porting::vector<porting::string> tokens;
            tokenizeString(*n, tokens);

            // get the bitrate (2nd number)
            theChannel._bitrate = atoi(getToken(tokens, BITRATE_INDEX).c_str());
            bool channelOk = theChannel._bitrate > 0;
            
            if (channelOk) {
                // get the horizontal resolution (3rd number)
                theChannel._horizontalRes = atoi(getToken(tokens, HORIZONTAL_RES_INDEX).c_str());

                // get the vertical resolution (4th number)
                theChannel._verticalRes = atoi(getToken(tokens, VERTICAL_RES_INDEX).c_str());

                theChannel._canBeSelected = 1;

                // add the channel to fullspec...
                subChanCollection.push_back(theChannel);
            } else {
                LOG_WARNING("Discarding channel because it does not have a bitrate > 0");
            }
        }
    }
}

porting::auto_ptr<AssetDetail> PointerFileParser::getAssetDetail(DeliveryMode &deliveryMode, const bool enableVirtualLivePoint) {
    unsigned long startChunk = 0;
    unsigned long endChunk = 0;
    getSegmentRange(startChunk, endChunk, "");
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subChanCollection;
    getFullSubChannelDetails(subChanCollection);

    return
        porting::auto_ptr<AssetDetail>(
            new PointerFileAssetDetail(
                getAssetType() == DEPRECATED_ABR_ASSET_TYPE_LIVE,
                startChunk,
                endChunk,
                getSegmentLengthMs(""),
                enableVirtualLivePoint,
                getLivePointGuardMs(),
                m_ptsBurstAdaptationMs,
                deliveryMode,
                subChanCollection));
}

ByteRangeUri PointerFileParser::generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
                                    porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const {
    // Ensure we have parsed the subchannel structure field.
    m_parseOk = parseSubChannelStructure();
    porting::string bandwidth = Label::getBitrateAsStr(streamLabel);
    
    // Construct the file name 
    char buf[19];
    porting::abr_sprintf(buf, "%08X.ts", static_cast<unsigned int>(chunkNumber));

    // Start with the bandwidth
    // Append the appropriate subchannel structure to the bitrate.
    // Stick the file name on the end
    Uri relativeUri = Uri(bandwidth) / generateSubChannelStructure(chunkNumber) / porting::string(buf);

    manifestUri = m_pointerFilePath;
    return ByteRangeUri(make_pair(Uri(baseURL) / relativeUri, relativeUri));
}

porting::string PointerFileParser::generateSubChannelStructure(const unsigned long chunkNumber) const {
    porting::string subChannelStructurePath;

    if (m_subChannelStructure) {
        porting::uint32_t mask = (porting::uint32_t(1) << m_subChannelStructure) - 1;
        porting::uint32_t temp = chunkNumber;

        while (temp >>= m_subChannelStructure) {
            porting::uint32_t f = temp & mask;
            char buf[16] = { 0 };
            porting::abr_sprintf(buf, "%X/", f);
            subChannelStructurePath = porting::string(buf) + subChannelStructurePath;
        }

        if (subChannelStructurePath.empty()) {
            subChannelStructurePath = "0/";
        }
    }

    return subChannelStructurePath;
}

bool PointerFileParser::binaryAttached() const{
    return m_binaryAttached;
}

void PointerFileParser::tokenizeString(porting::string line, porting::vector<porting::string> &tokens, const char *const token) {
    const int tokenLength = strlen(token);
    // tokenise the substring details.
    while(line.find(token) != porting::string::npos){
        tokens.push_back(line.substr(0, line.find(token)));
        line = line.substr(line.find(token) + tokenLength);
    }
    tokens.push_back(line);
}

const porting::string &PointerFileParser::getToken(const porting::vector<porting::string> &tokens, const size_t tokenNo) {
    static const porting::string emptyStr;
    return
        tokens.size() > tokenNo ?
        tokens[tokenNo] : emptyStr;
}


bool PointerFileParser::isReloadRequired() {
    // Intentionally blank: PointerFile doesn't need to re-load for live assets
    return false;
}

bool PointerFileParser::reposition(const porting::string &segmentURL,const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const {
    // Intentionally blank: PointerFile doesn't need to re-position for live assets
    return false;
}


MANIFEST_FILE_TYPE PointerFileParser::getManifestType() {
    return MANIFEST_PTR;
}

porting::auto_ptr<AssetDetail> PointerFileParser::processBinaryData(const porting::string &binaryPtrFile,
                                                                    ContentDownloader &contentDownloader,
                                                                    bool &binaryDownloadAttempted,
                                                                    DEPRECATED_ABR_DOWNLOAD_STATUS &binaryDownloadStatus) {

    // Initialise the return values
    porting::auto_ptr<AssetDetail> assetDetail;
    // If the binary loop was not contained within the original .ptr file then maybe we can download it
    if (m_binaryLoop.empty()) {
        binaryDownloadAttempted = true;
        porting::string::size_type lastSlash = binaryPtrFile.find_last_of("/")+1;
        porting::string activeUri; // ignore the active uri for the stream statistics here, we're only interested in active sub channels for HLS right now
        binaryDownloadStatus = contentDownloader.readDocument(binaryPtrFile, binaryPtrFile.substr(lastSlash), "", m_binaryLoop, activeUri);
    }else {
        binaryDownloadAttempted = false;
    }
    
    // Parse any binary data we now have
    if (!m_binaryLoop.empty()) {
        
        // Get a binary pointer file parser to do the job
        BinaryPointerFileParser bpfParser(m_binaryLoop);
        assetDetail = bpfParser.getAssetDetail();
        
        // Was it successful?
        if (assetDetail.get()) {
        
            // Keep a pointer to the parsed binary data
            m_binaryPointerFile = bpfParser.getBinaryPointerFileStruct();
            
            // We no longer need the binary loop
            m_binaryLoop.clear();
            
            LOG_MILESTONE("Binary pointer file received and validated.");
        }
    } else {
        LOG_WARNING("Binary pointer file unavailable. VOD asset duration and seeking will be inaccurate!");
    }

    return assetDetail;
}


UriPair PointerFileParser::getPlaylistUrl(const porting::string& labelledBitrate) const {
    return make_pair(Uri(m_pointerFilePath), Uri());
}

unsigned long PointerFileParser::getTuneDistanceFromLive() const {
    // If we have a live point guard, use that, if not use the default.
    DurationMs guardsMs = (m_livePointGuardMs != 0) ? (int)m_livePointGuardMs : m_numGuardChunksPointerDefault * getSegmentLengthMs("");
    guardsMs += m_ptsBurstAdaptationMs;
    unsigned long guardChunks = (guardsMs / getSegmentLengthMs("")) + (guardsMs % getSegmentLengthMs("") > 0 ? 1 : 0);
    return getMaximumClientUsage() + guardChunks;

}

unsigned long PointerFileParser::getMaximumClientUsage() const {
    enum { POINTER_FILE_STANDARD_CLIENT_SEGMENT_USAGE = 4};
    return POINTER_FILE_STANDARD_CLIENT_SEGMENT_USAGE;

}

bool PointerFileParser::isAlgorithmicNaming() const {
    return true;

}

bool PointerFileParser::isValid() const {
    return m_parseOk;
}


void PointerFileParser::populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData) {

}

} // namespace legacy_abr

