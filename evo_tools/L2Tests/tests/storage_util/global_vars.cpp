/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains global variables and simple stubs needed by storage_util component for L2 testing.
 */

#include <stdint.h>
#include <stdlib.h>

/* Global variables needed by storage_util component */
extern "C" {
uint8_t f_hdmiSupport = 0;
uint8_t f_iec958Support = 0;
uint8_t f_isDolbyDecoderPresent = 0;
uint8_t f_opModeSwitching = 0;

/*
 * STORAGE API stubs - simple implementations for L2 testing
 * Note: These are declared in AppEngineCommonMock but we cannot use it due to heavy dependencies.
 * Simple stub implementations provided here for L2 testing purposes.
 */
int STORAGE_GetGeneralSettings(void* p)
{
    return 0;
}

int STORAGE_GetSATCRIndexbyDeviceId(uint8_t dev_id, uint8_t* idx)
{
    if (idx) *idx = 0;
    return 0;
}
}


