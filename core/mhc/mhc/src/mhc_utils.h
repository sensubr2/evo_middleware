/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC utils header file
*  File Name           : mhc_utils.h
*  Author              : Deepa Mathew
*  Originated          : 19/12/2008
*
*  Description         :General type utilities to extract data from section
*
*
******************************************************************************/

/**************************************************************************************************
 *  INCLUDES                                                                                      *
 **************************************************************************************************/

#include <pthread.h>

#ifdef __cplusplus

extern "C" {

#endif

#ifndef _MHC_UTILS_H
#define _MHC_UTILS_H

/**************************************************************************************************
 *  TYPEDEFS AND MACROS                                                                           *
 **************************************************************************************************/

/* Bits Length */
#define MHC_BITS_CURRENT_NEXT           (1)
#define MHC_BITS_SECTION_SYNTAX_IND     (1)
#define MHC_BITS_RESERVED_2             (2)
#define MHC_BITS_RESERVED_3             (3)
#define MHC_BITS_RESERVED_4             (4)
#define MHC_BITS_VERSION_NUMBER         (5)
#define MHC_BITS_TABLE_ID               (8)
#define MHC_BITS_APPLICATION_ID         (8)
#define MHC_BITS_SECTION_NUMBER         (8)
#define MHC_BITS_LAST_SECTION_NUM       (8)
#define MHC_BITS_RESERVED_8             (8)
#define MHC_BITS_NUM_APPLICATIONS       (8)
#define MHC_BITS_COMPONENT_TAG_BIT      (1)
#define MHC_BITS_BLOCK_SIZE             (12)
#define MHC_BITS_SECTION_LENGTH         (12)
#define MHC_BITS_MODULE_ID              (16)
#define MHC_BITS_PCR_PID                (13)
#define MHC_BITS_SUBCONTAINER_ID        (16)
#define MHC_BITS_SUBCONTAINER_OFFSET    (16)
#define MHC_BITS_SUBCONTAINER_LENGTH    (16)
#define MHC_BITS_IN_BYTE                ((uint16_t)(8))
#define MHC_BITS_IN_SHORT               (16)
#define MHC_BITS_IN_THREE_NIBBLES       (12)
#define MHC_BITS_TO_BYTES               (3)
#define MHC_BITS_PID                    (13)

#define MHC_LEN_CRC                     (4) /* 4 bytes -CRC */
#define MHC_LEN_SEC_START               (3)
#define MHC_MODULE_DETAILS_LENGTH       (9) /* 9 bytes- Module-id + reserved_2 +
                                                version number + current_next +
                                                section_number +
                                                last_section_number +
                                                application_id +
                                                reserved_8 + section_num_ext */
#define MHC_BYTE_OFFSET                 (256)
#define MHC_BITBYTE_MASK                (7)
#define MHC_BYTE_MASK                   (0xFF)
#define MHC_SHIFT_4BITS                 (4)
#define MHC_LOWER_BIT_MASK              (0x01)

/* -------------------------------------------------------------------------- *
 *                         *** 32-bit Flag Macros ***                         */

/* These flag macros operate on uint32_t type flags only */

/** Set a flag(s) */
#define MHC_FLAG_SET(flag_field, flag_value)            ((flag_field) |= (uint32_t)(flag_value))

/** Clear a flag(s) */
#define MHC_FLAG_CLEAR(flag_field, flag_value)          ((flag_field) &= ~(uint32_t)(flag_value))

/** Set/Clear a flag(s) using a mask */
#define MHC_FLAG_SET_WITH_MASK(flag_field, flag_mask, flag_value) \
            ((flag_field) = ((uint32_t)(flag_field) & ~(uint32_t)(flag_mask)) | \
                            ((uint32_t)(flag_mask) & (uint32_t)(flag_value)))

/** Check if a flag is set */
#define MHC_FLAG_ISSET(flag_field, flag_value)          ( ((flag_field) & (flag_value)) != 0u )

/* MHC section header details */
typedef struct
{
    uint32_t   section_num;        /* section_num Lower 8 bits of 24 bits section
                                      number */
    uint32_t   section_num_ext;    /* section_num_ext Upper 16 bits of 24 bits
                                      section number */
    uint8_t   last_section_num;   /* last section number*/
    uint16_t  section_length;     /* length of the section*/
    uint16_t  module_id;          /* module id */
    uint8_t   app_id;             /* application id*/
    uint8_t   section_version;    /* section version*/
} MHC_INT_SECTION_HEADER;

/**************************************************************************************************
 *  External interfaces.
 **************************************************************************************************/
/* Function protoypes */
uint8_t MHC_RetrieveByteFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed );

uint16_t MHC_RetrieveThreeNibblesFromData (
            const uint8_t *     databytes,
            uint16_t *    bits_processed );

uint16_t MHC_RetrieveShortFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed );

uint8_t MHC_RetrieveByteBitsFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed,
            uint8_t       bits_wanted );

uint16_t MHC_RetrieveShortBitsFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed,
            uint8_t       bits_wanted );

uint32_t MHC_GetTimeoutFromMantissaExponent (
            uint32_t mantissa,
            uint32_t exponent );

MHC_API_STATUS MHC_GetTimeInMillisec(
                    uint32_t * time_in_ms);

void MHC_UTILS_ExtractSectionInfo(uint8_t                 *p_section,
                                  uint16_t                *p_bits_processed,
                                  MHC_INT_SECTION_HEADER  *p_section_info);

MHC_API_STATUS  MHC_UTILS_MutexCreate(int type,
                                      SYSTEMUTIL_THR_Mutex_t *p_mutex);

MHC_API_STATUS  MHC_UTILS_MutexDestroy(SYSTEMUTIL_THR_Mutex_t *p_mutex);


#endif

#ifdef __cplusplus

}

#endif

