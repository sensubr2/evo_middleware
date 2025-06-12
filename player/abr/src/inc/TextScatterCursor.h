/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef TEXT_SCATTER_CURSOR_H_
#define TEXT_SCATTER_CURSOR_H_

#include "ScatterCursor.h"
#include <iterator>

namespace abr {
    
    /**
     * ScatterCursor Adaptor that treats the data like a string
     */
    class StringScatterCursor
    {
        // Internal ScatterCursor - immutable (mostly, assignment is too useful to make this const)
        ScatterCursor m_sc;
    public:
        StringScatterCursor() : m_sc() {
        }
        StringScatterCursor(const ScatterCursor &sc) : m_sc(sc) {
        }
        StringScatterCursor(const StringScatterCursor &o) : m_sc(o.m_sc) {
        }
        StringScatterCursor(const StringScatterCursor &o, uint64_t length) : m_sc(o.m_sc, length) {
        }

        StringScatterCursor& operator=(const StringScatterCursor &o) {
            m_sc = o.m_sc;
            return *this;
        }

        /**
         * @param str string to compare to
         * @returns true if the first characters in the ScatterCursor match the string
         */
        bool beginsWith(const porting::string& str) const;
        /**
         * @param ch Character to compare to
         * @returns true if the first character in the ScatterCursor matches the character
         */
        bool beginsWith(const char ch) const;
        
        /**
         * @param str string to find
         * @returns offset of start of string or -1
         */
        int64_t find(const porting::string& str) const;
        /**
         * @param ch character to find
         * @returns offset of character or -1
         */
        int64_t find(const char ch) const;

        /**
         * Accessor (warning, this is relatively slow)
         * @param offset Character to read
         * @returns character at offset or '\0' if out of range
         */
        char operator[](int64_t offset) const;

        uint64_t size() const {
            return m_sc.getRemainingBytes();
        }

        bool empty() const {
            return m_sc.getRemainingBytes() == 0;
        }
        
        /**
         * @param offset Offset from start of this object
         * @param length Length of the result
         * @returns new object referencing a subset of this object
         */
        StringScatterCursor substring(int64_t offset, uint64_t length) const;
        /**
         * Version of substring(offset, length) when you want the rest of the object after the offset
         * @param offset Offset from start of this object
         * @returns new object referencing a subset of this object
         */
        StringScatterCursor substring(int64_t offset) const;
        /**
         * Skips space and tab characters at the start and end of the string
         * @returns new object referencing a subset of this object
         */
        StringScatterCursor trim() const;
        
        /**
         * @returns the count of digits from the start of this object until the first non-digit character (or the end of the string)
         */
        int numDigits() const;
        /**
         * @param[out] value Numerical value of the digits in this string
         * @returns true if no parsing errors were detected (non-digit characters, sign in the wrong place)
         */
        bool asInt(int &value) const;

        /**
         * @param length Number of characters to read, or -1 for the whole string
         * @returns data as a string
         */
        porting::string asString(int64_t length = -1) const;
        
        /**
         * @returns data as a ScatterCursor
         */
        ScatterCursor asScatterCursor() const {
            return m_sc;
        }

        bool operator==(const StringScatterCursor& other) const {
            return m_sc == other.m_sc;
        }

        bool operator!=(const StringScatterCursor& other) const {
            return !(*this == other);
        }
    };
    /**
     * Adaptor for ScatterCursor that gives text/line access
     */
    class TextScatterCursor
    {
    public:
        /**
         * Treats the ScatterCursor as a text buffer, extracts the current line and moves to the next line
         * @returns a cursor limited to the current line only
         */
        static ScatterCursor getLine(ScatterCursor& cursor);
        
        /**
         * Default Constructor
         */
        TextScatterCursor() : m_sc() {
        }
        /**
         * Constructor
         * @param sc ScatterCursor that this object is based on
         */
        explicit TextScatterCursor(const ScatterCursor &sc) : m_sc(sc) {
        }
        /**
         * Copy Constructor
         * @param other TextScatterCursor that this object is based on
         */
        TextScatterCursor(const TextScatterCursor &other) : m_sc(other.m_sc) {
        }
        
        /**
         * Iterator class
         * Provides line-orientated access to a text buffer 
         */
        class LineIterator : public std::iterator<std::forward_iterator_tag, const ScatterCursor>
        {
            friend class TextScatterCursor;

            /**
             * Constructs a new LineIterator
             * @param sc The underlying ScatterCursor
             * @parma end True if this should be an end sentinal iterator
             */
            explicit LineIterator(const ScatterCursor& sc);
            /**
             * Constructs a new LineIterator end sentinal iterator
             */
            LineIterator();

            /// The current line
            StringScatterCursor m_line;
            /// The rest of the document for moving to the next line
            ScatterCursor m_restOfDocument;

        public:
            LineIterator(const LineIterator& other)
                : m_line(other.m_line)
                , m_restOfDocument(other.m_restOfDocument)
            {
            }
            LineIterator& operator=(const LineIterator& other)
            {
                m_line = other.m_line;
                m_restOfDocument = other.m_restOfDocument;
                return *this;
            }

            bool operator==(const LineIterator& other) const {
                return m_line == other.m_line
                    && m_restOfDocument == other.m_restOfDocument;
            }

            bool operator!=(const LineIterator& other) const {
                return !(*this == other);
            }

            const StringScatterCursor& operator*() const {
                return m_line;
            }
            const StringScatterCursor* operator->() const {
                return &m_line;
            }
            LineIterator& operator++();
            LineIterator operator++(int);
        };

        LineIterator begin() {
            return LineIterator(m_sc);
        }
        LineIterator end() {
            return LineIterator();
        }

        /** @return the length of the cursor. */
        uint64_t getByteLength() const { return m_sc.getLength(); }

        /** @returns the underlying cursor */
        ScatterCursor getOriginalCursor() const { return m_sc; }
                
    private:
        /// Underlying ScatterCursor
        const ScatterCursor m_sc;
    };

} // namespace abr

#endif // TEXT_SCATTER_CURSOR_H_
