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
#ifndef BINARYPOINTERFILEPARSER_H
#define BINARYPOINTERFILEPARSER_H

#include "AbrCommon.h"
#include "BpfStructures.h"
#include "Primitive.h"

namespace legacy_abr {

class AssetDetail;

/**
 * Parses a binary pointer file and provides an asset detail structure.
 */
class BinaryPointerFileParser {
public:
    /**
     * Parses the provided binary content as a binary pointer file.
     * @param contents The contents to parse.
     */
    explicit BinaryPointerFileParser(const porting::vector<char> &contents);

    /**
     * Returns an asset detail structure if the parser successfully parsed
     * the provided content as a binary pointer file.
     * @return The asset detail query interface, or null on parser errors.
     */
    porting::auto_ptr<AssetDetail> getAssetDetail() const;
    
    /**
     * Return a shared pointer to the binary metadata
     * @return a shared pointer to the binary metadata
     */ 
    porting::shared_ptr<binary_pointer_file::Type> getBinaryPointerFileStruct() const;
    
private:
    
    /** The binary pointer file structure we'll store parsed content in. */
    porting::shared_ptr<binary_pointer_file::Type> m_binaryPointerFile;
    
    /** A flag to indicate if the parsing was successful. */
    Primitive<bool> m_parseOk;

};

} // namespace legacy_abr

#endif
