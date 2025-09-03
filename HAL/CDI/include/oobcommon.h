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
CDI header file for the out of band tuners device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_OOBCOMMON_H__
#define __NDS_CDI_OOBCOMMON_H__


/* Definitions and types. */
/* QPSK Mode definitions. */
#define OOB_MODULATION_SCTE55_1    (0x00000001U)
#define OOB_MODULATION_SCTE55_2    (0x00000002U)

/* Spectrum Type definitions. */
#define OOB_SPECTRUM_INVERTED        (0x01U)
#define OOB_SPECTRUM_NOT_INVERTED    (0x02U)

/* Bitrate definitions. */
#define OOB_BITRATE_256K     (0x00000001U)
#define OOB_BITRATE_1544K    (0x00000002U)
#define OOB_BITRATE_2048K    (0x00000004U)
#define OOB_BITRATE_3088K    (0x00000008U)

/* Attachment definitions. */
#define OOB_ATTACHMENT_CARD    (0x01U)
#define OOB_ATTACHMENT_STB     (0x02U)

#endif
/* End of File. */
