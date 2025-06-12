/*
 * Copyright (c) 2013: NDS Limited 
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
#ifndef DASHFILEPARSER_H
#define DASHFILEPARSER_H

#include "AbrCommon.h"
#include "DashAdaptationSetID.h"
#include "DashAdaptationSetID.h"
#include "FileParserBase.h"
#include "ParserRegister.h"
#include "Primitive.h"

namespace legacy_abr {

// Forward declarations
class AssetDetail;
class DeliveryMode;
class IFileParserVisitor;

namespace dash {

// Forward declarations
class DashSegmentInfo;
class DashMPD;

/**
 * Base class of parsers for pointer files and DASH files
 */
class DashFileParser : public FileParserBase {
public:

    /**
     * @brief The ReloadContext struct
     * Context for the execution of isReloadRequired
     */
    struct ReloadContext {
        /**
         * @brief currentTime  The current time in ms
         */
        const AbsoluteTimeValue& currentTime;
        /**
         * @brief lastReadTime The time the manifest file was last read
         */
        const AbsoluteTimeValue& lastReadTime;
    };

    /**
     * Constructor
     * @param fileLocation The URL of the file to load.
     * @param fileName The name of the file being loaded.
     * @param documentContents the contents of the m3u or m3u8 document to be parsed.
     * @param manifestFileType The type of the document to be parsed (m3u or m3u8).
     * @param contentDownloader The content downloader to use for content retrieval.
     * @param livePointGuardMs The live point guard to use.
     */
    DashFileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType manifestFileType,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs);

    //See FileParserBase
    virtual bool parseDocument(const porting::vector<char> &doc, const porting::string &filePath, const porting::string &lastBitrate = "");

    /**
     * entry point for visitor pattern to disambiguate the type..
     * @param IFileParserVisitor will implement an specific operation to be applied on DashFileParser
     *
     */
    void accept(IFileParserVisitor& visitor);

    /**
     * Return the parsed asset type from the MPD file.
     * @return The asset type
     */
    virtual DEPRECATED_ABR_ASSET_TYPE getAssetType() const;

    /**
     * Return the parsed chunk range indicated in the MPD file.
     * @param startChunk The start chunk number
     * @param endChunk The end chunk number
     * @param labelledBitrate This parameter is unused in Dash
     * @return a validity flag
     */
    virtual bool getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate) const;

    /**
     * @return the segment content-type for this session
     */
    virtual SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() const;

    /**
     * Work out and return the average chunk length in ms
     * @param labelledBitrate This parameter is unused in Dash
     * @return The average chunk length in ms
     */
    virtual int getSegmentLengthMs(const porting::string& labelledBitrate) const;

    /**
     * Return the review buffer depth in number of chunks.
     * @param labelledBitrate This parameter is unused in Dash
     * @return The review buffer depth in chunks
     */
    virtual int getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const;

    /**
     * Return an asset detail structure for querying asset details.
     * @param deliveryMode Specifies the delivery mode
     * @param enableVirtualLivePoint flag to indicate if enabling virtual live point
     * @return Asset detail instance.
     */
    virtual porting::auto_ptr<AssetDetail> getAssetDetail(DeliveryMode &deliveryMode, const bool enableVirtualLivePoint);

    /**
     *  @see {FileParserBase::generateURI}.
     */
    virtual ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
        porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const;

    /**
     * Generate a URI for an Initialization segment given some details
     * @param baseURL The base url for the URI to be generated
     * @param bandwidth The required bandwidth of the asset
     * @param chunkNumber The chunk number as recognised by the BufferReceiver
     * @return The Dash Initialization segment URI
     */
    virtual porting::string generateInitURI(const porting::string &baseURL,
                                            const porting::string &bandwidth,
                                            const unsigned long chunkNumber) const;

    /**
     * @see {FileParserBase::generateDashMPD} for parameters
     */
    virtual porting::auto_ptr<porting::XMLDocument> generateDashMPD(const porting::string &baseURL) const;

    /**
     * Test the validity of the file
     * @return a flag indicating validity
     */
    virtual bool isValid() const;

    /**
     * Return a flag indicating whether the manifest file needs to be reloaded
     * @param currentTime The current time in ms
     * @param lastReadTime The time the manifest file was last read
     * @return A flag indicating whether the manifest file needs to be reloaded
     */

     bool isReloadRequired(const ReloadContext& context);
    
    /**
     * Establish our position within the manifest file
     * @see FileParserBase::reposition for parameters
     */
    virtual bool reposition(const porting::string &lastSegmentURL,const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const;

    /**
     * @see {FileParserBase::getBitrateMultiplier}.
     */
    virtual unsigned int getBitrateMultiplier() const;

    /**
     * Return details of the file extensions that this parser supports.
     * @return A list of file extensions this parser supports.
     */
    static porting::string getExtensionDetails();

    /**
     * Returns the HTTP content-types that this parser supports.
     * @return A map indexed by the content-types supported by this parser.
     */
    static porting::string getContentTypeDetails();

    /**
     * @see FileParserBase::getManifestType
     */
    virtual MANIFEST_FILE_TYPE getManifestType();
    //See fileParserBase
    virtual UriPair getPlaylistUrl(const porting::string& labelledBitrate) const;
    //See fileParserBase
    virtual unsigned long getTuneDistanceFromLive() const;
    //See fileParserBase
    virtual unsigned long getMaximumClientUsage() const;
    //See fileParserBase
    virtual bool isAlgorithmicNaming() const;

    /**
     * see FileParserBase
     */
    virtual void populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData);

private:
    /// Manifest address
    porting::string m_manifestUri;
   
    /// The configured burst adaptation in milliseconds.
    const short m_ptsBurstAdaptationMs;

    /// An internal representation of the MPD
    porting::shared_ptr<DashMPD> m_dashMPD;
    
    // The ID of the AdaptationSet this relates to
    DashAdaptationSetID m_adaptationSetID;
};

} // namespace dash

} // namespace abr

#endif
