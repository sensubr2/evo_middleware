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
CDI header file for the analogue output stage device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AVOUTPUTCOMMON_H__
#define __NDS_CDI_AVOUTPUTCOMMON_H__

#include <cdi_stdint.h>

/* Definitions and types. */
/* VBI DataType definitions. */

/* Obsolete:
   The following definitions for VBI DataType (VBI_DATA_TYPE_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VBI_DATA_TYPE_NONE             (0x00000000U)
#define VBI_DATA_TYPE_WSS              (0x00000001U)
#define VBI_DATA_TYPE_VPS              (0x00000002U)
#define VBI_DATA_TYPE_CGMS             (0x00000004U)
#define VBI_DATA_TYPE_MACROVISION      (0x00000008U)
#define VBI_DATA_TYPE_CC               (0x00000010U)
#define VBI_DATA_TYPE_RAW              (0x00000020U)
#define VBI_DATA_TYPE_TTX              (0x00000040U)
#define VBI_DATA_TYPE_CEA805A_TYPEB    (0x00000080U)

/* Teletext Standard definitions. */

/* Obsolete:
   The following definitions for Teletext Standard (VBI_TTX_STANDARD_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define VBI_TTX_STANDARD_A    (0x00000001U)
#define VBI_TTX_STANDARD_B    (0x00000002U)
#define VBI_TTX_STANDARD_C    (0x00000004U)
#define VBI_TTX_STANDARD_D    (0x00000008U)

/* VBICaps structure */

/* Obsolete:
   The following definition for VBICaps is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VBICaps_cdi
{
    uint32_t  vbiInsertionLatency;
    uint32_t  vbiDataTypes;
    uint32_t  teletextStandards;
} VBICaps;

/* VBIControl structure */

/* Obsolete:
   The following definition for VBIControl is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VBIControl_cdi
{
    uint32_t  type;
    uint32_t  control;
} VBIControl;

/* VBIData structure */

/* Obsolete:
   The following definition for VBIData is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct VBIData_cdi
{
    uint32_t  type;
    uint32_t  line;
    uint32_t  length;
    uint8_t   *data;
} VBIData;

/* Macrovision Version definitions. */
#define MACROVISION_VERSION_6_1      (0x00U)
#define MACROVISION_VERSION_7_01     (0x01U)
#define MACROVISION_VERSION_7_1      (0x02U)
#define MACROVISION_NOT_SUPPORTED    (0xFFU)

/* MacrovisionWaveform structure */
typedef struct MacrovisionWaveform_cdi
{
    uint8_t  version;
    uint8_t  length;
    uint8_t  *data;
} MacrovisionWaveform;

#endif
/* End of File. */
