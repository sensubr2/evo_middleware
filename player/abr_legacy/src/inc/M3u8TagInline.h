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
#ifndef M3U8TAGINLINE_H
#define M3U8TAGINLINE_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8Tag.h"

namespace legacy_abr {

namespace m3u8 {

template<typename Formatter>
bool M3u8Tag::parameterAs(typename Formatter::ResultType &result) const {
    return Formatter()(m_tagParams, result);
}

template<char separator>
bool M3u8Tag::CSVListParameter<separator>::operator()(const StringOverlay &tagParams, ResultType &result) {
    result.clear();

    const char *nextStart = tagParams.begin();

    while (nextStart != tagParams.end()) {
        // Multiple values for the same attribute will be defined in quotes and separated by a comma, 
        // so we only want to tokenize this string on 'separators outside quotes.
        const char *thisEnd = tagParams.findOutsideQuotes(separator, nextStart);

        if (thisEnd == tagParams.end()) {
            result.push_back(tagParams.substr(nextStart));
            nextStart = tagParams.end();
        } else {
            result.push_back(tagParams.substr(nextStart, thisEnd));
            nextStart = thisEnd + 1;

            if (nextStart == tagParams.end()) {
                result.push_back(tagParams.substr(nextStart, 0));
            }
        }
    }
    
    return true;
}

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
