/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/ccconfig.h>

#include <assert.h>

int
main()
{
    SII_CCCONFIG_UI8JUST UI8JUST;
    SII_CCCONFIG_SI8 SI8;
    SII_CCCONFIG_SI16 SI16;
    SII_CCCONFIG_UI16 UI16;
    SII_CCCONFIG_SI32 SI32;
    SII_CCCONFIG_UI32 UI32;

    assert(sizeof(SI16) == sizeof(UI16));
    assert(sizeof(SI32) == sizeof(UI32));
    assert(sizeof(SI8) <= sizeof(SI16));
    assert(sizeof(SI16) <= sizeof(SI32));
    assert(sizeof(UI16) <= sizeof(UI32));

    return 0;
}

