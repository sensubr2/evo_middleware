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
#ifndef DOWNLOADM3U8FILEPARSER_H
#define DOWNLOADM3U8FILEPARSER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT


#include "M3u8FileParser.h"
namespace legacy_abr {

namespace m3u8 {


class DownloadM3u8FileParser: public M3u8FileParser, public Allocatable {

public:
      static porting::string MAIN_MANIFEST;

    /**
     * Constructor
     * @param fileLocation The URL of the file to load.
     * @param fileName The name of the file being loaded.
     * @param documentContents the contents of the m3u or m3u8 document to be parsed.
     * @param manifestFileType The type of the document to be parsed (m3u or m3u8).
     * @param livePointGuardMs The live point guard to use.
     */
    DownloadM3u8FileParser(
        const porting::string &fileLocation,
        const porting::string &fileName,
        const ParserRegister::TokenType manifestFileType,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs);

    /**
     * @brief getM3u8ContentLoader
     * @param doc
     * @param fileLocation
     * @return DownloadM3u8ContentLoader
     */
    porting::auto_ptr<M3u8ContentLoader> getM3u8ContentLoader(const porting::vector<char> &doc, porting::shared_ptr<ByteRangeUri> fileDetails);

    /**
     * @brief toTextFile return a text representation (m3u8 text file) of its internal structure
     * @param processFunctor functor to be called with the text rep and the path it cames from
     * @param streamLabel label of the representation to be serialized, if none all representations will be procesed, if present , only this will be.
     *        if MAIN_MANIFEST, only the main manifest will be processed.
     * @param chunkNumber current seqNumber, up to it the segments are local, after it the segment are in the server
     */
    void toTextFile (ProcessTextRepr& processFunctor, porting::string& streamLabel, unsigned long chunkNumber = 0) const;


    /**
     *  @see {FileParserBase::generateURI}.
     */
    ByteRangeUri generateURI(const porting::string &baseURL, const porting::string &streamLabel, const unsigned long chunkNumber,
        porting::shared_ptr<crypt::DecryptionKey> &decryptionKey, porting::string &manifestUri) const;


    /**
     * @brief getLastDownloadedSegment
     * @param labelledBitrate
     * @return the last segment Downloaded in the previous Download session for this asset
     */
    int getLastDownloadedSegment(const porting::string& labelledBitrate) const ;


};



} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
