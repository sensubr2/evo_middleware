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

#ifndef __POINTER_FILE_DOWNLOAD_EXPECTATION_H__
#define __POINTER_FILE_DOWNLOAD_EXPECTATION_H__

#include "Expectation.h"

namespace abr {
namespace test {

DECLARE_EXPECTATION(DownloadObjectExpectation, AbrDownloadObject) {
public:
    DownloadObjectExpectation(const std::string &requestURI);
    ~DownloadObjectExpectation();
    friend bool operator == (const DownloadObjectExpectation &l, const DownloadObjectExpectation &r);
    const char *getData() const;
    unsigned long getDataLength() const;
    void setData(const char *const data);
    void setReturnCode(const int returnCode);
    int getReturnCode() const;
    virtual std::string describe() const;
private:
    const char *m_data;
    const std::string m_requestURI;
    int m_returnCode;
};

} //namespace test
} //namespace abr

#endif //__POINTER_FILE_DOWNLOAD_EXPECTATION_H__
