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

#ifndef __TS_GENERATOR_H__
#define __TS_GENERATOR_H__

#include "TsMock.h"

#include <list>

namespace abr {
namespace test {

class TsGenerator {
public:
    TsGenerator();
    ~TsGenerator();

    struct Detail {
        std::auto_ptr<iso13818_1::test::TsMock> m_ts;
        struct Segment {
            iso13818_1::PCR m_pcr;
            int m_packetCount;
        };
        typedef std::list<Segment> S;
        S m_segments;
        std::vector<unsigned char> m_videoData;
        std::vector<unsigned char> m_audioData;
        bool m_requiresDemux;
        unsigned long m_duration;
    };

    Detail *generate(const unsigned long chunkDuration, const unsigned long tsRate);
    Detail *generate(const unsigned long chunkDuration, const unsigned long tsRate, const int iframeCount, const unsigned long audioDelay);
private:
    iso13818_1::PCR m_pcr;
};

} //namespace test
} //namespace abr

#endif //__TS_GENERATOR_H__
