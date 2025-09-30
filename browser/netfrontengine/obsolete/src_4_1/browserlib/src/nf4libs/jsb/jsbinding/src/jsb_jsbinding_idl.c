/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <jsb/jsbinding.h>

/* jsbFInternalException */

SII_ROM jsbFInternalException nivFInternalException_cTable_NOT_IMPLEMENTED = {
    jsbFException_TYPE_INTERNALEXCEPTION,
    jsbFInternalException_NOT_IMPLEMENTED,
};

SII_ROM jsbFInternalException nivFInternalException_cTable_NEVER_CALLED = {
    jsbFException_TYPE_INTERNALEXCEPTION,
    jsbFInternalException_NEVER_CALLED,
};

SII_ROM jsbFInternalException nivFInternalException_cTable_INVALID_ARGUMENT = {
    jsbFException_TYPE_INTERNALEXCEPTION,
    jsbFInternalException_INVALID_ARGUMENT,
};
