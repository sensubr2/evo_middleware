// Copyright (c) 2020 Synamedia. All rights reserved.

#ifndef COMPRESSUTIL_H
#define COMPRESSUTIL_H

#include "PortableObjects.h"

namespace abr {

#ifdef ABR_ENABLE_COMPRESS_UTIL
    /**
     * Use zlib to compress a blob of data.
     * Uses 'deflate' at max compression (slow(er)).
     *
     * @param source Pointer to array of input chars/bytes to compress
     * @param sourceSize Size of input data.
     * @param dest Point to array to hold the compressed output
     * @param destLen Size of the dest array that can be for output.
     * @returns Number of bytes of compressed data actually written.
     */
    unsigned long compressArray(const char *source, unsigned long sourceSize, const char* dest, unsigned long destSize);

    /**
     * Use zlib to compress a blob of data. Uses 'deflate' at max compression (slow(er)).
     *
     * @param source Vector of char holding input data to be compressed
     * @param dest Output vector where compressed data is written, would be resized to fit.
     * @returns Number of bytes of compressed data actually written.
     */
    unsigned long compressVector(const porting::vector<char> &source, porting::vector<char> &dest);
#endif

}

#endif
