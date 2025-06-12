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
#ifndef BINARYPOINTERFILETEST_H
#define BINARYPOINTERFILETEST_H

#include "AbrCommon.h"
#include "BinaryPointerFileDecodingProfile.h"
#include "BitstreamBuffer.h"
#include "BpfStructures.h"
#include "BitstreamParser.h"
#include "PortableObjects.h"
#include "gtest/gtest.h"

namespace abr {

class BinaryPointerFileTest : public ::testing::Test {
protected:
    BinaryPointerFileTest();

    binary_pointer_file::Type m_bpf;
    porting::vector<char> m_data;
    
};

} // namespace abr

#endif
