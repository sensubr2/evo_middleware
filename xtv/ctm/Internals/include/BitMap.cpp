#pragma once
#include <string.h>

namespace NDS_NS {

    template <int Size>
    BitMap<Size>::BitMap() {
        memset(bits_, 0, BYTE_COUNT);
    }

    template <int Size>
    int BitMap<Size>::getZeroBit() const {
        int i;
        for(i = 0; i < BYTE_COUNT && (255 == bits_[i]) ; i++);

        if (BYTE_COUNT == i) return -1;

        int j;
        unsigned char b;
        for(j = 0, b = bits_[i]; j < 8; j++, b >>= 1) {
            if (~b & 1) break; // right bit is zero
        }

        int retVal = 8*i + j;
        return (retVal < Size) ? retVal : -1;
    }

    template <int Size>
    inline bool BitMap<Size>::idxToByteAndMask(int bitIdx, int& byteIdx, unsigned char& mask) {
        if (bitIdx < 0 || bitIdx >= Size) return false;
        byteIdx = bitIdx >> 3;
        mask = 1 << (bitIdx & 7);
        return true;
    }

    template <int Size>
    bool BitMap<Size>::getBit(int idx) const {
        int byteIdx;
        unsigned char mask;
        if (!idxToByteAndMask(idx, byteIdx, mask)) return false;
        return (bits_[byteIdx] & mask) != 0;
    }

    template <int Size>
    void BitMap<Size>::setBit(int idx, bool value) {
        int byteIdx;
        unsigned char mask;
        if (!idxToByteAndMask(idx, byteIdx, mask)) return;
        if (value)
            bits_[byteIdx] |= mask;
        else
            bits_[byteIdx] &= ~mask;
    }

    template <int Size>
    const unsigned char* BitMap<Size>::getBits() const {
        return bits_;
    }

}
