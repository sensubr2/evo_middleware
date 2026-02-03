/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains global variables and simple stubs needed by storage_util component for L2 testing.
 * This is the SINGLE DEFINITION POINT for global variables declared as extern in AppEngineClientdefMock.h
 */

#include <stdint.h>
#include <stdlib.h>

/* Include AppEngineClientdefMock.h to get type definitions for the global variables */
#include "AppEngineClientdefMock.h"

/* Global variables needed by storage_util component - SINGLE DEFINITION POINT */
extern "C" {

/* These variables are declared as extern in AppEngineClientdefMock.h and defined here */
DIGITAL_AUDIO_OUTPUT_FORMAT f_iec958Support = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
DIGITAL_AUDIO_OUTPUT_FORMAT f_hdmiSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
OPMODE_SUPPORT f_opModeSwitching = OPMODE_SWITCHABLE_NONE;
BOOLEAN f_isDolbyDecoderPresent = (BOOLEAN) FALSE;

/*
 * STORAGE API stub implementations for L2 testing
 * These provide simple default implementations for testing
 */

STATUS STORAGE_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    if (general_settings == NULL) {
        return ILLEGAL_PARAMETER;
    }
    /* Initialize with zeros for L2 testing */
    memset(general_settings, 0, sizeof(NVRAM_GENERAL_SETTINGS));
    return OK;
}

STATUS STORAGE_GetSATCRIndexbyDeviceId(_in_ UBYTE satcr_device, _out_ UBYTE *satcr_index)
{
    if (satcr_index == NULL) {
        return ILLEGAL_PARAMETER;
    }
    /* Default index for L2 testing */
    *satcr_index = 0;
    return OK;
}

}


