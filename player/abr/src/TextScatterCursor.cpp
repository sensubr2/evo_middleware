/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "TextScatterCursor.h"

namespace abr {


    ScatterCursor TextScatterCursor::getLine(ScatterCursor& cursor) {
        ScatterCursor endFinder(cursor);
        bool foundEndOfLine = false;
        bool foundNextLine = false;
        // length of the current line
        int lineLength = 0;
        // position the next line starts at
        int nextLineStart = 0;
        ScatterListEntry entry = endFinder.getContiguousBlock();
        while(entry.m_basePointer != NULL && entry.m_length != 0) {
            for(uint64_t pos = 0; !foundNextLine && pos < entry.m_length; ++pos) {
                if(entry.m_basePointer[pos] == '\r') {
                    // marks the end of the current line, but need a '\n' to stop the loop
                    // results in '\r' characters being removed from the string
                    foundEndOfLine = true;
                } else if (entry.m_basePointer[pos] == '\n') {
                    // marks the end of the current line, can stop the loop
                    foundEndOfLine = true;
                    foundNextLine = true;
                } else {
                }
                if(!foundEndOfLine) {
                    ++lineLength;
                }
                ++nextLineStart;
            }
            if(foundNextLine) {
                break;
            }
            endFinder.move(entry.m_length);
            entry = endFinder.getContiguousBlock();
        }

        ScatterCursor line(cursor, lineLength);
        cursor.move(nextLineStart);
        return line;
    }
    
    bool StringScatterCursor::beginsWith(const porting::string& str) const {
        bool match = true;
        ScatterCursor cursor(m_sc);
        size_t matchedChars = 0;
        while(match && matchedChars < str.size()) {
            ScatterListEntry entry = cursor.getContiguousBlock(str.size());
            if(entry.m_length == 0 || entry.m_basePointer == NULL) {
                match = false;
                break;
            }

            for(size_t i = 0; i < entry.m_length; ++i) {
                if(static_cast<char>(entry.m_basePointer[i]) != str[matchedChars + i]) {
                    match = false;
                    break;
                }
            }
            matchedChars += static_cast<size_t>(entry.m_length);
            if(!match) {
                cursor.move(entry.m_length);
            }
        }

        return match;
    }
    bool StringScatterCursor::beginsWith(const char ch) const {
        ScatterCursor cursor(m_sc);
        const char c = static_cast<char>(cursor.get8());
        return (c == ch);
    }

    int64_t StringScatterCursor::find(const porting::string& str) const {
        bool match = false;
        uint64_t offset = 0;
        size_t matchChars = 0;
        if(!str.empty()) {
            char targetChar = str[matchChars];
            const char firstChar = targetChar;
            ScatterCursor cursor(m_sc);
            while(!match) {
                ScatterListEntry entry = cursor.getContiguousBlock();
                if(entry.m_length == 0 || entry.m_basePointer == NULL) {
                    break;
                }

                for(size_t i = 0; i < entry.m_length; ++i, ++offset) {
                    if(static_cast<char>(entry.m_basePointer[i]) == targetChar) {
                        const size_t nextChar = matchChars + 1;
                        if(nextChar == str.size()) {
                            match = true;
                            break;
                        }
                        targetChar = str[nextChar];
                        matchChars = nextChar;
                    } else {
                        targetChar = firstChar;
                        matchChars = 0;
                    }
                }
                if(offset == size()) {
                    break;
                }

                if(!match) {
                    cursor.move(entry.m_length);
                }
            }
        }
        return match ? static_cast<int64_t>(offset - matchChars) : -1;
    }

    int64_t StringScatterCursor::find(const char ch) const {
        bool match = false;
        int64_t offset = 0;
        ScatterCursor cursor(m_sc);
        while(!match) {
            ScatterListEntry entry = cursor.getContiguousBlock();
            if(entry.m_length == 0 || entry.m_basePointer == NULL) {
                break;
            }
            for(size_t i = 0; i < entry.m_length; ++i, ++offset) {
                if(static_cast<char>(entry.m_basePointer[i]) == ch) {
                    match = true;
                    break;
                }
            }
            if(static_cast<uint64_t>(offset) == size()) {
                break;
            }
            if(!match) {
                cursor.move(entry.m_length);
            }
        }
        return match ? offset : -1;
    }

    char StringScatterCursor::operator[](int64_t offset) const {
        ScatterCursor cursor(m_sc);
        cursor.move(offset);
        if(cursor.getRemainingBytes() > 0) {
            return static_cast<char>(cursor.get8());
        } else {
            return 0;
        }
    }
    
    StringScatterCursor StringScatterCursor::substring(int64_t offset, uint64_t length) const {
        ScatterCursor cursor(m_sc);
        cursor.move(offset);
        return StringScatterCursor(cursor, length);
    }
    StringScatterCursor StringScatterCursor::substring(int64_t offset) const {
        ScatterCursor cursor(m_sc);
        cursor.move(offset);
        return StringScatterCursor(cursor);
    }
    
    StringScatterCursor StringScatterCursor::trim() const {
        int trimStart = 0;
        int trimEnd = 0;
        int offset = 0;
        bool foundStart = false;
        ScatterCursor sc(m_sc);
        ScatterListEntry entry = sc.getContiguousBlock();
        while(entry.m_basePointer != NULL && entry.m_length != 0) {
            for(uint64_t pos = 0; pos < entry.m_length; ++pos, ++offset) {
                switch(entry.m_basePointer[pos])
                {
                case ' ':
                case '\t':
                    if(!foundStart) {
                        ++trimStart;
                    }
                    break;
                default:
                    foundStart = true;
                    trimEnd = offset+1;
                    break;
                }
            }
            sc.move(entry.m_length);
            entry = sc.getContiguousBlock();
        }
        if(trimStart > 0 || trimEnd < offset) {
            return substring(trimStart, trimEnd - trimStart);
        } else {
            return *this;
        }
    }
        
    bool StringScatterCursor::asInt(int &value) const {
        const int base = 10;
        ScatterCursor sc(m_sc);
        ScatterListEntry entry = sc.getContiguousBlock();
        int v = 0;
        bool isFirstChar = true;
        int sign = 1;
        bool parseOk = true;
        if(empty()) {
            parseOk = false;
        } else {
            while(parseOk && entry.m_basePointer != NULL && entry.m_length != 0) {
                for(uint64_t pos = 0; parseOk && pos < entry.m_length; ++pos) {
                    const char c = static_cast<char>(entry.m_basePointer[pos]);
                    if (c >= '0' && c <= '9') {
                        v = v * base + (c - '0');
                    } else if (isFirstChar && c == '-') {
                        sign = -1;
                    } else {
                        parseOk = false;
                    }
                    isFirstChar = false;
                }
                sc.move(entry.m_length);
                entry = sc.getContiguousBlock();
            }
        }
        v *= sign;
        if (parseOk) {
            value = v;
        }
        return parseOk;
    }

    int StringScatterCursor::numDigits() const {

        ScatterCursor sc(m_sc);
        ScatterListEntry entry = sc.getContiguousBlock();
        int count = 0;
        bool valid = true;
        while(valid && entry.m_basePointer != NULL && entry.m_length != 0) {
            for(uint64_t pos = 0; valid && pos < entry.m_length; ++pos) {
                const char c = static_cast<char>(entry.m_basePointer[pos]);
                if (c >= '0' && c <= '9') {
                    count++;
                } else {
                    valid = false;
                }
            }
            sc.move(entry.m_length);
            entry = sc.getContiguousBlock();
        }
        return count;
    }

    porting::string StringScatterCursor::asString(int64_t length) const {
        ScatterCursor cursor(m_sc);
        return (length >= 0) ? cursor.getBytesAsString(length) : cursor.getBytesAsString();                
    }

    TextScatterCursor::LineIterator::LineIterator(const ScatterCursor& sc)
        : m_restOfDocument(sc)
    {
        m_line = getLine(m_restOfDocument);
    }
    TextScatterCursor::LineIterator::LineIterator()
    {
    }

    TextScatterCursor::LineIterator& TextScatterCursor::LineIterator::operator++() {
        if(m_restOfDocument.getRemainingBytes() != 0) {
            m_line = getLine(m_restOfDocument);
        } else {
            m_restOfDocument = ScatterCursor();
            m_line = ScatterCursor();
        }
        return *this;
    }

    TextScatterCursor::LineIterator TextScatterCursor::LineIterator::operator++(int) {
        LineIterator nextLine;
        if(m_restOfDocument.getRemainingBytes() != 0) {
            nextLine = LineIterator(m_restOfDocument);
        }
        return nextLine;
    }

} // namespace abr // LCOV_EXCL_LINE
