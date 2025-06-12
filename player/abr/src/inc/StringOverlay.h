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
#ifndef STRINGOVERLAY_H
#define STRINGOVERLAY_H

#include "AbrCommon.h"
#include "Primitive.h"

namespace abr {

/**
 * Overlay a string buffer and provide some convenient functions for examining 
 * it.  The primary purpose of this class is to reduce copy overhead of normal
 * string manipulation.  It provides read-only access to the underlying buffer.
 * It also doesn't require the string to be null-terminated.
 */
class StringOverlay {
public:
    /// The type of the iterator used in begin and end.
    typedef const char* const_iterator;

    /**
     * Default construction leads to a zero length string object.
     */
    StringOverlay();

    /**
     * Create a new string overlay overlaying a given buffer.
     * @param overlayStart A pointer to the buffer being overlaid.
     * @param overlayLength The length of the overlaid buffer.
     */
    StringOverlay(const char *overlayStart, const size_t overlayLength);

    /**
     * Return a pointer to the beginning of the overlaid buffer.
     * @return An iterator pointing to the beginning of the buffer.
     */
    const_iterator begin() const;

    /**
     * Return a pointer to the end of the overlaid buffer.
     * @return An iterator pointing to the end of the buffer.
     */
    const_iterator end() const;

    /**
     * Returns true if the buffer is zero length.
     * @return True if the buffer is zero length.
     */
    bool empty() const;

    /**
     * Find a character in the string from a given start point.
     * @param c The character to find.
     * @param start A pointer to the character to start from, or 0 to start 
     *              from the beginning of the buffer.
     * @return Returns an iterator starting at the first occurrence of 'c', or
     *         pointing to end() if not found.
     */
    const_iterator find(const char c, const_iterator start = 0) const;

    /**
     * Find a matching substring in the string from a given start point.
     * @param targetStr The (null-terminated) string to find.
     * @param start A pointer to the character to start from, or 0 to start 
     *              from the beginning of the buffer.
     * @return Returns an iterator starting at the start of the first occurrence of 'targetStr',
     *         or pointing to end() if not found.
     */
    const_iterator find(const char* targetStr, const_iterator start = 0) const;

    /**
     * Find a character in the string from a given start point, unless it is inside quotes.
     * @param c The character to find.
     * @param start A pointer to the character to start from, or 0 to start 
     *              from the beginning of the buffer.
     * @return Returns an iterator starting at the first occurrence of 'c', or
     *         pointing to end() if not found.
     */
    const_iterator findOutsideQuotes(const char c, const_iterator start = 0) const;

    /** 
     * Return a new StringOverlay overlaying a sub-section of this overlay.
     * The given range is assumed to be within this string overlays range.
     * @param start The first character to overlay from.
     * @param end The last character of the substring, or end of string if 0.
     * @return A substring.
     */
    StringOverlay substr(const_iterator start, const_iterator end = 0) const;

    /** 
     * Convert this overlaid buffer to a string and return it.
     * Calling this is an expensive operation since it will result in a copy
     * of the underlying buffer.
     * @return A copy of the underlying buffer encapsulated in a string.
     */
    porting::string str() const;

    /**
     * Return the size of the overlaid buffer in bytes.
     * @return Overlaid buffer size in bytes.
     */
    size_t size() const;

    /**
     * Return a const reference to a character in the buffer at a given index.
     * The indexed character must be within range.
     * @param idx The index of the buffer character to return.
     * @return A reference to the buffer.
     */
    const char &operator[](size_t idx) const;

    /**
     * Make this string overlay a null-buffer.
     * After calling clear, the buffer length will be zero and the original 
     * underlying unmodified.
     */
    void clear();

    /**
     * Convert the underlying buffer characters to a base 10 signed integer.
     * The conversion will stop at the first character that isn't a valid 
     * numeric character (with the exception of a leading '-').
     * @param v Populated with the underlying buffer represented as a base 10 signed integer.
     * @return True if parsing was successful.
     */
    bool asInt(int &v) const;

    /**
     * Convert the underlying buffer characters to a base 10 unsigned number
     * The conversion will stop at the first character that isn't a valid numeric character
     * @param v Populated with the underlying buffer represented as a base 10 unsigned number.
     * @return True if parsing was successful.
     */
    template<typename T>
    bool asUnsigned(T &v) const;

    /**
     * Count the number of valid numeric characters in this string
     * The count will stop at the first character that isn't a valid numeric character
     * @return the number of valid numerical characters in this string
     */
    unsigned numDigits() const;

    /**
     * Concatenate two overlaid string buffers and store them in an output 
     * buffer.
     * The original contents of the output buffer will be wiped and the 
     * container resized to the size of the two concatenated buffers.
     * @param l The left buffer to concatenate.
     * @param r The right buffer to concatenate.
     * @param[out] output The output buffer to store the concatenated string.
     */
    static void concatenateAndStore(const StringOverlay &l, const StringOverlay &r, porting::string &output);
    
    /**
     * Function to trim whitespace from either end of the string
     */
    void trim();
    
    /**
     * Shrink the quoted string to remove a set of quotation marks.
     * @return True if the string overlay was modified.
     */
    bool dequote(const char quotationChar);
    /**
      * Function to trim number of characters specified by parameter
      * from end of string
      */
    void remove_suffix(size_t length);
    /**
      * Function to trim number of characters specified by parameter
      * from beginning of string
      */
    void remove_prefix(size_t length);

private:
    /// Stores a pointer to the underlying buffer.
    const char *m_str;
    /// Stores the length of the underlying buffer.
    Primitive<size_t> m_length;
};

/**
 * Comparison operator for comparing two overlay strings.
 * @param l The left hand overlay to compare.
 * @param r The right hand overlay to compare.
 * @return True if l and r contain the same contents.
 */
bool operator==(const abr::StringOverlay &l, const abr::StringOverlay &r);

/**
 * Inequality operator for comparing two overlay strings.
 * @param l The left hand overlay to compare.
 * @param r The right hand overlay to compare.
 * @return True if l and r contain different contents.
 */
bool operator!=(const abr::StringOverlay &l, const abr::StringOverlay &r);

/**
 * Comparison operator for comparing an overlay string and a char * string.
 * @param l The left hand overlay to compare.
 * @param r The right hand null-terminated char * to compare.
 * @return True if l and r contain the same contents.
 */
bool operator==(const abr::StringOverlay &l, const char *const r);

/**
 * Inequality operator for comparing an overlay string and a char * string.
 * @param l The left hand overlay to compare.
 * @param r The right hand null-terminated char * to compare.
 * @return True if l and r contain different contents.
 */
bool operator!=(const abr::StringOverlay &l, const char *const r);

/**
 * Comparison operator for comparing an overlay string and a char * string.
 * @param l The left hand overlay to compare.
 * @param r The right hand null-terminated char * to compare.
 * @return True if l and r contain the same contents.
 */
bool operator==(const abr::StringOverlay &l, const abr::porting::string &r);

/**
 * Inequality operator for comparing an overlay string and a char * string.
 * @param l The left hand overlay to compare.
 * @param r The right hand null-terminated char * to compare.
 * @return True if l and r contain different contents.
 */
bool operator!=(const abr::StringOverlay &l, const abr::porting::string &r);

/**
 * Less than operator for comparing two overlay strings.
 * @param l The left hand overlay to compare.
 * @param r The right hand overlay to compare.
 * @return True if l is less than r.
 */
bool operator<(const abr::StringOverlay &l, const abr::StringOverlay &r);

/* implementing a template method here - if we get more than one of these it should be broken out into an inline header file ... */
template <typename T>
bool StringOverlay::asUnsigned(T &value) const {
    const T base = 10;

    bool parseOk = m_length > 0;

    T v = 0;

    for (size_t ctr = 0; ctr < m_length; ++ctr) {
        char c = *(m_str + ctr);

        if (c >= '0' && c <= '9') {
            v = v * base + (c - '0');
        } else {
            parseOk = false;
        }
    }

    if (parseOk) {
        value = v;
    }

    return parseOk;
}

} // namespace abr


#endif
