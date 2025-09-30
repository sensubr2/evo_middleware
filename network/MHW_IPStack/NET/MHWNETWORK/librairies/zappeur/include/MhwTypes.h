#ifndef  _MHWTYPES_H_
#define  _MHWTYPES_H_
/*!
  \file   MhwTypes.h
  \brief  generic types definition.

  \author Habib GUISSOUMA
  \date   2001-06-14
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
**  PACKAGE      : include
**
**  COMPOSANT    : MhwTypes.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwTypes.h,v 1.2 2006/09/28 12:45:08 lelalem Exp $
**
**  CREATION     : 29 Decembre 1997 (11:08) 
**  AUTEUR       : Denis CHOULETTE (dchoulet)
**
**  MODIFICATION : 21 Septembre 2006 (10:08) 
**  PAR          : Jean-Francois BERTRAND (jfbertra)
**
**  EVOLUTION    : 
**  $No-Log: MhwTypes.h,v $
**  Revision 1.2  1998/08/27 10:21:08  dchoulet
**  Dli changed.
**  Long long added.
**
**  Revision 1.1.1.1  1998/03/13 14:19:37  dchoulet
**  Creation
**
**
**  REMARQUE     :
**
*/

#include    <MhwGeneric.h>

#if defined ST20TP4
#   define  TARGET  target_st20tp4
#endif

#if defined ST40
#   define  TARGET  target_st40
#endif

#ifndef TARGET
#   define  TARGET  target_sparc
#endif

#if (TARGET == target_i386 )

#    define TARGET_SIMULATION
#    define MHW_LITTLE_ENDIAN 

#    undef  LONG_DOUBLE_ALIGNED

#    define DOUBLE_SWAP_DWORDS
#    define LONG_SWAP_DWORDS

#    define MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE __inline__

     typedef signed char		Int8;
     typedef signed short		Int16;
     typedef signed int			Int32;

     typedef unsigned char		Card8;
     typedef unsigned short		Card16;
     typedef unsigned int		Card32;
#    define HAS_LONG_LONG
     typedef signed long long    Int64;
     typedef unsigned long long	Card64;
     typedef float				Float32;
     typedef double				Float64;


#elif     TARGET == target_sparc

#   define TARGET_SIMULATION /* Sparc is considered as a simulation target */
#   define  MHW_BIG_ENDIAN

#   define  HAS_LONG_LONG
#   define  LONG_DOUBLE_ALIGNED
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

/*!
  \hideinitializer
  \brief Utilise pour eviter les warnings de compilation lorsqu'une variable
         est consciemment inutilisee.

  \param VARIABLE       la variable inutilisee.
*/
#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE __inline__

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef signed long long	Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
	typedef unsigned long long	Card64;

	typedef float				Float32;
	typedef double				Float64;

#elif (TARGET == target_win32 ) || (TARGET == target_i386_VCC) 
/* targets under win32 is a simulation target */
#    define TARGET_SIMULATION

/* target target_i386_VCC is deprecated, will be replaced with target_win32 */
#    undef MHW_LITTLE_ENDIAN
#    define MHW_LITTLE_ENDIAN 1234

#	undef	LONG_DOUBLE_ALIGNED

#	define  DOUBLE_SWAP_DWORDS
#    define  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
    typedef unsigned int		Card32;

#   define HAS_LONG_LONG
#ifdef CROSSNT
	typedef signed long long	Int64;
	typedef unsigned long long	Card64;
#else
	typedef signed __int64  	Int64;
	typedef unsigned __int64   Card64;
#endif
	typedef float				Float32;
	typedef double				Float64;

#elif TARGET == target_mcf5206

#   undef  MHW_BIG_ENDIAN
#   undef  MHW_LITTLE_ENDIAN
#   define MHW_LITTLE_ENDIAN

#	undef	HAS_LONG_LONG

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};


#elif (TARGET == target_st20 ||TARGET == target_st20tp4||TARGET == target_st20tp4_dcu_1_8||TARGET == target_st20tp4_dcu_1_9)

#	define	MHW_LITTLE_ENDIAN

#	undef	HAS_LONG_LONG
#	undef	LONG_DOUBLE_ALIGNED

#	define  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS
#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE __inline

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#elif (TARGET == target_st40 || TARGET == target_st40_18b || TARGET == target_st40_18p1)

#   define	MHW_LITTLE_ENDIAN

#   define	HAS_LONG_LONG
#   define	LONG_DOUBLE_ALIGNED

#   define  DOUBLE_SWAP_DWORDS
#   define  LONG_SWAP_DWORDS
#   define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE __inline__

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef signed long long	Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
	typedef unsigned long long	Card64;

	typedef float				Float32;
	typedef double				Float64;

#elif TARGET == target_mcf5206

#	define	MHW_BIG_ENDIAN

#	undef	HAS_LONG_LONG
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#elif (TARGET == target_mcf5307) || (TARGET == target_mcf5407 ) || (TARGET == target_mcf5407_3g )

#	define	MHW_BIG_ENDIAN

#	undef	HAS_LONG_LONG
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#elif TARGET == target_av7110

#	define	MHW_BIG_ENDIAN

#	undef	HAS_LONG_LONG
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#elif (TARGET == target_r3900) 

#	define	MHW_BIG_ENDIAN

#	undef	HAS_LONG_LONG
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#elif (TARGET == target_r4100)

#       define  MHW_BIG_ENDIAN

#       define   HAS_LONG_LONG
#       undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#       define  MHW_UNUSED_VARIABLE(VARIABLE)   (void)(VARIABLE)
#define MHWINLINE

        typedef signed char         Int8;
        typedef signed short        Int16;
        typedef signed int          Int32;
        typedef signed long long    Int64;

        typedef unsigned char       Card8;
        typedef unsigned short      Card16;
        typedef unsigned int        Card32;
        typedef unsigned long long  Card64;

        typedef float               Float32;
        typedef double              Float64;

#elif TARGET == target_arm16

#	define	MHW_BIG_ENDIAN

#	undef	HAS_LONG_LONG
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef	signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef	struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef	float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#elif TARGET == target_arm2_5_1
#	define	MHW_LITTLE_ENDIAN
#   define	HAS_LONG_LONG
#   undef  DOUBLE_SWAP_DWORDS
#   define  LONG_SWAP_DWORDS
#   define	LONG_DOUBLE_ALIGNED

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE __inline

	typedef signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef signed long long	Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
	typedef unsigned long long	Card64;

	typedef float				Float32;
	typedef double				Float64;

#elif ( (TARGET == target_arm32) || (TARGET == target_arm920) )

#	define	MHW_BIG_ENDIAN

#	undef	HAS_LONG_LONG
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef	signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef	struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef	float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#elif ( (TARGET == target_ppc405) || (TARGET == target_ppc403) )

#       define  MHW_BIG_ENDIAN

#       define  HAS_LONG_LONG
#       undef   DOUBLE_SWAP_DWORDS
#    	undef   LONG_SWAP_DWORDS

#       define  MHW_UNUSED_VARIABLE(VARIABLE)   (void)(VARIABLE)
#define MHWINLINE

        typedef signed char             Int8;
        typedef signed short            Int16;
        typedef signed int              Int32;
        typedef signed long long        Int64;

        typedef unsigned char           Card8;
        typedef unsigned short          Card16;
        typedef unsigned int            Card32;
        typedef unsigned long long      Card64;

        typedef float                   Float32;
        typedef double                  Float64;



#elif TARGET == target_68340

#	define	MHW_BIG_ENDIAN

#	undef	HAS_LONG_LONG
#	undef  DOUBLE_SWAP_DWORDS
#    undef  LONG_SWAP_DWORDS

#	define	MHW_UNUSED_VARIABLE(VARIABLE)	(void)(VARIABLE)
#define MHWINLINE

	typedef	signed char			Int8;
	typedef signed short		Int16;
	typedef signed int			Int32;
	typedef	struct _Int64		Int64;

	typedef unsigned char		Card8;
	typedef unsigned short		Card16;
	typedef unsigned int		Card32;
  typedef struct _Card64		Card64;

	typedef	float				Float32;
	typedef double				Float64;

	struct _Int64
	{
		Int32	high;
		Card32	low;
	};
	struct _Card64
	{
		Card32	high;
		Card32	low;
	};

#else	/* TARGET == ... */

#	error	"Unknown TARGET"

#	define		Int8	Unknown_type_for_target
#	define		Int16	Unknown_type_for_target
#	define		Int32	Unknown_type_for_target
#	define		Int64	Unknown_type_for_target

#	define		Card8	Unknown_type_for_target
#	define		Card16	Unknown_type_for_target
#	define		Card32	Unknown_type_for_target

#	define		Float32 Unknown_type_for_target
#	define		Float64 Unknown_type_for_target

#endif	/* TARGET == target_sparc */

typedef int				Int;	/* Do not assume more than 16 bits */
typedef unsigned int	Card;	/* Do not assume more than 16 bits */

/* Derived arithmetic types */

typedef Int8				Byte;

typedef Card16				Unicode;

#ifdef	Bool
#	undef	Bool
#endif	/* Bool */
typedef Card8				Bool;

/* Basic character types */

typedef char				Char;
typedef signed char			SChar;
typedef unsigned char		UChar;

/* The folowing types are for compatibility with OLD WEB DEFINES */
typedef unsigned char           Bit8;
typedef unsigned short int      Bit16;
typedef unsigned long int       Bit32;
typedef Char					*String;
typedef unsigned char			Boolean;

/* Other basic types */

#if TARGET != target_arm16
    typedef void				Void;
    typedef Void(*VoidFunction)(Void);
#define FUNCTION_NULL (VoidFunction)0;
#else
#   define Void void
#endif

/* Some defines and macros */

#ifndef NULL
/*#	undef	NULL */
#	define	NULL	((void *)0)
#endif

#ifndef FALSE
#	define	FALSE	0
#else
#	if FALSE != 0
#		error bad value for TRUE
#	endif
#endif

#ifndef TRUE
#	define	TRUE	1
#else
#	if TRUE != 1
#		error bad value for TRUE
#	endif
#endif

/* The following types are for OLD WEB define compatibility */
#ifndef False
#define False  					0
#endif

#ifndef True
#define True  					1
#endif

#define IS_NULL(POINTER)	((void *)(POINTER) == NULL)

/* HL (07/07/1999): Add encoding type */
#define CHAR_ENCODING_UNICODE 1
#define CHAR_ENCODING_JIS 2
#define CHAR_ENCODING_GB2312 3


/*!
  \typedef signed char Int8
  \brief Entier signe 8 bits.
*//*!
  \typedef Int16
  \brief Entier signe 16 bits.
*//*!
  \typedef Int32
  \brief Entier signe 32 bits.
*//*!
  \typedef Int64
  \brief Entier signe 64 bits.
  ( see the \ref INT64MACROS section for operations on this type. )
*//*!
  \typedef Card8
  \brief Entier non signe 8 bits.
*//*!
  \typedef Card16
  \brief Entier non signe 16 bits.
*//*!
  \typedef Card32
  \brief Entier non signe 32 bits.
*//*!
  \typedef Card64
  \brief Entier non signe 64 bits.
*//*!
  \typedef Float32
  \brief Flottant simple precision (32 bits).
  ( see the \ref FLOATMACROS section for operations on this type. )
*//*!
  \typedef Float64
  \brief Flottant simple precision (64 bits).
  ( see the \ref FLOATMACROS section for operations on this type. )
*//*!
  \typedef Int8 Byte
  \brief equivalent du type 'byte' de java
*//*!
  \typedef Card16 Unicode
  \brief equivalent du type 'char' de java
*//*!
  \typedef Card8 Bool
  \brief equivalent du type 'boolean' de java
*/

/*!
  \defgroup MHW_TYPES_DEFINITIONS Basic types.
  \li \ref Int8
  \li \ref Int16
  \li \ref Int32
  \li \ref Int64
  \li \ref Card8
  \li \ref Card16
  \li \ref Card32
  \li \ref Card64
  \li \ref Float32
  \li \ref Float64
  \li \ref Byte
  \li \ref Bool
  \li \ref Unicode
*/

/*
  @}
*/

#endif /*_MHWTYPES_H_*/
