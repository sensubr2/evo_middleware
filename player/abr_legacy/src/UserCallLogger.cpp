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
#include "EnableLogging.h"
#ifdef ABR_ENABLE_LOGGING

#include "AbrCommon.h"
#include "UserCallLogger.h"

const char *const UserCall::m_logPrefix = "Received call";
const char *const Callback::m_logPrefix = "Making callback";

void UserCall::doLog(legacy_abr::porting::string logMessage) const {
    LOG_MILESTONE(logMessage);
}

void Callback::doLog(legacy_abr::porting::string logMessage) const {
    LOG_LOW(logMessage);
}

namespace detail {

    const legacy_abr::porting::string detail::paramToStrHelper<legacy_abr::porting::string, 0>::quote("\"");

}

/**
 * Represent a 64-bit integer type as a hex string.
 * @param v The pointer value to display as a string.
 * @return String representation of v.
 */
legacy_abr::porting::string detail::printAsHex(const legacy_abr::porting::uint64_t& v) {
    char buf[33] = { 0 };
    buf[0] = '0';
    buf[1] = 'x';

#ifdef IS_BIG_ENDIAN
    const unsigned char *vPtr = reinterpret_cast<const unsigned char *>(&v);
#else
    const unsigned char *vPtr = reinterpret_cast<const unsigned char *>(&v) + sizeof(v) -1;
#endif

    const char *hexChars = "0123456789abcdef";
    for (size_t count = 0; count < sizeof(v); ++count) {
        buf[count * 2 + 2 /* 0x */] = hexChars[(*vPtr) >> 4];
        buf[count * 2 + 3 /* 0x + upper nibble */] = hexChars[(*vPtr) & 0xF];
#ifdef IS_BIG_ENDIAN
        ++vPtr;
#else
        --vPtr;
#endif

    }

    return legacy_abr::porting::string(buf);
}


#endif // ifdef ABR_ENABLE_LOGGING
