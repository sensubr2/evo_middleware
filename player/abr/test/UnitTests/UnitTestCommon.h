/*
 * Copyright (c) 2016: NDS Limited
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

#ifndef UNITTESTCOMMON_H
#define UNITTESTCOMMON_H

#include "PortableObjects.h"

#include "TSPacket.h"

#include <fstream>

// Helper functions that are common to multiple tests
namespace abr{
namespace test {

template<typename T>
bool importFragment(const char *fileName, porting::vector<T>& container) {
    std::ifstream f(fileName, std::ios::binary);
    bool loadOk = false;


    EXPECT_TRUE(f.good());
    if (f.good()) {
        f.tellg();

        f.seekg (0, std::ios::end);
        size_t length = (size_t)f.tellg();
        f.seekg (0, std::ios::beg);

        container.resize(length);
        f.read(reinterpret_cast<char *>(&container[0]), container.size());

        loadOk = true;
    }

    return loadOk;
}

void fakeTSPacket(char * pPkt,
        unsigned short pid,
        iso13818_1::PCR pcr,
        iso13818_1::PCR pts);

} // test

} // abr

#endif // UNITTESTCOMMON_H
