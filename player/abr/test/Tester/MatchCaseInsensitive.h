/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef MATCHCASEINSENSITIVE_H
#define MATCHCASEINSENSITIVE_H

#include "PortableObjects.h"

/** Predicate for matching two strings case-insensitively */
struct MatchCaseInsensitive
{
    const char* const m_target;

    MatchCaseInsensitive(const char* const target) : m_target(target) {}

    bool operator()(const abr::porting::string &value) {
        // should switch to a better function?
        return ::_stricmp(m_target, value.c_str()) == 0;
    }
};

#endif // MATCHCASEINSENSITIVE_H
