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
#include "StringOverlay.h"

#include <ctype.h>

namespace abr {

StringOverlay::StringOverlay() : m_str(0) {
}

StringOverlay::StringOverlay(const char *overlayStart, const size_t overlayLength) 
: m_str(overlayStart)
, m_length(m_str != NULL ? overlayLength : 0) {
}

StringOverlay::const_iterator StringOverlay::begin() const {
    return m_str;
}

StringOverlay::const_iterator StringOverlay::end() const {
    return m_str + m_length;
}

bool StringOverlay::empty() const {
    return m_length == 0;
}

StringOverlay::const_iterator StringOverlay::find(const char c, const_iterator start) const {
    if (start == 0) {
        start = begin();
    }

    while (start != end() && *start != c) {
        ++start;
    }

    return start;
}

StringOverlay::const_iterator StringOverlay::find(const char* targetStr, const_iterator start) const {
    const_iterator foundPos = start;
    if(targetStr == NULL) {
        foundPos = end();
    } else {
        if (start == 0) {
            foundPos = begin();
        }

        bool match = false;
        const char* strMatched = targetStr;
        const_iterator currentStart = foundPos;
        // loop through string
        // when we get a match on the target substring, move to next character, remembering where we started from
        while (foundPos != end()) {
            const bool charMatch = (*foundPos == *strMatched);
            ++foundPos;
            if(charMatch) {
                ++strMatched;
                if(*strMatched == 0) {
                    // end of string
                    match = true;
                    break;
                }
            } else {
                currentStart = foundPos;
                strMatched = targetStr;
            }
        }
        if(match) {
            foundPos = currentStart;
        }
    }

    return foundPos;
}

StringOverlay::const_iterator StringOverlay::findOutsideQuotes(const char c, const_iterator start) const {
    if (start == 0) {
        start = begin();
    }

    bool insideString = false;
    while (start != end() && (*start != c || insideString)) {
        if(*start == '\"'){
            insideString = !insideString;
        }
        ++start;
    }

    return start;
}

StringOverlay StringOverlay::substr(const_iterator start, const_iterator finish) const {
    if (start == 0) {
        start = begin();
    }

    if (finish == 0) {
        finish = this->end();
    }

    return StringOverlay(start, finish - start);
}

porting::string StringOverlay::str() const {
    porting::string s;
    if(NULL == m_str) {
        // will return an empty string
    }
    else if ((*m_str + m_length) == 0) {
        s = porting::string(m_str);
    } else {
        s.reserve(m_length);
        for (size_t count = 0; count < m_length; ++count) {
            s += m_str[count];
        }
    }

    return s;
}

size_t StringOverlay::size() const {
    return m_length;
}

const char &StringOverlay::operator[](size_t idx) const {
    // @todo it should raise an exception if m_str == NULL but we don't use exceptions
    return *(m_str + idx);
}

void StringOverlay::clear() {
    m_str = 0;
    m_length = 0;
}

bool StringOverlay::asInt(int &value) const {
    bool isSigned = false;
    const int base = 10;
    bool parseOk = m_length > 0;

    int v = 0;
    for (size_t ctr = 0; ctr < m_length; ++ctr) {
        char c = *(m_str + ctr);

        if (c >= '0' && c <= '9') {
            v = v * base + (c - '0');
        } else if (ctr == 0 && c == '-') {
            isSigned = true;
        } else {
            parseOk = false;
        }
    }

    if (isSigned) {
        v *= -1;
    }

    if (parseOk) {
        value = v;
    }

    return parseOk;
}

unsigned int StringOverlay::numDigits() const {
    if(NULL == m_str) {
        return 0;
    }

    unsigned int count = 0;
    bool valid = true;
    for (unsigned int ctr = 0; (ctr < m_length) && valid; ++ctr) {
        char c = *(m_str + ctr);

        if (c >= '0' && c <= '9') {
            count++;
        } else {
            valid = false;
        }
    }

    return count;
}


void StringOverlay::concatenateAndStore(const StringOverlay &l, const StringOverlay &r, porting::string &output) {
    output.resize(l.size() + r.size());

    size_t currIdx = 0;
    
    for (StringOverlay::const_iterator i = l.begin(); i != l.end(); ++i) {
        output[currIdx++] = *i;
    }

    for (StringOverlay::const_iterator i = r.begin(); i != r.end(); ++i) {
        output[currIdx++] = *i;
    }
}

void StringOverlay::trim() {
    if(NULL == m_str) {
        return;
    }

    // Left trim
    while (isspace(*reinterpret_cast<const unsigned char *>(m_str)) && m_length > 0) {
        ++m_str;
        --m_length;
    }
    
    // Right trim
    while (isspace(*reinterpret_cast<const unsigned char *>(m_str + m_length - 1)) && m_length > 0) {
        --m_length;
    }
}

bool StringOverlay::dequote(const char quotationChar) {
    if(NULL == m_str) {
        return false;
    }

    bool dequoted = false;

    if (m_length > 2 /** At least require a beginning and end quote */) {
        if (m_str[0] == quotationChar && m_str[m_length - 1] == quotationChar) {
            ++m_str;
            m_length -= 2;
            dequoted = true;
        }
    }

    return dequoted;
}

void StringOverlay::remove_suffix(size_t length)
{
    if( m_length >= length ) {
        m_length -= length;
    } else {
        m_length = 0;
    }
}

void StringOverlay::remove_prefix(size_t length)
{
    if( length > m_length ) {
        length = m_length;
    }
    while( length > 0 ) {
        ++m_str;
        --m_length;
        --length;
    }
}

bool operator==(const StringOverlay &l, const StringOverlay &r) {
    bool same = l.size() == r.size();

    for (size_t count = 0; same && count < l.size(); ++count) {
        same = l[count] == r[count];
    }
    
    return same;
}

bool operator!=(const StringOverlay &l, const StringOverlay &r) {
    return !(l == r);
}

bool operator==(const StringOverlay &l, const char *const r) {
    return (l == StringOverlay(r, strlen(r)));
}

bool operator!=(const StringOverlay &l, const char *const r) {
    return !(l == r);
}

bool operator==(const StringOverlay &l, const porting::string &r) {
    return (l == StringOverlay(r.c_str(), r.size()));
}

bool operator!=(const StringOverlay &l, const porting::string &r) {
    return !(l == r);
}

bool operator<(const StringOverlay &l, const StringOverlay &r) {
    enum {
        SAME,
        LESS,
        GREATER
    } result = SAME;

    for (size_t count = 0; result == SAME && count < l.size() && count < r.size(); ++count) {
        int diff = r[count] - l[count];

        if (diff < 0) {
            result = LESS;
        } else if (diff > 0) {
            result = GREATER;
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    }

    if (result == SAME && l.size() < r.size()) {
        result = LESS;
    }

    return result == LESS;
}

} // namespace abr // LCOV_EXCL_LINE
