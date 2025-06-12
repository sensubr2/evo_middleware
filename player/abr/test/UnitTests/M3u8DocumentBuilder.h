/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef M3U8DOCUMENTBUILDER_H
#define M3U8DOCUMENTBUILDER_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AbrCommon.h"

namespace abr {

    namespace m3u8 {
        /**
         * Helper class to make generating an M3U8 document with Unix or Windows line-endings easy
         */
        struct M3u8DocumentBuilder {
        public:

            enum LineEndingType {
                LINE_ENDING_UNIX,
                LINE_ENDING_WINDOWS
            };

            void setLineEndingType(const LineEndingType lineEndingType) {
                m_lineEndingType = lineEndingType;
            }

            operator porting::vector<char>() {
                return m_doc;
            }

            M3u8DocumentBuilder &operator()(const porting::string &s) {
                append(s);
                switch (static_cast<LineEndingType>(m_lineEndingType)) {
                case LINE_ENDING_UNIX:
                    append("\n");
                    break;
                case LINE_ENDING_WINDOWS:
                    append("\r\n");
                    break;
                }
                return *this;
            }

        private:
            void append(const porting::string &s) {
                m_doc.reserve(m_doc.size() + s.size());
                for (porting::string::const_iterator i = s.begin(); i != s.end(); ++i) {
                    m_doc.push_back(*i);
                }
            }


            Primitive<LineEndingType, LINE_ENDING_UNIX> m_lineEndingType;
            porting::vector<char> m_doc;
        };

    } // namespace m3u8
} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // M3U8DOCUMENTBUILDER_H
