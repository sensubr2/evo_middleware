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

#ifndef __DOWNLOAD_CYCLIC_OBJECT_EXPECTATION_H__
#define __DOWNLOAD_CYCLIC_OBJECT_EXPECTATION_H__

#include "Expectation.h"

namespace abr {
namespace test {

DECLARE_EXPECTATION(DownloadCyclicObjectExpectation, AbrDownloadCyclicObject) {
public:
    DownloadCyclicObjectExpectation(const std::string &requestURI);
    ~DownloadCyclicObjectExpectation();
    friend bool operator == (const DownloadCyclicObjectExpectation &l, const DownloadCyclicObjectExpectation &r);
    ABR_DOWNLOAD_STATUS getReturnCode() const;
    virtual std::string describe() const;
    void setEntry(const ABR_CIRCULAR_BUFFER_ENTRY &entry);
    const ABR_CIRCULAR_BUFFER_ENTRY &getEntry() const;
    void setReturnCode(const ABR_DOWNLOAD_STATUS code);
private:
    const std::string m_requestURI;
    ABR_DOWNLOAD_STATUS m_returnCode;
    ABR_CIRCULAR_BUFFER_ENTRY m_entry;
};

} //namespace test
} //namespace abr

#endif //__DOWNLOAD_CYCLIC_OBJECT_EXPECTATION_H__
