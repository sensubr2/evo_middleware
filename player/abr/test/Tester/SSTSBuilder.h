#ifndef _SSTSBUILDER_H
#define _SSTSBUILDER_H

#include "ABR.h"
#include "udpsender.h"
#include "AbrCommon.h"
#include "Primitive.h"

#include <assert.h>
#include <fcntl.h>

#ifdef _WIN32
#include <Windows.h>
#else
#include <unistd.h>
#include <semaphore.h>
#include <sys/time.h>
#endif
#include <stdio.h>
#include <stdlib.h>


class SSTSBuilder {
    static const int64_t BITS_30_TO_32;
    static const int64_t SHIFT_B32_TO_B3;
    static const int64_t BITS_15_TO_29;
    static const int64_t SHIFT_B29_TO_B15;
    static const int64_t BITS_0_TO_14;

    struct {
        int64_t        pts;
        size_t        length;
    } a_table[1024];

    struct {
        int64_t        pts;
        int64_t        dts;
        size_t        length;
        /* dts oneday? */
    } v_table[1024];

    uint8_t a_buffer[256 * 1024];
    uint8_t v_buffer[16 * 1024 * 1024];
    Primitive<off_t, 0> a_ptr;
    Primitive<off_t, 0> v_ptr;
    Primitive<off_t, 0> a_idx;
    Primitive<off_t, 0> v_idx;
    Primitive<int> a_cc;
    Primitive<int> v_cc;

    Primitive<ABR_RENDER_TYPE, ABR_RENDER_TYPE_STOP> f_renderType;

    Primitive<int64_t> firstDisplayPts;

    // Trickmode in progress flag
    Primitive<bool, false> ss_trickmode;
public:
    SSTSBuilder() {
        LOG_LOW("In SSTSBuilder ctor");
    }

    void ss_flushContent();
    void ss_turnToTS(const ABR_PES *const pes, FILE* dumpFile, int videoId, int audioId, uint8_t videoStreamType, uint8_t audioStreamType, UDP_SENDER_INFO udpSocket);
    void ss_updateRendering(ABR_RENDER_TYPE renderType);

private:
    void drop_oldest_audio_locked(const char* why);
    int tswrite(uint8_t* source, int len, int64_t pts, int64_t dts, int pid, uint8_t stream_id, int cc, int want_pcr, FILE* dumpFile, UDP_SENDER_INFO udpSocket);
    int crc(const unsigned char *section, int length);
    void tsheader(FILE* dumpFile, UDP_SENDER_INFO udpSocket, uint8_t videoStreamType, uint8_t audioStreamType);
};

#endif  // #ifndef _SSTSBUILDER_H


