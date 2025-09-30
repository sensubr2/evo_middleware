/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    iris-mw
*  Task/Module Name    :    iris-impl
*  File Name           :    iris-mpl-data-enqutils.h
*  Author              :
*  Originated          :
*
*  Description         :    Implementation of section parsing generic API's
*
*
******************************************************************************/
#ifndef __IRIS_MPL_DATA_ENQUTILS_H__
#define __IRIS_MPL_DATA_ENQUTILS_H__

#include <string.h>         /* For strcmp() */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#define BITS_TO_BYTES                         (3)
#define BITBYTE_MASK                          (7)
#define BITS_IN_BYTE                          ((uint16_t)(8))
#define BITS_IN_SHORT                         (16)
#define BYTE_OFFSET                           (256)
#define BITS_IN_THREE_NIBBLES                 (12)
#define BITS_TABLE_ID                         (8)
#define BITS_CURRENT_NEXT                     (1)
#define BITS_SECTION_SYNTAX_IND               (1)
#define BITS_RESERVED_1                       (1)
#define BITS_RESERVED_2                       (2)
#define BITS_RESERVED_3                       (3)
#define BITS_RESERVED_4                       (4)
#define BITS_RESERVED_8                       (8)
#define BITS_VERSION_NUMBER                   (5)
#define BITS_SECTION_NUMBER                   (8)
#define BITS_LAST_SECTION_NUM                 (8)
#define BITS_SECTION_LENGTH                   (12)
#define BITS_ON_ID                            (16)
#define BITS_TS_ID                            (16)

#define BYTE_MASK                             (0xFF)
#define BITS_DAI_SERVICE_TAG                  (8)

/* Section definitions */
#define LEN_CRC                               (4)
#define LEN_SEC_START                         (3)

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteBitsFromSection
 *  Description   : Retrieves a part of a byte from an array of bytes
 *
 *  Parameters    : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number
 *                  of bits processed from array
 *                  uint8_t  Number of bits to be returned
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of bits
 *                  processed from array
 *  Returns       : uint16_t The bits in the byte required
 *
 ******************************************************************************/
uint8_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteBitsFromSection(uint8_t *inbytes,
                                                        uint16_t *bits_processed,
                                                        uint8_t bits_wanted);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteFromSection
 *  Description   : Retrieves a Byte from an array of bytes
 *
 *  Parameters    : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number
 *                  of bits processed from array
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : uint8_t The uint8_t required
 *
 ******************************************************************************/
uint8_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteFromSection(uint8_t *inbytes,
                                                    uint16_t *bits_processed);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection
 *  Description   : Retrieves Three Nibbles from an array of bytes
 *
 *  Parameters    : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of bits
 *                  processed from array
 *  Returns       : uint16_t The three nibbles required
 *
 ******************************************************************************/
uint16_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection(uint8_t *inbytes,
                                                             uint16_t *bits_processed);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection
 *  Description   : Retrieves Short from an array of bytes
 *
 *  Parameters    : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number
                    of bits processed from array
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of bits
 *                  processed from array
 *  Returns       : uint16_t The Short required
 *
 ******************************************************************************/
uint16_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection(  uint8_t *inbytes,
                                                        uint16_t *bits_processed);


/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortBitsFromSection
 *  Description   : Retrieves Short from an array of bytes
 *
 *  Parameters	  : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number
 *                  of bits processed from array
 *                  uint8_t bits_wanted
 *
 *  Returns       : uint16_t The Short required
 *
 ******************************************************************************/
uint16_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortBitsFromSection(  uint8_t *inbytes,
                                                            uint16_t *bits_processed,
                                                            uint8_t bits_wanted);
#ifdef __cplusplus
    }
#endif

#endif

