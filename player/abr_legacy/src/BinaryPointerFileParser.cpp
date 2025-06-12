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
#include "BinaryPointerFileParser.h"

#include "BinaryPointerFileAssetDetail.h"
#include "BinaryPointerFileDecodingProfile.h"
#include "BitstreamBuffer.h"
#include "BitstreamParser.h"
#include "BitstreamOptionalValue.h"
#include "BitstreamTypes.h"
#include "BpfStructures.h"
#include "EmptyDecodingProfile.h"

namespace legacy_abr {

BinaryPointerFileParser::BinaryPointerFileParser(const porting::vector<char> &contents) {
    bitstream::BitstreamParser<bitstream::BitstreamBuffer<const char*> > parser(bitstream::make_buffer(contents));

    m_binaryPointerFile.reset(new binary_pointer_file::Type());
    BinaryPointerFileDecodingProfile decodingProfile;    
    m_parseOk = parser.parseAll(*m_binaryPointerFile.get(), decodingProfile);
}

porting::auto_ptr<AssetDetail> BinaryPointerFileParser::getAssetDetail() const {
    return porting::auto_ptr <AssetDetail> (m_parseOk ? new BinaryPointerFileAssetDetail (m_binaryPointerFile) : 0);
}

porting::shared_ptr<binary_pointer_file::Type> BinaryPointerFileParser::getBinaryPointerFileStruct() const {
    return m_binaryPointerFile; 
}

} // namespace legacy_abr
