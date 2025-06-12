/*
 *     Copyright (c) NDS Limited 2005-2010
 *
 *     P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *     The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *     NDS Limited and may not be used except in accordance with the terms
 *     of the licence that you have entered into with NDS Limited.
 *     Use of this material without an express licence from NDS Limited
 *     shall be an infringement of copyright and any other intellectual
 *     property rights that may be incorporated with this material.
  *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#ifndef __RPROF_BUFFERRW_H__
#define __RPROF_BUFFERRW_H__

#include <sys/param.h>

#if (defined(__BYTE_ORDER) && (__BYTE_ORDER == __LITTLE_ENDIAN))
#define RPROF_LITTLE_ENDIAN
#else
#define RPROF_BIG_ENDIAN
#endif


#if defined RPROF_BIG_ENDIAN

# define LOWWORD_LOWBYTE_32  3
# define LOWWORD_HIGHBYTE_32  2
# define HIGHWORD_LOWBYTE_32  1
# define HIGHWORD_HIGHBYTE_32 0
# define LOWBYTE_16    1
# define HIGHBYTE_16    0

#elif defined RPROF_LITTLE_ENDIAN

# define LOWWORD_LOWBYTE_32  0
# define LOWWORD_HIGHBYTE_32  1
# define HIGHWORD_LOWBYTE_32  2
# define HIGHWORD_HIGHBYTE_32 3
# define LOWBYTE_16    0
# define HIGHBYTE_16    1

#endif

#define RPROF_BUFFER_WRITE_VALUE8(BUFFER, VALUE) MHW_BUFFER_WRITE_8(BUFFER, VALUE)
#define RPROF_BUFFER_WRITE_VALUE16(BUFFER, VALUE) MHW_BUFFER_WRITE_16(BUFFER, VALUE) 
#define RPROF_BUFFER_WRITE_VALUE32(BUFFER, VALUE)  MHW_BUFFER_WRITE_32(BUFFER, VALUE)

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable 8 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VARIABLE       La variable contenant la valeur 8 bits a ecrire.

  \warning la variable BUFFER est automatiquement incrementee.
*/
#define MHW_BUFFER_WRITE_8(BUFFER, VARIABLE)      \
    (_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_8, VARIABLE, 8, unsigned char *)  \
     _BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_8, *(BUFFER), 8, unsigned char *) \
     (_BUFF_BYTE(BUFFER, 0) = _BUFF_VARIABLE_BYTE(VARIABLE, 0),  \
      (unsigned char *)((BUFFER) += sizeof(unsigned char))))

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable 16 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VARIABLE       La variable contenant la valeur 16 bits a ecrire.

  \warning la variable BUFFER est automatiquement incrementee de 2.
*/
#define MHW_BUFFER_WRITE_16(BUFFER, VARIABLE)        \
    (_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_16, VARIABLE, 16, unsigned char *)   \
     _BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_16, *(BUFFER), 8, unsigned char *)   \
     (_BUFF_BYTE(BUFFER, 0) = _BUFF_VARIABLE_BYTE(VARIABLE, HIGHBYTE_16), \
      _BUFF_BYTE(BUFFER, 1) = _BUFF_VARIABLE_BYTE(VARIABLE, LOWBYTE_16), \
      (unsigned char *)((BUFFER) += sizeof(unsigned short))))

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable 32 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VARIABLE       La variable contenant la valeur 32 bits a ecrire.

  \warning la variable BUFFER est automatiquement incrementee de 4.
*/
#define MHW_BUFFER_WRITE_32(BUFFER, VARIABLE)        \
    (_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_32, VARIABLE, 32, unsigned char *)   \
     _BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_32, *(BUFFER), 8, unsigned char *)   \
     (_BUFF_BYTE(BUFFER, 0) = _BUFF_VARIABLE_BYTE(VARIABLE,     \
                              HIGHWORD_HIGHBYTE_32), \
      _BUFF_BYTE(BUFFER, 1) = _BUFF_VARIABLE_BYTE(VARIABLE,     \
                              HIGHWORD_LOWBYTE_32), \
      _BUFF_BYTE(BUFFER, 2) = _BUFF_VARIABLE_BYTE(VARIABLE,     \
                              LOWWORD_HIGHBYTE_32), \
      _BUFF_BYTE(BUFFER, 3) = _BUFF_VARIABLE_BYTE(VARIABLE,     \
                              LOWWORD_LOWBYTE_32), \
      (unsigned char *)((BUFFER) += sizeof(unsigned int))))

/*!
  \hideinitializer
  \brief lit une valeur 16 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \return La valeur 16 bits lue.
  \warning la variable BUFFER est automatiquement incrementee de 2.
*/
#define RPROF_BUFFER_READ_VALUE16(BUFFER)         \
    (_BUFF_CHECK_SIZE(RPROF_BUFFER_READ_VALUE16, *(BUFFER), 8, unsigned short) \
     ((BUFFER) += sizeof(unsigned short),          \
      (unsigned short)(_BUFF_BYTE(BUFFER, -2) << 8) |       \
      (unsigned short)(_BUFF_BYTE(BUFFER, -1))))


#define _BUFF_CHECK_SIZE(MACRO, VARIABLE, NBBITS, RETURN_TYPE)

#define _BUFF_BYTE(BUFFER, BYTE)   (((unsigned char *)(BUFFER))[BYTE])

#define _BUFF_VARIABLE_BYTE(VARIABLE, BYTE) _BUFF_BYTE(&(VARIABLE), BYTE)

#endif
