/*
Copyright ((c)) NDS Limited 2005-2017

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
FOS Helper Issue 2
*/

/*
FOS header file for the ngi power helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_NGI_POWER_H__
#define __NDS_NGI_POWER_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <nds/ngi_common.h>

/* Definitions and types. */
/* Power States definitions. */
#define NGI_POWER_STATE_ACTIVE                     (0x00000001U)
#define NGI_POWER_STATE_PASSIVE_STANDBY_SUSPEND    (0x00000002U)
#define NGI_POWER_STATE_PASSIVE_STANDBY_OFF        (0x00000004U)
#define NGI_POWER_STATE_ACTIVE_STANDBY             (0x00000008U)

typedef NGI_STATUS (*ngi_power_state_transition)(const NGIDevice * dev,
                                                 uint32_t state);

/* NGIPowerManagementVTable_v1 structure */
typedef struct NGIPowerManagementVTable_v1_cdi
{
    ngi_power_state_transition  power_state_change;
} NGIPowerManagementVTable_v1;

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_POWER_H__ */
/* End of File. */
