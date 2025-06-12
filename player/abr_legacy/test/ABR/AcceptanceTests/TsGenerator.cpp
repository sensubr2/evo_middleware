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

#include "TsGenerator.h"

namespace abr {
namespace test {

TsGenerator::TsGenerator()
: m_pcr(0) {
}

TsGenerator::~TsGenerator() {
}

TsGenerator::Detail *TsGenerator::generate(const unsigned long chunkDuration, const unsigned long tsRate) {
    return generate(chunkDuration, tsRate, 0, 0);
}

static const unsigned char nal9[] = { 0, 0, 1, 9, 0, 0 };
static const unsigned char adts[] = { 0xff, 0xf1, 0x4c, 0x80, 0x0a, 0xc0, 0x18 };

TsGenerator::Detail *TsGenerator::generate(const unsigned long chunkDuration, const unsigned long tsRate, const int iframeCount, const unsigned long audioDelay) {
    //work out value of last PCR
    const iso13818_1::PCR lastPcr(m_pcr + iso13818_1::PCR().fromMilliseconds(chunkDuration));
    //work out how many packets to insert per pcr
    static const unsigned long pcrInterval(40);
    //
    //insert PAT, PMT ...
    iso13818_1::test::TsMock *ts = new iso13818_1::test::TsMock();
    ts->packet(0).section(0, 1)
        .nextPacket(10).section(2, 1);

    Detail *detail = new Detail;
    detail->m_ts.reset(ts);
    detail->m_requiresDemux = iframeCount != 0;
    detail->m_duration = chunkDuration;

    int count = 2;

//    if(iframeCount != 0) {
        detail->m_videoData.insert(detail->m_videoData.end(), nal9, nal9 + sizeof(nal9));
        detail->m_audioData.insert(detail->m_audioData.end(), adts, adts + sizeof(adts));
//    }

    bool firstPacket = true;

    while(m_pcr < lastPcr) {
        m_pcr += iso13818_1::PCR().fromMilliseconds(pcrInterval);
        if(firstPacket) {
            ts->packet(32).
                af(m_pcr).
                pes(m_pcr, iso13818_1::STREAM_TYPE_VIDEO).payload(&detail->m_videoData[0], detail->m_videoData.size());
            ts->packet(33).
                pes(m_pcr, iso13818_1::STREAM_TYPE_AUDIO).payload(&detail->m_audioData[0], detail->m_audioData.size());
            firstPacket = false;
        } else {
            ts->packet(32).
                af(m_pcr).
                pes(m_pcr, iso13818_1::STREAM_TYPE_VIDEO);
            ts->packet(33).
                pes(m_pcr, iso13818_1::STREAM_TYPE_AUDIO);
        }
        for(int x=0;x<32;++x) {
            ts->packet(32);
        }
        Detail::Segment d;
        d.m_packetCount = count + 34;
        d.m_pcr = m_pcr;
        count = 0;
        detail->m_segments.push_back(d);
    }

    return detail;
}

} //namespace test
} //namespace abr

