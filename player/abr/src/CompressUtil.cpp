// Copyright (c) 2020 Synamedia. All rights reserved.

#include "CompressUtil.h"

#ifdef ABR_ENABLE_COMPRESS_UTIL

#include "zlib.h"
#include "PortableObjects.h"

namespace abr {

unsigned long compressArray(const char *source, unsigned long sourceSize, const char* dest, unsigned long destSize)
{
    z_stream z;
    z.zalloc = Z_NULL;
    z.zfree = Z_NULL;
    z.opaque = Z_NULL;

    z.avail_in = static_cast<unsigned int>(sourceSize);
    z.next_in = (Bytef *)source;

    z.avail_out = static_cast<unsigned int>(destSize);
    z.next_out = (Bytef *)dest;
    z.total_out = 0;

    deflateInit(&z, Z_BEST_COMPRESSION);
    deflate(&z, Z_FINISH);
    deflateEnd(&z);

    return static_cast<unsigned long>(z.total_out);
}

unsigned long compressVector(const porting::vector<char> &source, porting::vector<char> &dest)
{
    dest.resize(source.size());
    size_t compressedSize = compressArray(source.data(), source.size(), dest.data(), dest.size());
    dest.resize(compressedSize);
    return compressedSize;
}

} // namespace abr

#endif // #ifdef ABR_ENABLE_COMPRESS_UTIL
