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

#include "M3u8ParserErrorHandler.h"

#include "AbrCommon.h"
#include "TextParser.h"

namespace abr {

namespace m3u8 {

M3u8ParserErrorHandler::M3u8ParserErrorHandler(porting::shared_ptr<ByteRangeUri>& fileDetails) : m_fileDetails(fileDetails), m_document(0), m_lineNo (0) {
}

void M3u8ParserErrorHandler::logM3u8Message(const porting::string &msg) {
    LOG_WARNING("(" + static_cast<const porting::string &>(m_fileDetails->getAbsoluteUri()) + ":" + porting::lexical_cast<porting::string>(m_lineNo) + ") " + msg);
    m_messageOccurred = true;
    dumpDocumentDiagnostics();
}

void M3u8ParserErrorHandler::logM3u8Warning(const porting::string &msg) {
    LOG_WARNING("(" + static_cast<const porting::string &>(m_fileDetails->getAbsoluteUri()) + ":" + porting::lexical_cast<porting::string>(m_lineNo) + ") " + msg);
    m_warningOccurred = true;
    dumpDocumentDiagnostics();
}

void M3u8ParserErrorHandler::logM3u8Error(const porting::string &msg) {
    LOG_ERROR("(" + static_cast<const porting::string &>(m_fileDetails->getAbsoluteUri()) + ":" + porting::lexical_cast<porting::string>(m_lineNo) + ") " + msg);
    m_errorOccurred = true;
    dumpDocumentDiagnostics();
}

void M3u8ParserErrorHandler::logM3u8ProdError(const porting::string &msg) {
    LOG_PROD_ERROR("(" + static_cast<const porting::string &>(m_fileDetails->getAbsoluteUri()) + ":" + porting::lexical_cast<porting::string>(m_lineNo) + ") " + msg);
    m_errorOccurred = true;
    dumpDocumentDiagnostics();
}

void M3u8ParserErrorHandler::dumpDocumentDiagnostics() const {
#ifdef ABR_ENABLE_LOGGING
    enum {
        // The maximum number of lines before the offending line to log.
        LINES_BEFORE = 3,
        // The maximum number of lines after the offending line to log.
        LINES_AFTER = 3,
        // The maximum number of characters to log from a line of an M3u8 file.
        LOG_LINE_LIMIT_CHARS = 256 };

    if (m_document) {
        LOG_LOW("Message relates to this point of the document:");
        const int startLine = porting::max<int>(0, m_lineNo - LINES_BEFORE);
        const int endLine = m_lineNo + LINES_AFTER;

        TextParser tp(*m_document);

        bool leadInShown = false;
        while (!tp.eof() && tp.getLineNo() < endLine) {

            StringOverlay s = tp.readline();
            if (tp.getLineNo() >= startLine) {
                if (!leadInShown) {
                    leadInShown = true;

                    if (tp.getLineNo() != 1) {
                        LOG_LOW("(" + static_cast<const porting::string&>(m_fileDetails->getUri().absoluteUri) + ") ....");
                    }
                }

                porting::string s2;

                if (s.size() > LOG_LINE_LIMIT_CHARS) {
                    s2 = s.substr(s.begin(), s.begin() + LOG_LINE_LIMIT_CHARS).str();
                    s2 += " [long line truncated]";
                } else {
                    s2 = s.str();
                }

                // Sanitise any log lines so that we don't log control characters.
                for (size_t count = 0; count < s2.size(); ++count) {
                    if (static_cast<char>(s2[count]) < ' ') {
                        s2[count] = '?';
                    }
                }

                LOG_LOW("(" + static_cast<const porting::string&>(m_fileDetails->getAbsoluteUri()) + ":" + porting::lexical_cast<porting::string>(tp.getLineNo()) + ") " + s2);
            }
        }

        if (leadInShown) {
            if (!tp.eof()) {
                LOG_LOW("(" + static_cast<const porting::string&>(m_fileDetails->getAbsoluteUri()) + ") ....");
            }
        }
    }
#endif
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

