/*
 * Copyright (c) 2013: NDS Limited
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
#ifndef FILEPARSERVISITOR_H
#define FILEPARSERVISITOR_H

namespace legacy_abr {

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
namespace m3u8 {
    class M3u8FileParser;
}
#endif

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
namespace dash {
    class DashFileParser;
}
#endif

class PointerFileParser;


/**
 * Interface to be implemented for the specific visitors
 * for the FileParsers.
 */

class IFileParserVisitor{
public:
    virtual void visit(PointerFileParser& fileParser) = 0;
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
    virtual void visit(dash::DashFileParser& fileParser) = 0;
#endif
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    virtual void visit(m3u8::M3u8FileParser& fileParser)= 0;
#endif

};


}

#endif
