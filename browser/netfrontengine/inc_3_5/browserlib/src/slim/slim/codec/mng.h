/*
    mng.h
    Copyright(c) 1996-2006 ACCESS CO., LTD.
    All rights are reserved by ACCESS CO., LTD., whether the whole or
    part of the source code including any modifications.
*/

#ifndef SLIM_CODEC_MNG_H
#define SLIM_CODEC_MNG_H

SLIM_BEGIN_C_LINKAGE

struct TMNGDecoderClass_ {
    TImageDecoderClass fBase;

    /** The class-object of PNG decoder */
    TLIBPNGDecoderClass *fLIBPNGDecoderClass;

    /** The class-object of IJGJPEG decoder */
    TIJGJPEGDecoderClass *fIJGJPEGDecoderClass;
};
typedef struct TMNGDecoderClass_ TMNGDecoderClass;

SLIM_END_C_LINKAGE
#endif
