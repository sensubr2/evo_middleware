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

#include "DownloadObjectExpectation.h"

namespace abr {
namespace test {

DownloadObjectExpectation::DownloadObjectExpectation(const std::string &requestURI) 
: m_data(0)
, m_requestURI(requestURI)
, m_returnCode(0) {
}

DownloadObjectExpectation::~DownloadObjectExpectation() {
}

bool operator == (const DownloadObjectExpectation &l, const DownloadObjectExpectation &r) {
    return ::strcmp(l.m_requestURI.c_str(), r.m_requestURI.c_str()) == 0;
}
const char *DownloadObjectExpectation::getData() const {
    return m_data;
}
unsigned long DownloadObjectExpectation::getDataLength() const {
    return m_data != 0 ? ::strlen(m_data) : 0;
}
void DownloadObjectExpectation::setData(const char *const data) {
    m_data = data;
}
void DownloadObjectExpectation::setReturnCode(const int returnCode) {
    m_returnCode = returnCode;
}
int DownloadObjectExpectation::getReturnCode() const {
    return m_returnCode;
}

std::string DownloadObjectExpectation::describe() const {
    std::string r("'");//(m_data, m_data != 0 ? m_data + 4 : 0);
    r += m_requestURI;
    r += "'";
    return r;
}

} //namespace test
} //namespace abr

