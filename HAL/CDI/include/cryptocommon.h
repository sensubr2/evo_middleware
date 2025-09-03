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
CDI header file for the crypto devices device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CRYPTOCOMMON_H__
#define __NDS_CDI_CRYPTOCOMMON_H__

#include <cdi_stdint.h>

/* Definitions and types. */
/* Parity Definitions definitions. */
#define CM_PARITIES_NONE              (0x00U)
#define CM_PARITIES_CLEAR             (0x01U)
#define CM_PARITIES_EVEN              (0x02U)
#define CM_PARITIES_EVEN_CLEAR        (0x04U)
#define CM_PARITIES_ODD               (0x08U)
#define CM_PARITIES_ODD_CLEAR         (0x10U)
#define CM_PARITIES_ODD_EVEN          (0x20U)
#define CM_PARITIES_ODD_EVEN_CLEAR    (0x40U)

/* Algorithm Definitions definitions. */
#define CM_ALGORITHM_NONE                    (0U)
#define CM_ALGORITHM_DVB_CSA2                (100U)
#define CM_ALGORITHM_DVB_CSA2_CONFORMANCE    (101U)
#define CM_ALGORITHM_DVB_CSA3                (102U)
#define CM_ALGORITHM_CPCM_LSA_MDI_CBC        (103U)
#define CM_ALGORITHM_CPCM_LSA_MDI_RCBC       (104U)
#define CM_ALGORITHM_CPCM_LSA_MDD_CBC        (105U)
#define CM_ALGORITHM_CPCM_LSA_MDD_RCBC       (106U)
#define CM_ALGORITHM_SYNAMEDIA_AES           (107U)
#define CM_ALGORITHM_AES_ECB_CLEARTAIL       (108U)
#define CM_ALGORITHM_CIPLUS_AES              (109U)
#define CM_ALGORITHM_SCTE41_DES              (110U)
#define CM_ALGORITHM_SCTE52_DES              (111U)
#define CM_ALGORITHM_TDES_ECB_CLEARTAIL      (112U)
#define CM_ALGORITHM_MULTI2_TS               (113U)
#define CM_ALGORITHM_TDES_ECB_CTS            (114U)
#define CM_ALGORITHM_DES_ECB_CTS             (115U)
#define CM_ALGORITHM_IDSA_AES                (116U)

/* Switch definitions. */
#define CM_SWITCH_AL_THRU      (0x00000001U)
#define CM_SWITCH_BL_THRU      (0x00000002U)
#define CM_SWITCH_DL_THRU      (0x00000004U)
#define CM_SWITCH_EL_ACCEPT    (0x00000008U)
#define CM_SWITCH_AU_THRU      (0x00000010U)
#define CM_SWITCH_BU_THRU      (0x00000020U)
#define CM_SWITCH_DU_THRU      (0x00000040U)
#define CM_SWITCH_EU_ACCEPT    (0x00000080U)

/* M2M Algorithm definitions. */
#define M2M_ALGORITHM_DES_ECB_CLR_CLR        (1U)
#define M2M_ALGORITHM_DES_CBC_SCTE52_IV1     (2U)
#define M2M_ALGORITHM_DES_CBC_SCTE52_IV2     (3U)
#define M2M_ALGORITHM_DES_CBC_CLR_CLR        (4U)
#define M2M_ALGORITHM_TDES_ECB_CLR_CLR       (5U)
#define M2M_ALGORITHM_TDES_CBC_SCTE52_IV1    (6U)
#define M2M_ALGORITHM_TDES_CBC_SCTE52_IV2    (7U)
#define M2M_ALGORITHM_TDES_CBC_CLR_CLR       (8U)
#define M2M_ALGORITHM_AES_ECB_CLR_CLR        (9U)
#define M2M_ALGORITHM_AES_CBC_CTS_IV1        (10U)
#define M2M_ALGORITHM_AES_CBC_CTS_CLR        (11U)
#define M2M_ALGORITHM_AES_CBC_SCTE52_IV1     (12U)
#define M2M_ALGORITHM_AES_CBC_SCTE52_CLR     (13U)
#define M2M_ALGORITHM_AES_CBC_CLR_CLR        (14U)
#define M2M_ALGORITHM_RC4_64                 (15U)
#define M2M_ALGORITHM_AES_CTR                (16U)
#define M2M_ALGORITHM_AES_CTR64              (19U)

#endif
/* End of File. */
