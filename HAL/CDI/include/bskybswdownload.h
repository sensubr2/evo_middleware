/*
Copyright ((c)) NDS Limited 2005-2012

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
CDI Issue 4
*/

/*
CDI compatibility header file for BSkyB SW Download device definitions.
This file is immutable. Do not edit.
*/

#ifndef __BSKYBSWDOWNLOAD_H__
#define __BSKYBSWDOWNLOAD_H__

#include <swdownload.h>

/* Definitions and Types */

#define BSKYB_SWDOWNLOAD_PARTITION_ACTIVE      (SWDOWNLOAD_PARTITION_ACTIVE)
#define BSKYB_SWDOWNLOAD_PARTITION_INACTIVE    (SWDOWNLOAD_PARTITION_INACTIVE)

#define BSKYB_SWDOWNLOAD_CAP_V0    (SWDOWNLOAD_CAP_V0)

typedef SWDownloadChunkDescriptor BSkyBSWDownloadChunkDescriptor;

typedef SWDownloadCapsEx BSkyBSWDownloadCapsEx;
typedef SWDownloadCapsV0 BSkyBSWDownloadCapsV0;

typedef SWDownloadRead BSkyBSWDownloadRead;

/* Ioctls */

#define BSKYB_SWDOWNLOAD_GET_CAPS_EX_VERSIONS  (SWDOWNLOAD_GET_CAPS_EX_VERSIONS)
#define BSKYB_SWDOWNLOAD_GET_CAPS_EX (SWDOWNLOAD_GET_CAPS_EX)
#define BSKYB_SWDOWNLOAD_READ_DATA (SWDOWNLOAD_READ_DATA)
#define BSKYB_SWDOWNLOAD_WRITE_DATA (SWDOWNLOAD_WRITE_DATA)
#define BSKYB_SWDOWNLOAD_FREE_INACTIVE (SWDOWNLOAD_FREE_INACTIVE)


#endif /* __BSKYBSWDOWNLOAD_H__ */

