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
#include "AlignmentTest.h"

#include "TSPacket.h"

/* These alignment tests require an environment which has been set up to complain 
 * about alignment issues. Some platforms 'paper over' the issue in e.g. the 
 * kernel, so if possible this should be disabled for running the tests. 
 * They should then fail in this environment until such time as the issue has been
 * fixed in the associated library code.
 */


namespace abr {
    using namespace iso13818_1;

/* 
 *  testCheckTSPacketAlignment
 *
 *  Check data retrieved from setting up a TS Packet.
 *  This test just uses the TSPacket public interface to access the Packet
 *  and check 
 */
TEST_F(AlignmentTest, testCheckTSPacketAlignment) {
    /*
     *  Cheat a bit by not using a full 188 byte TS Header tp set up the TSPacket.
     *  As the header access functions don't look that far, the test only uses the header
     *  for setup with one 'foreign byte' in there to simulate the alignment issue.
     */
    const unsigned char ts_packet_hdr[] = { 0xFF, // Mess with alignment
                                            0x55, // Sync byte
                                            0xAA, // PID HI, TS Priority, PES Start, TS Error
                                            0x55, // PID LO
                                            0xAA  // Cont counter, adaptation, scramble
    };

    const unsigned char ValidAdaptationControl  = 0x02;
    const unsigned char ValidContinuityCounter  = 0x0A;
    const unsigned char ValidTSC                = 0x02;
    const unsigned short ValidPID               = 0x0A55;

    /* Real TS Packet header data is 1-byte into the array. */
    iso13818_1::TSPacket tp ((unsigned char *)&ts_packet_hdr[1]);

    EXPECT_TRUE(ValidAdaptationControl == tp.getAdaptationFieldControl());
    
    EXPECT_TRUE(ValidContinuityCounter == tp.getContinuityCounter());
    
    EXPECT_TRUE(ValidTSC == tp.getTransportScramblingControl());
    
    EXPECT_TRUE(ValidPID == tp.getPID());
    
}

}
