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
FOS Helper Issue 21
*/

/*
FOS header file for the user privileges helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XPRIVS_H__
#define __NDS_OSI_XPRIVS_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>

/* Definitions and types. */
/* Privilege Capability definitions. */
#define XPRIV_CAP_NETWORK       (0x00000001U)
#define XPRIV_CAP_DISK          (0x00000002U)
#define XPRIV_CAP_TIME          (0x00000004U)
#define XPRIV_CAP_SCHEDULING    (0x00000008U)
#define XPRIV_CAP_USB           (0x00000010U)
#define XPRIV_CAP_CHROOT        (0x00000020U)
#define XPRIV_CAP_POWER         (0x00000040U)
#define XPRIV_CAP_RESOURCE      (0x00000080U)

/* GroupName structure */
typedef struct GroupName_cdi
{
    char  group_name[8];
} GroupName;

/* GroupNameArg structure */
typedef struct GroupNameArg_cdi
{
    uint32_t   numGroups;
    GroupName  *groupNames;
} GroupNameArg;

int32_t xprivs_switch_user(const char * const user_name,
                           const char * const group_name);

int32_t xprivs_set_privileges(const uint32_t required_privs);

int32_t xprivs_get_privileges(uint32_t * const current_privs);

int32_t xprivs_switch_user_ex(const char * const user_name,
                              const GroupNameArg * const group_names);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XPRIVS_H__ */
/* End of File. */
