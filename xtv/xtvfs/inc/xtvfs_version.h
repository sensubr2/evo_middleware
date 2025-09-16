/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
 
    Project:		XTV 
	Module:			XTVFS
	File:			xtvfs_version.h
 
	Description:	XTVFS version string
\*****************************************************************************/

#ifndef _XTVFS_VERSION_H_
#define _XTVFS_VERSION_H_

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XTVFS version string */
#define XTVFS_VERSION "21.0.47"

#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
#define XTVFS_VERSION_EXT XTVFS_VERSION"-3TB"
#else
#define XTVFS_VERSION_EXT XTVFS_VERSION
#endif

#endif /* _XTVFS_VERSION_H_ */
