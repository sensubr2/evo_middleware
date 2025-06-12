/*
 * Copyright (c) 2011: NDS Limited 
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
#ifndef __START_CODE_FINDER_H__
#define __START_CODE_FINDER_H__

#include "AbrCommon.h"

namespace iso13818_1 {

///The number of bytes that make up a video start code.
extern const unsigned char START_CODE_LENGTH;

/**
 * Helper class for searching for video start codes
 */
class StartCodeFinder : private abr::NotAllocatable {
public:
    /**
     * Constructor
     */
    StartCodeFinder();
    /**
     * Find the position of the next start code and return the first byte after (the NAL type in H264).
     * @param[in, out] es    On input, the data to search. If a match is found, the output is the position of the first byte.
     * @param[in, out] esLen On input the number of bytes to search. On output, the number of bytes remaining.
     * @return true if a match is made.
     */
    bool findNextStartCode(const unsigned char *& es, unsigned long &esLen, unsigned long &startCodeLen);

    /**
     * Mark the next start code as belonging to a PES header instead of a NAL header
     */
    void nextStartCodeIsPesHeader() { _nextStartCodeIsPesHeader = true; }
    /**
     * @returns true if the current start code (after findNextStartCode() returns true) was marked as a PES header
     */
    bool currentStartCodeIsPesHeader() const { return _currentStartCodeIsPesHeader; }
private:
    ///How many bytes of a start code has been matched
    unsigned char _startCodeMatch;
    unsigned long _startCodePaddedLen;
    bool _nextStartCodeIsPesHeader;
    bool _currentStartCodeIsPesHeader;
};

} //namespace iso13818_1

#endif
