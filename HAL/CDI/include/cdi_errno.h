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
CDI header file for CDI errno definitions inclusion.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_ERRNO_H__
#define __NDS_CDI_ERRNO_H__

/* The following header contains the platform ERRNO definitions
   that need to be defined for CDI.
   The rest of this header checks that the platform ERRNO header has been fully
   defined.
*/
#include CDI_IOCTL_DEFINITIONS

/* Smartcard reader chapter devices. */
#ifndef ECARDREMOVED
#error ECARDREMOVED not defined.
#endif

#ifndef ECARDNOTRESPONDING
#error ECARDNOTRESPONDING not defined.
#endif

/* Common Interface chapter devices. */
#ifndef EMODULEREMOVED
#error EMODULEREMOVED not defined.
#endif

#endif /* __NDS_CDI_ERRNO_H__ */
/* End of File. */
