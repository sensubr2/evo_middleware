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
CDI Issue 25
*/

/*
CDI header file for the digital output stage device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DIGITALOUTPUT_H__
#define __NDS_CDI_DIGITALOUTPUT_H__

#include <cdi_stdint.h>

/* Definitions and types. */
/* Digital Audio Mode definitions. */
#define DIGITAL_AUDIO_MODE_IEC60958    (0x01U)
#define DIGITAL_AUDIO_MODE_IEC61937    (0x02U)

/* DigitalCPSrm structure */
typedef struct DigitalCPSrm_cdi
{
    uint32_t  length;
    uint8_t   *data;
} DigitalCPSrm;

#endif
/* End of File. */
