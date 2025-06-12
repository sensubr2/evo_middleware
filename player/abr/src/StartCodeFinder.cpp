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
#include "StartCodeFinder.h"

namespace iso13818_1 {

//video start code begins with 24 bits: 00 00 01
static const unsigned char startCode[] = { 0, 0, 1 };
//Length of start code in bytes
const unsigned char START_CODE_LENGTH = sizeof(startCode);
//Zero can be matched multiply (first 16-bits of startcode on the end of zeroes from end of last part of bitstream).
static const unsigned char POTENTIAL_ZERO_RUN_LENGTH = 2;

StartCodeFinder::StartCodeFinder() : _startCodeMatch(0), _startCodePaddedLen(0), _nextStartCodeIsPesHeader(false), _currentStartCodeIsPesHeader(false) {
}

bool StartCodeFinder::findNextStartCode(const unsigned char *& es, unsigned long &esLen, unsigned long &startCodeLen) {
    const unsigned char *p = es;
    for ( ; p != es + esLen; ++p) {
        if (_startCodeMatch >= START_CODE_LENGTH) {
            break;
        }
        if(startCode[_startCodeMatch] == *p) {
            ++_startCodeMatch;
            ++_startCodePaddedLen;
        } else if(_startCodeMatch == POTENTIAL_ZERO_RUN_LENGTH && *p == 0) {
            //in a run of zeros so this could be padding
            ++_startCodePaddedLen;
        } else {
            _startCodeMatch = 0;
            _startCodePaddedLen = 0;
        }
    }
    if(_startCodeMatch == START_CODE_LENGTH) {
        //start code found, see if the nal type is in this block of data (i.e. is the adjusted size > 0)
        esLen = static_cast<unsigned short>(esLen - (p - es));
        if (_currentStartCodeIsPesHeader) {
            // If the current start code is a PES header then we will not count 
            // any trailing zeros as part of the start code, they could be part
            // of the pes data structure (mock TsPacket can create bad PES headers, or may be PES_header_data_length=0)
            startCodeLen = START_CODE_LENGTH;
        } else {
            startCodeLen = _startCodePaddedLen;
        }
        if(esLen > 0) {
            es = p;
            _currentStartCodeIsPesHeader = _nextStartCodeIsPesHeader;
            _nextStartCodeIsPesHeader = false;
            _startCodeMatch = 0;
            _startCodePaddedLen = 0;
        } //else the first byte of the next block is the nal type so just leave everything in the matched state
    }
    return es == p;
}

} //namespace iso13818_1 // LCOV_EXCL_LINE

