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
#ifndef POINTERFILEPARSER_H
#define POINTERFILEPARSER_H

#include "AbrCommon.h"
#include "Primitive.h"

#include "BpfStructures.h"
#include "FileParserBase.h"
#include "HttpContentDownload_legacy.h"
#include "ParserRegister.h"
#include "StaticPolicy.h"

namespace legacy_abr {

// Forward declaration of XMLDocument
namespace porting {
    class XMLDocument;
}

// Forward declarations
class AssetDetail;
class DeliveryMode;

class IFileParserVisitor;

/**
 * Parses a pointer file, provided as a string, and exposes its values through 
 * a set of member variables.
 */
class PointerFileParser : public FileParserBase {
    friend class PointerFileParserTest;
public:

    /**
     * Create a new parser to parse the contents of the provided vector.
     * The vector is parsed on construction and does not need to be maintained
     * for the parser lifetime.
     * @param documentContents The vector to parse.
     * @param livePointGuardMs The live point drift guard to apply in milliseconds.
     */
    PointerFileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs);

    //See FileParserBase
    virtual bool parseDocument(const porting::vector<char> &doc, const porting::string &filePath, const porting::string &lastBitrate = "");

    /**
     * entry point for visitor pattern to disambiguate the type..
     * @param IFileParserVisitor will implement an specific operation to be applied on PointerFileParser
     *
     */
    void accept(IFileParserVisitor& visitor);

    /**
     * Return the parsed version number string.
     * @return The parsed version number string, or an empty string if parsing failed.
     */
    porting::string getVersionNumber() const;

    /**
     * Return the session id string from the pointer file.
     * @return The parsed session id string , or an empty string if parsing failed.
     */
    porting::string getSessionId() const;

    /**
     * Return the parsed asset type from the pointer file.
     * @return The asset type, or ABR_ASSET_TYPE_VOD if the parsing failed.
     */
    DEPRECATED_ABR_ASSET_TYPE getAssetType() const;

    /**
     * Return the parsed chunk range indicated in the pointer file.
     * @param[out] startChunk The first chunk number in the range.
     * @param[out] endChunk The last chunk number in the range.
     * @param[in] labelledBitrate This parameter is unused in Pointer files implementation.
     * @return The parsed chunk range, or 0 for each value which failed to parse.
     */
    bool getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate) const;

    /**
     * Return the parsed chunk length from the pointer file.
     * @param[in] labelledBitrate This parameter is unused in Pointer files implementation.
     * @return The parsed chunk length in milliseconds, or 2000 if the value is 
     *         less than this or parsing failed.
     */
    int getSegmentLengthMs(const porting::string& labelledBitrate) const;

    /**
     * Return the parsed review buffer depth in number of chunks.
     * @param[in] labelledBitrate This parameter is unused in Pointer files implementation.
     * @return The review buffer depth in chunks, or 0 if parsing failed.
     */
    int getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const;

    /**
     * Return an asset detail structure for querying asset details.
     * @param deliveryMode The delivery mode synchronisation point.
     * @param enableVirtualLivePoint Whether we are supporting virtual live point.
     * @return Asset detail instance.  */
    porting::auto_ptr<AssetDetail> getAssetDetail(DeliveryMode &deliveryMode, const bool enableVirtualLivePoint);

    /**
     *  @see {FileParserBase::generateURI}.
     */
    virtual ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
        porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const;

    /**
     * Return whether the parsed file contained binary pointer data.
     * @return True if the binary data attached to the pointer file.
     */
    bool binaryAttached() const;

    /**
     * Return the bitrate multiplier used to convert the bitrate values in the pointer file into bits per second
     * @return The bitrate multiplier
     */
    virtual unsigned int getBitrateMultiplier() const;

    /**
     * Return the details of the supported file extensions.
     * @return The file extensions that this parser works with.
     */
    static porting::string getExtensionDetails();

    /**
     * Returns the details of the HTTP content-types that this parser works with.
     * @return The content-type values this parser works with.
     */
    static porting::string getContentTypeDetails();
    
    /**
     * Return the subchannel structure depth field.
     * @return Subchannel structure depth field.
     */
    int getSubChannelStructure() const;
    

    /**
	* @see FileParserBase::getManifestType
	*/
    virtual MANIFEST_FILE_TYPE getManifestType();
    
    /**
     * Process any binary data that is available
     * @param[in] binaryPtrFile The filename of a (possible) associated binary pointer file
     * @param[in] contentDownloader The content downloader for this session
     * @param[out] binaryDownloadAttempted A flag indicating that an attempt was made to download a binary pointer file
     * @param[out] binaryDownloadStatus A field to return the download status associated with bpf download
     */
    porting::auto_ptr<AssetDetail> processBinaryData(const porting::string &binaryPtrFile,
                                                     ContentDownloader &contentDownloader,
                                                     bool &binaryDownloadAttempted,
                                                     DEPRECATED_ABR_DOWNLOAD_STATUS &binaryDownloadStatus);



    /**
     * Return a flag indicating whether the manifest file needs to be reloaded
     *
     * @return A flag indicating whether the manifest file needs to be reloaded
     */
    bool isReloadRequired();

    //See fileParserBase
    virtual UriPair getPlaylistUrl(const porting::string& labelledBitrate) const;
    //See fileParserBase
    virtual unsigned long getTuneDistanceFromLive() const;
    //See fileParserBase
    virtual unsigned long getMaximumClientUsage() const;
    //See fileParserBase
    virtual bool isAlgorithmicNaming() const;

    virtual bool isValid() const;

    /**
     * see FileParserBase
     */
    virtual void populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData);

    // Number of guard chunks to be used when tuning with a pointer file./
    static const int m_numGuardChunksPointerDefault;

private:

    /**
     * Tokenizes a string on spaces and populates a vector with the resulting tokens.
     * @param[in] line The string to tokenize.
     * @param[out] tokens The tokens vector to populate.
     */
    static void tokenizeString(porting::string line, porting::vector<porting::string> &tokens, const char *const token = " ");

    /**
     * Returns the token at a given offset in a token list, or an empty string if there 
     * aren't sufficient tokens.
     * @param tokens[in] The tokens to return the token from.
     * @param tokenNo[in] The index of the token to return.
     * @return The token requested, or an empty string if the token doesn't exist.
     */
    static const porting::string &getToken(const porting::vector<porting::string> &tokens, const size_t tokenNo);

    /**
     * Gets a list of all the subchannels available for the current channel.
     * @param[in] subChanCollection: A vector to store the subchannel specifics in.
     */
    void getFullSubChannelDetails(porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const;

    /**
     * Interpret and store the subchannel structure value from the pointer file.
     * On the first call the return value will be the success value of the parse.
     * On error, the function will return false and an assumed value of 0 will be
     * used.  On subsequent calls the return value will be true, and either the
     * interpreted value or the assumed value will be used.
     * @return True if the sub channel structure value was successfully read on this call.
     */
    bool parseSubChannelStructure() const;

    /**
     * Generate and return the portion of the URL that comprises the subchannel
     * structure, in accordance with the sub channel structure field read from
     * the pointer file.
     * The portion generated does not prepend a '/' for building a URL.
     * If the subchannel structure generated is not empty then the URL portion 
     * generated will already have a '/' appended to the end of URL.
     * @param chunkNumber The chunk number to generate the subchannel structure for.
     * @return The subchannel structure to insert between the channel label and filename.
     */
    porting::string generateSubChannelStructure(const unsigned long chunkNumber) const;

    /// The type of the collection used to store the lines read from the pointer file.
    typedef porting::vector<porting::string> LINE_LIST;

    /**
     * Read a line from the document.
     * @param lineEnd The start point to begin reading the line, updated to 
     *                indicate the end of the line on exit.
     * @param doc The document to read a line from.
     * @return Whether there was any content in the file to read.
     */
    static bool readLines(size_t& lineEnd, const porting::vector<char> &doc);


    /**
     * Establish our position within the manifest file
     * @see FileParserBase::reposition for parameters
     */
    virtual bool reposition(const porting::string &segmentURL,const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const;


    // the complete path to the pointer file.
    porting::string m_pointerFilePath;

    /// The lines read from the pointer file.
    LINE_LIST m_lineList;

    /// The line number that the sub channel details starts on.
    size_t m_subChannelInfoLineOffset;

    enum {
        /// The line number of the version string.
        m_versionLineNo = 0,
        /// The line number of the session id.
        m_sessionIdLineNo = 1,
        /// The line number of the asset type.
        m_chunkTypeLineNo = 2,
        /// The line number of the chunk details (range, duration, etc).
        m_chunkInfoLineNo = 3,
        /// The line number of the sub channel structure.
        m_subChannelStructureLineNo = 4
    };

    enum {
        // The token number of the chunk range on the chunk info line.
        m_chunkInfoLineSegmentRangeTokenNo = 0,
        // The token number of the chunk duration on the chunk info line.
        m_chunkInfoLineChunkDurationTokenNo = 1,
        // The token number of the review buffer depth on the chunk info line.
        m_chunkInfoLineReviewBufferDepthTokenNo = 2
    };

    /// A value to indicate that the subchannel structure hasnt yet been interpreted from the pointer file.
    enum { SUBCHANNEL_STRUCTURE_NOT_READ = -1 };

    /// The subchannel structure value.
    mutable Primitive<int, SUBCHANNEL_STRUCTURE_NOT_READ> m_subChannelStructure;

    /// true if a binary loop is attached to the bottom of the pointer file.
    Primitive<bool, false> m_binaryAttached;

    /// A vector containing the binary loop that is tagged onto the bottom of the pointer file (if present).
    porting::vector<char> m_binaryLoop;

    /// The multiplier used to convert bitrate values in the pointer file to bits-per-second
    static const unsigned int m_bitrateMultiplier;

    /// The configured burst adaptation in milliseconds.
    Primitive<short> m_ptsBurstAdaptationMs;

    /// Asset type string in the pointer file which indicates that this is a live asset.
    static const char *const m_liveStr;

    /// Vector containing the earliest version of the headend with usable indexes.
    static const Static<porting::vector<int>, ABR_STATIC_POLICY> m_goodIndexVector;

    /** The parsed binary pointer file. */
    porting::shared_ptr<binary_pointer_file::Type> m_binaryPointerFile;
    
    /** Indication of whether the pointer file was successfully parsed or not.
    Referenced in the unit test but not used otherwise... */
    mutable Primitive<bool> m_parseOk;

};

} // namespace abr

#endif
