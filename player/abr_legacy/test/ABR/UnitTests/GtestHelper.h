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
#ifndef GTESTHELPER_H
#define GTESTHELPER_H

#include "gtest/gtest.h"
#include "PortableObjects.h"

// Define a helper function for testing porting::strings for equality and for logging expectation values
// without this you get an error about the inaccessiblity of vector iterator
#ifdef ABR_NO_STL
namespace abr {
    namespace porting {
        void PrintTo(const string& value, ::std::ostream* os);
    }
}
#endif

#endif // GTESTHELPER_H
