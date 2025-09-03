/*
Copyright ((c)) NDS Limited 2005-2019

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 1
*/

/*
FOS header file for the system mode helper helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XSYSTEM_MODE_H__
#define __NDS_OSI_XSYSTEM_MODE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <common.h>

/* Definitions and types. */
/* System application mode definitions. */
#define XSYSTEM_APP_MODE             (0x00000001U)
#define XSYSTEM_EXTERNAL_APP_MODE    (0x00000002U)

int32_t xsystem_mode_initialize(const int priority);

int32_t xsystem_mode_terminate(void);

int32_t xsystem_mode_setmode(uint32_t systemMode);

int32_t xsystem_cdm_initialise(const int priority);

int32_t xsystem_cdm_terminate(void);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XSYSTEM_MODE_H__ */
/* End of File. */
