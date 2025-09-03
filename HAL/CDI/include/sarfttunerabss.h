/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 2
*/

/*
CDI header file for the tuner device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SARFTTUNERABSS_H__
#define __NDS_CDI_SARFTTUNERABSS_H__

#include <tuner.h>

/* Definitions and types. */
/* Tuner Mode definitions. */
#define TUNER_MODE_ABS_S    (TUNER_MODE_RESERVED_1)

/* TunerCapsABSS structure */
typedef struct TunerCapsABSS_cdi
{
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
    uint32_t  symbolRateMin;
    uint32_t  symbolRateMax;
    uint32_t  carrierLockTimeMax;
    uint8_t   signalStrengthMin;
    uint8_t   signalStrengthMax;
    uint8_t   numLNBConnections;
} TunerCapsABSS;

/* TunerTuneABSS structure */
typedef struct TunerTuneABSS_cdi
{
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint32_t  modulation;
    uint8_t   inversion;
} TunerTuneABSS;

/* TunerStatusABSS structure */
typedef struct TunerStatusABSS_cdi
{
    uint32_t  frequency;
    uint32_t  symbolRate;
    uint32_t  berWindow;
    uint32_t  berCount;
    uint8_t   signalStrength;
    uint8_t   inversion;
    uint8_t   signalStatus;
} TunerStatusABSS;

#endif
/* End of File. */
