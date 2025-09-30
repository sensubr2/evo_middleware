#ifndef  _MHWBUFFERRW_H_
#define  _MHWBUFFERRW_H_


/*!
  \file   MhwBufferRW.h
  \brief  Manipulation de donnees MHW_BIG_ENDIAN.
  Ce fichier presente les macros pour la conversion de donnees du format 
  MHW_BIG_ENDIAN au format machine et inversement.
  Les donnees externes (e.g. les donnees contenues dans le flux MPEG2)
  sont en general au format BIG_ENDIAN.


  \author Habib GUISSOUMA
  \date   2001-06-15


*/

/*! \addtogroup GENERIC
 * @{
 */


/*
 * Copyright (c) CANAL+ Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MH+
**  PACKAGE      : Generic
**
**  COMPOSANT    : MhwBufferRW.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwBufferRW.h,v 1.1 2006/05/03 16:07:53 lelalem Exp $
**
**  CREATION     : 29 Decembre 1997 (11:08) 
**  AUTEUR       : Denis CHOULETTE (dchoulet)
**
**  MODIFICATION : 15 Juin 2001 (14:11) 
**  PAR          : Habib GUISSOUMA (hguissou)
**
**  EVOLUTION    : 
**  $No-Log: MhwBufferRW.h,v $
**  Revision 1.1.1.1  1998/03/13 14:19:38  dchoulet
**  Creation
**
**
**  REMARQUE     :
**
**      In the following macros, VARIABLE must be a single variable of
**	the appropriate size and BUFFER must be a simple variable of type
**	pointer to char.
*/

#include	<stdlib.h>	/* For a prototype of the exit function */

#include	<MhwTypes.h>

#if	!defined (MHW_BIG_ENDIAN) && !defined(MHW_LITTLE_ENDIAN)
#error	"No BIG or LITTLE ENDIAN definition"
#endif

#if defined	MHW_BIG_ENDIAN

#	define	LOWWORD_LOWBYTE_32		3
#	define	LOWWORD_HIGHBYTE_32		2
#	define	HIGHWORD_LOWBYTE_32		1
#	define	HIGHWORD_HIGHBYTE_32	0
#	define	LOWBYTE_16				1
#	define	HIGHBYTE_16				0

#elif defined MHW_LITTLE_ENDIAN	/* ! BIG_ENDIAN */

#	define	LOWWORD_LOWBYTE_32		0
#	define	LOWWORD_HIGHBYTE_32		1
#	define	HIGHWORD_LOWBYTE_32		2
#	define	HIGHWORD_HIGHBYTE_32	3
#	define	LOWBYTE_16				0
#	define	HIGHBYTE_16				1

#endif	/* MHW_BIG_ENDIAN */

/*
 * Macros to copy in and out of memory buffers using big endian format
 */

/* Macros for inserting a constant value in a buffer */

/*!
  \hideinitializer
  \brief ecrit une valeur 8 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VALUE  valeur a ecrire.
  \warning la variable BUFFER est automatiquement incrementee.
*/
#define	MHW_BUFFER_WRITE_VALUE8(BUFFER, VALUE)							\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_VALUE8, *(BUFFER), 8, Card8 *)	\
	 (_BUFF_BYTE(BUFFER, 0) = (Card8)(VALUE),							\
	  (Card8 *)((BUFFER) += sizeof(Card8))))

/*!
  \hideinitializer
  \brief ecrit une valeur 16 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VALUE  valeur a ecrire.
  \warning la variable BUFFER est automatiquement incrementee de 2.
*/
#define	MHW_BUFFER_WRITE_VALUE16(BUFFER, VALUE)							\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_VALUE16, *(BUFFER), 8, Card8 *)	\
	 (_BUFF_BYTE(BUFFER, 0) = (Card8)((Card16)(VALUE) >> 8),			\
	  _BUFF_BYTE(BUFFER, 1) = (Card8)((Card16)(VALUE)),					\
	  (Card8 *)((BUFFER) += sizeof(Card16))))

/*!
  \hideinitializer
  \brief ecrit une valeur 32 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VALUE  valeur a ecrire.
  \warning la variable BUFFER est automatiquement incrementee de 4.
*/
#define	MHW_BUFFER_WRITE_VALUE32(BUFFER, VALUE)							\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_VALUE32, *(BUFFER), 8, Card8 *)	\
	 (_BUFF_BYTE(BUFFER, 0) = (Card8)((Card32)(VALUE) >> 24),			\
	  _BUFF_BYTE(BUFFER, 1) = (Card8)((Card32)(VALUE) >> 16),			\
	  _BUFF_BYTE(BUFFER, 2) = (Card8)((Card32)(VALUE) >> 8),			\
	  _BUFF_BYTE(BUFFER, 3) = (Card8)((Card32)(VALUE)),					\
	  (Card8 *)((BUFFER) += sizeof(Card32))))
	
/* Macros for inserting a variable's value in a buffer */

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable 8 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VARIABLE       La variable contenant la valeur 8 bits a ecrire.

  \warning la variable BUFFER est automatiquement incrementee.
*/
#define	MHW_BUFFER_WRITE_8(BUFFER, VARIABLE)						\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_8, VARIABLE, 8, Card8 *)		\
	 _BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_8, *(BUFFER), 8, Card8 *)	\
	 (_BUFF_BYTE(BUFFER, 0) = _BUFF_VARIABLE_BYTE(VARIABLE, 0),		\
	  (Card8 *)((BUFFER) += sizeof(Card8))))

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable 16 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VARIABLE       La variable contenant la valeur 16 bits a ecrire.

  \warning la variable BUFFER est automatiquement incrementee de 2.
*/
#define	MHW_BUFFER_WRITE_16(BUFFER, VARIABLE)								\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_16, VARIABLE, 16, Card8 *)			\
	 _BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_16, *(BUFFER), 8, Card8 *)			\
	 (_BUFF_BYTE(BUFFER, 0) = _BUFF_VARIABLE_BYTE(VARIABLE, HIGHBYTE_16),	\
	  _BUFF_BYTE(BUFFER, 1) = _BUFF_VARIABLE_BYTE(VARIABLE, LOWBYTE_16),	\
	  (Card8 *)((BUFFER) += sizeof(Card16))))

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable 32 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits
  \param VARIABLE       La variable contenant la valeur 32 bits a ecrire.

  \warning la variable BUFFER est automatiquement incrementee de 4.
*/
#define	MHW_BUFFER_WRITE_32(BUFFER, VARIABLE)								\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_32, VARIABLE, 32, Card8 *)			\
	 _BUFF_CHECK_SIZE(MHW_BUFFER_WRITE_32, *(BUFFER), 8, Card8 *)			\
	 (_BUFF_BYTE(BUFFER, 0) = _BUFF_VARIABLE_BYTE(VARIABLE,					\
													 HIGHWORD_HIGHBYTE_32),	\
	  _BUFF_BYTE(BUFFER, 1) = _BUFF_VARIABLE_BYTE(VARIABLE,					\
													 HIGHWORD_LOWBYTE_32),	\
	  _BUFF_BYTE(BUFFER, 2) = _BUFF_VARIABLE_BYTE(VARIABLE,					\
													 LOWWORD_HIGHBYTE_32),	\
	  _BUFF_BYTE(BUFFER, 3) = _BUFF_VARIABLE_BYTE(VARIABLE,					\
													 LOWWORD_LOWBYTE_32),	\
	  (Card8 *)((BUFFER) += sizeof(Card32))))

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable flottant 64 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param VARIABLE la variable flottant 64 bits a valoriser.
  \warning la variable BUFFER est automatiquement incrementee de 8.
*/
#ifdef DOUBLE_SWAP_DWORDS
#define	MHW_BUFFER_WRITE_DOUBLE(BUFFER, VARIABLE)										\
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[1]));	\
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[0]))
#else
#define	MHW_BUFFER_WRITE_DOUBLE(BUFFER, VARIABLE)										\
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[0])); \
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[1]))
#endif

/*!
  \hideinitializer
  \brief Ecrit le contenu d'une variable 64 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param VARIABLE la variable 64 bits a valoriser.
  \warning la variable BUFFER est automatiquement incrementee de 8.
*/
#ifdef LONG_SWAP_DWORDS
#define	MHW_BUFFER_WRITE_INT64(BUFFER, VARIABLE)											\
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[1]));	\
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[0]))
#else
#define	MHW_BUFFER_WRITE_INT64(BUFFER, VARIABLE)											\
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[0])); \
		MHW_BUFFER_WRITE_32(BUFFER, (((Int32*)&(VARIABLE))[1]))
#endif

/* Macros for reading a value from a buffer */


/*!
  \hideinitializer
  \brief lit une valeur 8 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \return La valeur 8 bits lue.
  \warning la variable BUFFER est automatiquement incrementee de 4
*/
#define	MHW_BUFFER_READ_VALUE8(BUFFER)								\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_READ_VALUE8, *(BUFFER), 8, Card8)	\
	 ((BUFFER) += sizeof(Card8),									\
	  (Card8)_BUFF_BYTE(BUFFER, -1)))

/*!
  \hideinitializer
  \brief lit une valeur 16 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \return La valeur 16 bits lue.
  \warning la variable BUFFER est automatiquement incrementee de 2.
*/
#define	MHW_BUFFER_READ_VALUE16(BUFFER)									\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_READ_VALUE16, *(BUFFER), 8, Card16)	\
	 ((BUFFER) += sizeof(Card16),										\
	  (Card16)(_BUFF_BYTE(BUFFER, -2) << 8) |							\
	  (Card16)(_BUFF_BYTE(BUFFER, -1))))

/*!
  \hideinitializer
  \brief lit une valeur 32 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \return La valeur 32 bits lue.
  \warning la variable BUFFER est automatiquement incrementee de 4.
*/
#define	MHW_BUFFER_READ_VALUE32(BUFFER)									\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_READ_VALUE32, *(BUFFER), 8, Card32)	\
	 ((BUFFER) += sizeof(Card32),										\
	  (Card32)(_BUFF_BYTE(BUFFER, -4) << 24) |							\
	  (Card32)(_BUFF_BYTE(BUFFER, -3) << 16) |							\
	  (Card32)(_BUFF_BYTE(BUFFER, -2) << 8)  |							\
	  (Card32)(_BUFF_BYTE(BUFFER, -1))))
	
/* Macros for reading a value from a buffer in a variable */
	
/*!
  \hideinitializer
  \brief lit une valeur 8 bits dans un buffer et en valorise une variable.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param VARIABLE la variable 8 bits a valoriser.
  \warning la variable BUFFER est automatiquement incrementee.
*/
#define	MHW_BUFFER_READ_8(BUFFER, VARIABLE)						\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_READ_8, VARIABLE, 8, Card8 *)	\
	 _BUFF_CHECK_SIZE(MHW_BUFFER_READ_8, *(BUFFER), 8, Card8 *)	\
	 (_BUFF_VARIABLE_BYTE(VARIABLE, 0) = _BUFF_BYTE(BUFFER, 0),	\
	  (Card8 *)((BUFFER) += sizeof(Card8))))

/*!
  \hideinitializer
  \brief lit une valeur 16 bits dans un buffer et en valorise une variable.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param VARIABLE la variable 16 bits a valoriser.
  \warning la variable BUFFER est automatiquement incrementee de 2.
*/
#define	MHW_BUFFER_READ_16(BUFFER, VARIABLE)								\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_READ_16, VARIABLE, 16, Card8 *)			\
	 _BUFF_CHECK_SIZE(MHW_BUFFER_READ_16, *(BUFFER), 8, Card8 *)			\
	 (_BUFF_VARIABLE_BYTE(VARIABLE, HIGHBYTE_16) = _BUFF_BYTE(BUFFER, 0),	\
	  _BUFF_VARIABLE_BYTE(VARIABLE, LOWBYTE_16) = _BUFF_BYTE(BUFFER, 1),	\
	  (Card8 *)((BUFFER) += sizeof(Card16))))

/*!
  \hideinitializer
  \brief lit une valeur 32 bits dans un buffer et en valorise une variable.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param VARIABLE la variable 32 bits a valoriser.
  \warning la variable BUFFER est automatiquement incrementee de 4.
*/
#define	MHW_BUFFER_READ_32(BUFFER, VARIABLE)								\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_READ_32, VARIABLE, 32, Card8 *)			\
	 _BUFF_CHECK_SIZE(MHW_BUFFER_READ_32, *(BUFFER), 8, Card8 *)			\
	 (_BUFF_VARIABLE_BYTE(VARIABLE,											\
							HIGHWORD_HIGHBYTE_32) = _BUFF_BYTE(BUFFER, 0),	\
	  _BUFF_VARIABLE_BYTE(VARIABLE,											\
							HIGHWORD_LOWBYTE_32) = _BUFF_BYTE(BUFFER, 1),	\
	  _BUFF_VARIABLE_BYTE(VARIABLE,											\
							LOWWORD_HIGHBYTE_32) = _BUFF_BYTE(BUFFER, 2),	\
	  _BUFF_VARIABLE_BYTE(VARIABLE,											\
							LOWWORD_LOWBYTE_32) = _BUFF_BYTE(BUFFER, 3),	\
	  (Card8 *)((BUFFER) += sizeof(Card32))))
	
/*!
  \hideinitializer
  \brief lit une valeur 64 bits dans un buffer et en valorise une variable.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param VARIABLE la variable 64 bits a valoriser.
  \warning la variable BUFFER est automatiquement incrementee de 8.
*/
#ifdef LONG_SWAP_DWORDS
#define	MHW_BUFFER_READ_INT64(BUFFER, VARIABLE)											\
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[1]));	\
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[0]))
#else
#define	MHW_BUFFER_READ_INT64(BUFFER, VARIABLE)											\
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[0])); \
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[1]))
#endif

/*!
  \hideinitializer
  \brief lit un flottant 64 bits dans un buffer et en valorise une variable.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param VARIABLE la variable flottant 64 bits a valoriser.
  \warning la variable BUFFER est automatiquement incrementee de 8.
*/
#ifdef DOUBLE_SWAP_DWORDS
#define	MHW_BUFFER_READ_DOUBLE(BUFFER, VARIABLE)										\
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[1]));	\
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[0]))
#else
#define	MHW_BUFFER_READ_DOUBLE(BUFFER, VARIABLE)										\
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[0])); \
		MHW_BUFFER_READ_32(BUFFER, (((Int32*)&(VARIABLE))[1]))
#endif


/* Macros for skipping values in a buffer */

/*!
  \hideinitializer
  \brief ignore un certain nombre de valeurs 8 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param COUNT nombre de valeurs a ignorer.
*/
#define	MHW_BUFFER_SKIP_8(BUFFER, COUNT)						\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_SKIP_8, *(BUFFER), 8, Card8 *)	\
	 (Card8 *)((BUFFER) += (Int32)sizeof(Card8) * (COUNT)))

/*!
  \hideinitializer
  \brief ignore un certain nombre de valeurs 16 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param COUNT nombre de valeurs a ignorer.
*/
#define	MHW_BUFFER_SKIP_16(BUFFER, COUNT)							\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_SKIP_16, *(BUFFER), 8, Card8 *)	\
	 (Card8 *)((BUFFER) += (Int32)sizeof(Card16) * (COUNT)))

/*!
  \hideinitializer
  \brief ignore un certain nombre de valeurs 32 bits dans un buffer.

  \param BUFFER variable de type pointeur sur 8 bits.
  \param COUNT nombre de valeurs a ignorer.
*/
#define	MHW_BUFFER_SKIP_32(BUFFER, COUNT)							\
	(_BUFF_CHECK_SIZE(MHW_BUFFER_SKIP_32, *(BUFFER), 8, Card8 *)	\
	 (Card8 *)((BUFFER) += (Int32)sizeof(Card32) * (COUNT)))

/*
 * Macros to get a MHW_BIG_ENDIAN value
 */

#ifdef	MHW_BIG_ENDIAN

#	define	MHW_BIG_ENDIAN_8(VARIABLE)						\
	(_BUFF_CHECK_SIZE(MHW_BIG_ENDIAN_8, VARIABLE, 8, Card8)	\
	 ((Card8)(VARIABLE)))

#	define	MHW_BIG_ENDIAN_16(VARIABLE)							\
	(_BUFF_CHECK_SIZE(MHW_BIG_ENDIAN_16, VARIABLE, 16, Card16)	\
	 ((Card16)(VARIABLE)))

#	define	MHW_BIG_ENDIAN_32(VARIABLE)							\
	(_BUFF_CHECK_SIZE(MHW_BIG_ENDIAN_32, VARIABLE, 32, Card32)	\
	 ((Card32)(VARIABLE)))

#	define	MHW_BIG_ENDIAN_VALUE8(VALUE)	((Card8)(VALUE))
#	define	MHW_BIG_ENDIAN_VALUE16(VALUE)	((Card16)(VALUE))
#	define	MHW_BIG_ENDIAN_VALUE32(VALUE)	((Card32)(VALUE))

#else	/* ! MHW_BIG_ENDIAN (i.e. MHW_LITTLE_ENDIAN) */

#	define	MHW_BIG_ENDIAN_8(VARIABLE)						\
	(_BUFF_CHECK_SIZE(MHW_BIG_ENDIAN_8, VARIABLE, 8, Card8)	\
	 ((Card8)(VARIABLE)))

#	define	MHW_BIG_ENDIAN_16(VARIABLE)							\
	(_BUFF_CHECK_SIZE(MHW_BIG_ENDIAN_16, VARIABLE, 16, Card16)	\
	 ((Card16)(_BUFF_VARIABLE_BYTE(VARIABLE, 1)) |				\
	  (Card16)(_BUFF_VARIABLE_BYTE(VARIABLE, 0) << 8)))

#	define	MHW_BIG_ENDIAN_32(VARIABLE)							\
	(_BUFF_CHECK_SIZE(MHW_BIG_ENDIAN_32, VARIABLE, 32, Card32)	\
	 ((Card32)(_BUFF_VARIABLE_BYTE(VARIABLE, 3)) |				\
	  (Card32)(_BUFF_VARIABLE_BYTE(VARIABLE, 2) << 8) |			\
	  (Card32)(_BUFF_VARIABLE_BYTE(VARIABLE, 1) << 16) |		\
	  (Card32)(_BUFF_VARIABLE_BYTE(VARIABLE, 0) << 24)))

#	define	MHW_BIG_ENDIAN_VALUE8(VALUE)	((Card8)(VALUE))

#	define	MHW_BIG_ENDIAN_VALUE16(VALUE)	\
	(( ((Card16)(VALUE) >> 8) & 0xFF ) | \
	 ( ((Card16)(VALUE) & 0xFF) << 8 ))

#	define	MHW_BIG_ENDIAN_VALUE32(VALUE)	\
	( (Card32)MHW_BIG_ENDIAN_VALUE16( ((Card32)(VALUE) >> 16) & 0xFFFF ) | \
	  ((Card32)MHW_BIG_ENDIAN_VALUE16( (Card32)(VALUE) & 0xFFFF ) << 16) )

#endif	/* MHW_BIG_ENDIAN */

/*
 * The following macros are used internally by the previous ones
 * You should not use them directly.
 */

#ifdef	DEBUG

#	define	_BUFF_CHECK_SIZE(MACRO, VARIABLE, NBBITS, RETURN_TYPE) \
	(sizeof(VARIABLE)*8 != NBBITS) ? \
	(PERROR(0, ERR_UNKNOWN, \
			(#MACRO " : Invalid %d bits variable '%s' (expected %d bits)\n", \
			 sizeof(VARIABLE)*8, #VARIABLE, NBBITS)), \
	 exit(0), (RETURN_TYPE)(Card32)NULL) :

#else	/* DEBUG */
#	define	_BUFF_CHECK_SIZE(MACRO, VARIABLE, NBBITS, RETURN_TYPE)
#endif	/* DEBUG */

#define	_BUFF_BYTE(BUFFER, BYTE)			(((Card8 *)(BUFFER))[BYTE])
#define	_BUFF_VARIABLE_BYTE(VARIABLE, BYTE)	_BUFF_BYTE(&(VARIABLE), BYTE)


/*
  @}
*/

/*! 
  \defgroup BUFFERRW MHW_LITTLE_ENDIAN data manipulation
*/
/*!
  \defgroup WRITING_MACROS Writing macros
  \ingroup BUFFERRW
  \li \ref 	MHW_BUFFER_WRITE_VALUE8
  \li \ref 	MHW_BUFFER_WRITE_VALUE16
  \li \ref 	MHW_BUFFER_WRITE_VALUE32
  \li \ref 	MHW_BUFFER_WRITE_8
  \li \ref 	MHW_BUFFER_WRITE_16
  \li \ref 	MHW_BUFFER_WRITE_32
*/
/*!
  \defgroup READING_MACROS Reading macros
  \ingroup BUFFERRW
  \li \ref MHW_BUFFER_READ_VALUE8
  \li \ref MHW_BUFFER_READ_VALUE16
  \li \ref MHW_BUFFER_READ_VALUE32
  \li \ref MHW_BUFFER_READ_8
  \li \ref MHW_BUFFER_READ_16
  \li \ref MHW_BUFFER_READ_32
*/

/*!
  \defgroup SKIPPING_MACROS Skipping macros
  \ingroup BUFFERRW
  \li \ref MHW_BUFFER_SKIP_8
  \li \ref MHW_BUFFER_SKIP_16
  \li \ref MHW_BUFFER_SKIP_32
*/



#endif /*_MHWBUFFERRW_H_*/
