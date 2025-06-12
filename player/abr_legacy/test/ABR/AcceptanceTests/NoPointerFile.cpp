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

#include "AcceptanceTests.h"
#include "NoPointerFile.h"
#include "PointerFileDownloadInteraction.h"

namespace abr {
namespace test {

NoPointerFile singleton;

NoPointerFile::NoPointerFile()
: Sequence("No pointer file") {
}

NoPointerFile::~NoPointerFile() {
}

void NoPointerFile::record(const std::string &baseURI) {
    std::string pfPath(baseURI + "/latest.ptr");
    chain() << new PointerFileDownloadInteraction(pfPath, ABR_DOWNLOAD_OBJECT_NOT_FOUND);
}

} //namespace test
} //namespace abr

