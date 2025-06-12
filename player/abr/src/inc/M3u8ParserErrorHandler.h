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
#ifndef M3U8PARSERERRORHANDLER_H
#define M3U8PARSERERRORHANDLER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AbrCommon.h"
#include "Primitive.h"
#include "StringOverlay.h"
#include "ByteRangeUri.h"

namespace abr {

namespace m3u8 {

/**
 * Log errors and warnings following the parsing of an M3u or M3u8 file.
 */
struct M3u8ParserErrorHandler : private porting::noncopyable {
    /**
     * Create a new error handler for the given file.
     * @param fileDetails The URI of the file being parsed.
     */
    explicit M3u8ParserErrorHandler(porting::shared_ptr<ByteRangeUri>& fileDetails);

    /**
     * Log a message of something that was unexpected during parsing.
     * Messages note things that are unexpected or of interest, but not
     * technically a violation of the M3u8 specification.
     * For instance, an #EXT-X-* tag without enabling tag extensions by 
     * defining #EXTM3U is probably of interest, but not actually an error
     * since the specification indicates that tags found but not listed in the 
     * current protocol version should be ignored.
     * @param msg The message to log.
     */
    void logM3u8Message(const porting::string &msg);

    /**
     * Log a warning of something that was unexpected during parsing.
     * Warnings are raised when a violation of the M3u8 standard occurs, but
     * the asset could still be played.
     * To enforce strict M3u8 parsing, the client should not attempt to play
     * any M3u8 manifest that raises warnings.
     * @param msg The message to log.
     */
    void logM3u8Warning(const porting::string &msg);

    /**
     * Log an error that has occurred during m3u8 parsing.
     * Errors occur when an important violation of the M3u8 standard occurs 
     * which also stops probable correct playback of an asset.  For instance,
     * duplicate or missing EXTINF tags would cause an error to be raised.
     * @param msg The message to log.
     */
    void logM3u8Error(const porting::string &msg);

    /**
     * Log an error in production error level that has occurred during m3u8 parsing.
     * Errors occur when an important violation of the M3u8 standard occurs
     * which also stops probable correct playback of an asset.  For instance,
     * duplicate or missing EXTINF tags would cause an error to be raised.
     * @param msg The message to log.
     */
    void logM3u8ProdError(const porting::string &msg);

    /**
     * Dump diagnostic information from the document to the logger at low level.
     * Some log lines immediately before and after the error will be shown.
     * The error is assumed to have occurred at the current line number.
     */
    void dumpDocumentDiagnostics() const;

    /// A flag to indicate an unrecoverable error occurred during parsing.
    Primitive<bool> m_errorOccurred;

    /// A flag to indicate a warning was raised during parsing.
    Primitive<bool> m_warningOccurred;

    /// A flag to indicate a message was raised during parsing.
    Primitive<bool> m_messageOccurred;

    /// Specific status to be used in the protocol level
    Primitive<ABR_STATUS, ABR_STATUS_NOT_A_PROBLEM> m_errorStatus;

    /// The current file being parsed.
    const porting::shared_ptr<ByteRangeUri> m_fileDetails;

    /// The current document being parsed.
    const porting::vector<char> *m_document;

    /// The current line being interpreted.
    int m_lineNo;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
