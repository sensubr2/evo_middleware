/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: xi64api.h
	64 bits API
	Poor men OO 64 bit long platform independent interface.
	Implementation is platform dependent.
\*****************************************************************************/

#ifndef _INC_XI64API
#define _INC_XI64API

#ifdef __cplusplus
extern "C" {
#endif

/*---------------------------------------------------
   General Definitions main page
   --------------------------------------------------*/
/**	@defgroup xtv_64_api XTV 64-bit manipulation API */


/** @addtogroup xtv_64_api */
/* @{ */

/*****************************************************************************/
/* 64 bit API
Poor men OO 64 bit long platform independent interface.
Implementation is platform dependent.
*/

/*  Private Implementation. Don't build on it !!! */
/** @brief Defines a 64-bit integer type. Implementation is platform-specific and should not be relied on. */
#ifdef ENABLE_LP64_SUPPORT
typedef struct _XI64{
    int DontUseIt[2]; 
} XI64;
#else
typedef struct _XI64{
	long DontUseIt[2];
} XI64;

#endif

#ifdef XBOOL64INT
#define XBOOL64 int /*!< @brief A boolean value returned by the 64-bit comparison functions. */
#else
#define XBOOL64 XBOOL  /*!< @brief A boolean value returned by the 64-bit comparison functions. */
#endif


#define XI64GR(X,Y) !(XI64GE(Y,X))   /*!< @brief returns the opposite of XI64GE() */
                                                                                                                   /* \XRPC_OFF */

/*  Public: Use it */
/*===========================================================================*/
/** @brief Assigns a new value to a 64-bit variable.
    @param[out] ptarget  Pointer to the 64-bit variable that receives a new value.
    @param[in] porigin  Pointer to the value to be placed in the 64-bit variable.
    @return void.
*/
void	XI64Set(XI64* ptarget, const XI64* porigin); 
/*==========================================================================*/

/*===========================================================================*/
/** @brief Compares two 64-bit variables.
    @param[in] ptarget  Pointer to one of the 64-bit variables to be compared.
    @param[in] porigin  Pointer to the other 64-bit variable to be compared.
    @return TRUE        if the two variables are equal.
    @return FALSE       if the two variables are not equal.
*/
XBOOL64	XI64Equal(const XI64* ptarget, const XI64* porigin); 
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the value of a 64-bit variable is greater than or equal to
 			the value of another 64-bit variable.
    @param[in] ptarget  Pointer to one of the 64-bit variables to be compared.
    @param[in] porigin  Pointer to the other 64-bit variable to be compared.
    @return TRUE        if ptarget is greater than or equal to porigin.
    @return FALSE       if ptarget is less than porigin.
*/
XBOOL64	XI64GE(const XI64* ptarget, const XI64* porigin); 
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if a 64-bit variable is equal to 0.
    @param[in] ptarget  Pointer to the 64-bit variable being checked.
    @return TRUE        if ptarget is equal to 0.
    @return FALSE       if ptarget is not equal to 0.
*/
XBOOL64	XI64Equal0(const XI64* ptarget); 
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if a 64-bit variable is negative.
    @param[in] ptarget  Pointer to the 64-bit variable being checked.
    @return TRUE        if ptarget is negative.
    @return FALSE       if if ptarget is not negative.
*/
XBOOL64	XI64Negative(const XI64* ptarget); 
/*==========================================================================*/

/*===========================================================================*/
/** @brief Converts two 32-bit variables into one 64-bit variable.
    @param[out] ptarget  Pointer to the converted 64-bit variable.
    @param[in] high  A high order signed value.
    @param[in] low  A low order unsigned value.
    @return void.
*/
void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Converts a 64-bit variable into two 32-bit variables.
    @param[in] ptarget  Pointer to the 64-bit variable to be converted.
    @param[out] phigh  Pointer to a high order signed value.
    @param[out] plow  Pointer to a low order unsigned value.
    @return void.
*/
void	XI64GetLong(const XI64* ptarget, XLONG* phigh, XULONG* plow); 
/*==========================================================================*/

/*===========================================================================*/
/** @brief Computes the sum of two 64-bit variables: *presult = *porigin + *poffset
    @param[out] presult  Pointer to the sum of porigin and poffset.
    @param[in] porigin  Pointer to one of the 64-bit variable to be added.
    @param[in] poffset  Pointer to the other 64-bit variable to be added.
    @return void.
*/
void	XI64Add(XI64* presult, const XI64* porigin, const XI64* poffset); /* *presult = *porigin + *poffset */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Subtracts the value of one 64-bit variable from the value of another
 			64-bit variable: *presult = *porigin - *poffset
    @param[out] presult  Pointer to a 64-bit variable that is the difference
 							between porigin and poffset .
    @param[in] porigin  Pointer to a 64-bit variable from which poffset is subtracted.
    @param[in] poffset  Pointer to a 64-bit variable that is subtracted from porigin.
    @return void.
*/
void	XI64Sub(XI64* presult, const XI64* porigin, const XI64* poffset); /* *presult = *porigin - *poffset */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a division of two 64-bit variables: *presult = *porigin / *poffset
    @param[out] presult  Pointer to a 64-bit variable that is the result of the division.
    @param[in] porigin  Pointer to 64-bit dividend.
    @param[in] poffset  Pointer to 64-bit divisor.
    @return void.
*/
void	XI64Div(XI64* presult, const XI64* porigin, const XI64* poffset); /* *presult = *porigin / *poffset */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a multiplication of two 64-bit variables: *presult = *porigin * *poffset
    @param[out] presult  Pointer to a 64-bit variable that is the result of the multiplication.
    @param[in] porigin  Pointer to one of the 64-bit variable to be multiplied.
    @param[in] poffset  Pointer to one of the 64-bit variable to be multiplied.
    @return void.
*/
void	XI64Mul(XI64* presult, const XI64* porigin, const XI64* poffset); /* *presult = *porigin * (*poffset) */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a left bit-shift on a 64-bit variable according to the
 			number of bits received in the numbits parameter: *presult = *porigin << *numBits
    @param[out] presult  Pointer to a 64-bit variable that is the result of the left bit-shift.
    @param[in] porigin  Pointer to a 64-bit variable whose value is shifted.
    @param[in] numBits  The number of bits to shift left.
    @return void.
*/
void	XI64ShiftL(XI64* presult, const XI64* porigin, int numBits); /* *presult = *porigin << *numBits */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Performs a right bit-shift on a 64-bit variable according to the
 			number of bits received in the numbits parameter: *presult = *porigin >> *numBits
    @param[out] presult  Pointer to a 64-bit variable that is the result of the right bit-shift.
    @param[in] porigin  Pointer to a 64-bit variable whose value is shifted.
    @param[in] numBits  The number of bits to shift right.
    @return void.
*/
void	XI64ShiftR(XI64* presult, const XI64* porigin, int numBits); /* *presult = *porigin >> *numBits */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Creates a string representation of a 64-bit variable.
    @param[in] ptarget  The 64-bit variable to represent as a string.
    @return 10-based character representation.

	@note Please check implementation of the function to ensure there are no memory leaks!!!!
*/
char*	XI64ToChar(const XI64* ptarget);								/* character representation, 10 based */
char*	XI64ToChar1(const XI64* ptarget);								/* character representation, 10 based. Use its own buffer */
char*	XI64ToChar2(const XI64* ptarget);								/* character representation, 10 based. Use its own buffer */
char*	XI64ToChar3(const XI64* ptarget);								/* character representation, 10 based. Use its own buffer */
/*==========================================================================*/

                                                                                                                   /* \XRPC_ON*/
/* @} */

#ifdef __cplusplus
}
#endif


#endif /* _INC_XI64API */

