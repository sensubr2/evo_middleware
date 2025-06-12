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

#include "DownloadCyclicObjectExpectation.h"

namespace abr {
namespace test {

DownloadCyclicObjectExpectation::DownloadCyclicObjectExpectation(const std::string &requestURI)
: m_requestURI(requestURI)
, m_returnCode(ABR_DOWNLOAD_COMPLETE) {
}

DownloadCyclicObjectExpectation::~DownloadCyclicObjectExpectation() {
}

bool operator == (const DownloadCyclicObjectExpectation &l, const DownloadCyclicObjectExpectation &r) {
    return l.m_requestURI.compare(r.m_requestURI) == 0;
}

std::string DownloadCyclicObjectExpectation::describe() const {
    std::string r("'");//(m_data, m_data != 0 ? m_data + 4 : 0);
    r += m_requestURI;
    r += "'";
    return r;
}

void DownloadCyclicObjectExpectation::setEntry(const ABR_CIRCULAR_BUFFER_ENTRY &entry) {
    m_entry = entry;
}

void DownloadCyclicObjectExpectation::setReturnCode(const ABR_DOWNLOAD_STATUS code) {
    m_returnCode = code;
}

ABR_DOWNLOAD_STATUS DownloadCyclicObjectExpectation::getReturnCode() const {
    return m_returnCode;
}

const ABR_CIRCULAR_BUFFER_ENTRY &DownloadCyclicObjectExpectation::getEntry() const {
    return m_entry;
}

} //namespace test
} //namespace abr

