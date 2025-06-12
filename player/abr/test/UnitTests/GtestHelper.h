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

#include "PortableObjects.h"
#include "ByteRangeUri.h"
// Gtest uses std::ostream for logging
#include <ostream>

// Define a helper function for testing abr::Uri for equality and for outputting expectation values
namespace abr {
    void PrintTo(const Uri& value, ::std::ostream* os);
    void PrintTo(const UriPair& value, ::std::ostream* os);
    void PrintTo(const ByteRange& value, ::std::ostream* os);
    void PrintTo(const ByteRangeUri& value, ::std::ostream* os);

    namespace test {
        porting::vector<char> loadDocumentFromFile(const porting::string& file_path);
    }
}

#endif // GTESTHELPER_H
