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
#ifndef H264PARSER_H
#define H264PARSER_H

#include "AbrCommon.h"

#ifdef ABR_CANNED_IFRAME_TRICKMODES

namespace H264Parser {

class Buffer {
public:
    Buffer(unsigned char *d, unsigned int sz)
        : data(d)
        , end(d+sz)
        , orig(d)
        , emulationPrevention3Byte(0)
        , currentBit(7)
        , size(sz*8) {
        check3Byte();
    }

    void eraseBits(unsigned int count) {
        unsigned int saveCurrentBit=currentBit;
        unsigned char *saveData=data;

        Buffer other(data, size);
        other.orig=orig;
        other.emulationPrevention3Byte=emulationPrevention3Byte;
        other.currentBit=currentBit;
        other.getBits(count);

        unsigned int move=size-count;
        for(unsigned int i=0; i<move; ++i) {
            setBits(1, other.getNextBit(false), false);
        }
        size=move;
        data=saveData;
        currentBit=saveCurrentBit;
        emulationPrevention3Byte=0;
    }

    void setBits(unsigned int count, unsigned int value, bool checkFor3Byte=true) {
        if (0==count) {
            return;
        }

        for (int i=count-1; i>=0; --i) {
            unsigned char mask=1<<currentBit;
            unsigned char v=((value>>i)&0x1)<<currentBit;
            *data&=0xFF-mask;
            *data|=v;
            //(*data)|=(((value>>i)&0x1)<<currentBit);
            getNextBit(checkFor3Byte);
        }
    }

    unsigned int getBits(unsigned int count) {
        if (count>size || 0==count) {
            return 0;
        }
        size-=count;

        unsigned int rv=0;

        if (7==currentBit && 0==count%8) {
            do {
                rv=(rv<<8)|(*data);
                incByte();
                count-=8;
                size-=8;
            } while(count>0);
            return rv;
        }

        while (count--) {
            rv=(rv << 1) | getNextBit();
        }
        return rv;
    }

    int bytesRemaining() const {
        return size/8;
    }

    int pos() const {
        return data-orig;
    }

    unsigned int getNextBit(bool checkFor3Byte=true) {
        unsigned int rv=((*data)>>(currentBit))&(unsigned int)0x1;

        if (0==currentBit) {
            incByte(checkFor3Byte);
            currentBit=7;
        } else {
            currentBit--;
        }
        size--;
        return rv;
    }

    unsigned int getExpGolomb() { // ?????
        int leadingZeroBits = -1;
        for (unsigned int b = 0; !b && size; leadingZeroBits++) {
            b = getBits(1);
        }

        return ((1 << leadingZeroBits) - 1) + (leadingZeroBits ? getBits(leadingZeroBits) : 0);
    }

    unsigned int getSignedExpGolomb() { // ?????
        int val = (int)getExpGolomb();
        int sign = 1;
        if ((val & 1) == 0 && val != 0) { // even, non-zero
            sign = -1;
        }
        return sign * (val+1)/2;
    }

    void check3Byte() {
        if (size>17 && data>(emulationPrevention3Byte+2)) {
            if (0==data[0] && 0==data[1] && 3==data[2]) {
                emulationPrevention3Byte=&data[2];
            }
        }
    }

    void incByte(bool checkFor3Byte=true) {
        data++;
        if (checkFor3Byte) {
            check3Byte();
            if (data==emulationPrevention3Byte) {
                data++;
            }
        }
    }

    void decByte() {
        data--;
        check3Byte();
        if (data==emulationPrevention3Byte) {
            data--;
        }
    }

    void rewind() {
        if (7==currentBit) {
            decByte();
            currentBit=0;
        } else {
            currentBit++;
        }
        size++;
    }

    unsigned char *data;
    unsigned char *end;
    unsigned char *orig;
    unsigned char *emulationPrevention3Byte;
    unsigned int currentBit;
    unsigned int size;
};

#if 0
struct HrdParameters {
    HrdParameters()
        : cpb_cnt_minus1(0)
        , bit_rate_scale(0)
        , cpb_size_scale(0)
        , initial_cpb_removal_delay_length_minus1(0)
        , cpb_removal_delay_length_minus1(0)
        , dpb_output_delay_length_minus1(0)
        , time_offset_length(0) {
        for (int i = 0; i < 32; i++) {
            bit_rate_value_minus1[i] = 0;
            cpb_size_value_minus1[i] = 0;
            cbr_flag[i] = 0;
        }
    }

    void parse(Buffer &buffer, legacy_abr::porting::string pad) {
        cpb_cnt_minus1=buffer.getExpGolomb();
        bit_rate_scale=buffer.getBits(4);
        cpb_size_scale=buffer.getBits(4);
        for (unsigned int schedSelIdx=0; schedSelIdx <=cpb_cnt_minus1 && schedSelIdx < 32; schedSelIdx++) {
            bit_rate_value_minus1[schedSelIdx]=buffer.getExpGolomb();
            cpb_size_value_minus1[schedSelIdx]=buffer.getExpGolomb();
            cbr_flag[schedSelIdx]=buffer.getBits(1);
        }
        initial_cpb_removal_delay_length_minus1=buffer.getBits(5);
        cpb_removal_delay_length_minus1=buffer.getBits(5);
        dpb_output_delay_length_minus1=buffer.getBits(5);
        time_offset_length=buffer.getBits(5);
    }

    unsigned int cpb_cnt_minus1;
    unsigned int bit_rate_scale;
    unsigned int cpb_size_scale;
    unsigned int bit_rate_value_minus1[32];
    unsigned int cpb_size_value_minus1[32];
    unsigned int cbr_flag[32];
    unsigned int initial_cpb_removal_delay_length_minus1;
    unsigned int cpb_removal_delay_length_minus1;
    unsigned int dpb_output_delay_length_minus1;
    unsigned int time_offset_length;
};
#endif

void parseVuiParameters(Buffer &buffer, legacy_abr::porting::string pad);
void parseSequenceParameterSet(Buffer &buffer, legacy_abr::porting::string pad);
void parse(unsigned char *data, unsigned short size);

void parseVuiParameters(Buffer &buffer, legacy_abr::porting::string pad) {
    unsigned int v=buffer.getBits(1);
    if (v) {
        v=buffer.getBits(8);
        if (0xff==v) {
            v=buffer.getBits(16);
            v=buffer.getBits(16);
        }
    }

    v=buffer.getBits(1);
    if (v) {
        v=buffer.getBits(1);
    }
    v=buffer.getBits(1);
    if (v) {
        v=buffer.getBits(3);
        v=buffer.getBits(1);
        v=buffer.getBits(1);
        if(v) {
            v=buffer.getBits(8);
            v=buffer.getBits(8);
            v=buffer.getBits(8);
        }
    }

    v=buffer.getBits(1);
    if(v) {
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
    }
    v=buffer.getBits(1);

    buffer.setBits(32, 2);
    buffer.setBits(32, 1);
    //buffer.getBits(32); // Num units in ticks.
    //buffer.getBits(32); // Timescale
    buffer.setBits(1, 0); // Unset fixed framerate flag.

#if 0
    if (v && 0!=getenv("ERASE")) {
        buffer.rewind();
        // Set timing_info_present_flag to 0
        buffer.setBits(1, 0);
        #if 0
        // Remove num_units_in_tick
        buffer.eraseBits(32);
        // Remove time_scale
        buffer.eraseBits(32);
        // Remove fixed_frame_rate_flag
        buffer.eraseBits(1);
        #endif

        buffer.eraseBits(65);
    } else if (v && 0!=getenv("TIMESCALE")) {
        v=buffer.getBits(32);

        buffer.setBits(32, atoi(getenv("TIMESCALE")));
        #if 0
        v=buffer.getBits(32);
        v=buffer.getBits(1);
        #endif
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }

    #if 0
    HrdParameters nalHrd;
    HrdParameters vclHrd;

    unsigned int nal_hrd_parameters_present_flag=v=buffer.getBits(1);
    if (nal_hrd_parameters_present_flag) {
        nalHrd.parse(buffer, pad+"    ");
    }
    unsigned int vcl_hrd_parameters_present_flag=v=buffer.getBits(1);
    if (vcl_hrd_parameters_present_flag) {
        vclHrd.parse(buffer, pad+"    ");
    }
    if (nal_hrd_parameters_present_flag || vcl_hrd_parameters_present_flag) {
        v=buffer.getBits(1);
    }
    v=buffer.getBits(1);
    v=buffer.getBits(1);
    if (v) {
        v=buffer.getBits(1);
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
    }
    /*
    if (nal_hrd_parameters_present_flag) {
        cpb_removal_delay_length_minus1 = nal_hrd_parameters.cpb_removal_delay_length_minus1;
        dpb_output_delay_length_minus1 = nal_hrd_parameters.dpb_output_delay_length_minus1;
        time_offset_length = nal_hrd_parameters.time_offset_length;
        cpb_cnt_minus1 = nal_hrd_parameters.cpb_cnt_minus1;
        initial_cpb_removal_delay_length_minus1 = nal_hrd_parameters.initial_cpb_removal_delay_length_minus1;
    }
    if (vcl_hrd_parameters_present_flag) {
        cpb_removal_delay_length_minus1 = vcl_hrd_parameters.cpb_removal_delay_length_minus1;
        dpb_output_delay_length_minus1 = vcl_hrd_parameters.dpb_output_delay_length_minus1;
        time_offset_length = vcl_hrd_parameters.time_offset_length;
        cpb_cnt_minus1 = vcl_hrd_parameters.cpb_cnt_minus1;
        initial_cpb_removal_delay_length_minus1 = vcl_hrd_parameters.initial_cpb_removal_delay_length_minus1;
    }
    */
    #endif
#endif
}

void parseSequenceParameterSet(Buffer &buffer, legacy_abr::porting::string pad) {
    unsigned int v;
    unsigned int profile_idc=v=buffer.getBits(8);
    v=buffer.getBits(1);
    v=buffer.getBits(1);
    v=buffer.getBits(1);
    v=buffer.getBits(1);
    v=buffer.getBits(4);
    v=buffer.getBits(8);
    v=buffer.getExpGolomb();

    if (100==profile_idc || 110==profile_idc || 122==profile_idc || 144==profile_idc) {
        v=buffer.getExpGolomb();
        if (3==v) {
            v=buffer.getBits(1);
        }

        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
        v=buffer.getBits(1);
        v=buffer.getBits(1);
        if(v) {
            for(int i = 0; i < 8; i++ ) {
                if(buffer.getBits(1)) {
                    int lastScale = 8;
                    int nextScale = 8;
                    if(i < 6)
                    {
                        int sizeOfScalingList = 16;
                        for (int j = 0; j < sizeOfScalingList; j++ ) {
                            if(nextScale) {
                                int deltaScale = buffer.getExpGolomb();
                                nextScale = ( lastScale + deltaScale + 256 ) % 256;
                            }
                            lastScale = ( nextScale == 0 ) ? lastScale : nextScale;
                        }
                    } else {
                        int sizeOfScalingList = 64;
                        for (int j = 0; j < sizeOfScalingList; j++ ) {
                            if (nextScale) {
                                int deltaScale =  buffer.getSignedExpGolomb();
                                nextScale = ( lastScale + deltaScale + 256 ) % 256;
                            }
                            lastScale = ( nextScale == 0 ) ? lastScale : nextScale;
                        }
                    }
                }
            }
        }
    }
    v=buffer.getExpGolomb();
    v=buffer.getExpGolomb();
    if (0==v) {
        v=buffer.getExpGolomb();
    }
    else if (1==v)
    {
        v=buffer.getBits(1);
        v=buffer.getSignedExpGolomb();
        v=buffer.getSignedExpGolomb();
        unsigned int num_ref_frames_in_pic_order_cnt_cycle=v=buffer.getExpGolomb();
        
        for(unsigned int i = 0; i < num_ref_frames_in_pic_order_cnt_cycle; i++ ) {
            v=buffer.getExpGolomb();
        }
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }
    v=buffer.getExpGolomb();
    v=buffer.getBits(1);
    //buffer.setBits(1, 1);
    v=buffer.getExpGolomb();
    v=buffer.getExpGolomb();
    v=buffer.getBits(1);
    if(!v) {
        v=buffer.getBits(1);
    }
    v=buffer.getBits(1);  //direct_8x8_inference_flag
    v=buffer.getBits(1);
    if(v)
    {
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
        v=buffer.getExpGolomb();
    }
    v=buffer.getBits(1);
    if (v) {
        parseVuiParameters(buffer, pad+"    ");
    }
}

void parse(unsigned char *data, unsigned short size) {
    if (size<12) {
        return;
    }

    Buffer buffer(data, size);
    unsigned int v=buffer.getBits(32);
    if (v==0x000001e0) {
        // Read PES packet...
        v=buffer.getBits(32);
        v=buffer.getBits(8);
        for (unsigned int i=0; i<v; ++i) {
            buffer.getBits(8);
        }

        while(buffer.bytesRemaining()>8) {
            // Now read NALs... These are separated by 00 00 01
            unsigned char separator[3]={0xFF, 0xFF, 0xFF};
            int spos=0;
            while (!(0==separator[0] && 0==separator[1] && 1==separator[2])) {
                if (buffer.bytesRemaining()<8) {
                    break;
                }
                if (spos>2) {
                    separator[0]=separator[1];
                    separator[1]=separator[2];
                    spos=2;
                }
                separator[spos++]=buffer.getBits(8);
            }

            if (buffer.bytesRemaining()<8) {
                break;
            }

            v=buffer.getBits(8);
            if (7==(v&0x1F)) { // Sequence Parameter Set...
                parseSequenceParameterSet(buffer, "");
            }
        }
    }
}

} // namespace H264Parser

#endif // ABR_CANNED_IFRAME_TRICKMODES
#endif // H264PARSER_H
