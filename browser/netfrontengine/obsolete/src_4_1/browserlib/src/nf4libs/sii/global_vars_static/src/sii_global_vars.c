/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/global.h>

void *gSii_Global[SII_PACKAGE_GLOBALS + 1];   /* Add 1 to avoid compile error when SII_PACKAGE_GLOBALS == 0 */

