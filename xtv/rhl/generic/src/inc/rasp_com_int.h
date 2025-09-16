/*******************************************************************************
 *
 * rasp_com_int.h -- Rasp High internal functions
 *
 *	This file contain definitions of Rasp High private implementation
 *	of some string functions: snprintf, vsnprintf and strnlen.
 *
 * Copyright (C) 2007 NDS.  All rights reserved.
 *
 ******************************************************************************/

#ifndef _H_RASP_COM_INT
#define _H_RASP_COM_INT


/******************** TYPE DEFINITIONS ****************************************/


/*Project with RB Live  streaming enabled should add nos of RB streaming session to following constants */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
#ifdef XTVSER_FEATURE_SUPPORT_4SR
#define MAX_RASP_UNITS			(4 + MAX_NUMBER_OF_TRANSCODER_SESSIONS)
#elif XTVSER_FEATURE_NSR
#define MAX_RASP_UNITS			(XTVSER_FEATURE_NSR + MAX_NUMBER_OF_TRANSCODER_SESSIONS)
#else
#define MAX_RASP_UNITS			(3 + MAX_NUMBER_OF_TRANSCODER_SESSIONS)/*MAX_RASP_UNITS should be 2 but few projects are using 3SR without any flag so need to use 3*/
#endif
#else /*default value*/
#ifdef XTVSER_FEATURE_SUPPORT_4SR
#define MAX_RASP_UNITS			4
#elif XTVSER_FEATURE_NSR
#define MAX_RASP_UNITS			XTVSER_FEATURE_NSR
#else
#define MAX_RASP_UNITS			3/*MAX_RASP_UNITS should be 2 but few projects are using 3SR without any flag so need to use 3*/
#endif
#endif /*XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT*/


#define MAX_PRINT_BUFFER		180

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*
	Define casting to void, this casting will be used when function gets unused
	parameter. Calling this function will silence the compiler form warning
	about unused parameter.
*/
#define UNUSED_ARGUMENT(x) (void)x

/*
  Define the debug format messages for the RASP high.
  The macro FILE_NAME must be defined in each source file

  At most 8 parameters can be passed because of a limitation in XDEBUG.
*/
#ifndef META_NON_DEBUG
#define RASP_HIGH_PRINT_0(id, handle, str) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__)
#define RASP_HIGH_PRINT_1(id, handle, str, p1) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1)
#define RASP_HIGH_PRINT_2(id, handle, str, p1, p2) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2)
#define RASP_HIGH_PRINT_3(id, handle, str, p1, p2, p3) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3)
#define RASP_HIGH_PRINT_4(id, handle, str, p1, p2, p3, p4) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4)
#define RASP_HIGH_PRINT_5(id, handle, str, p1, p2, p3, p4, p5) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5)
#define RASP_HIGH_PRINT_6(id, handle, str, p1, p2, p3, p4, p5, p6) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6)
#define RASP_HIGH_PRINT_7(id, handle, str, p1, p2, p3, p4, p5, p6, p7) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6, p7)
#define RASP_HIGH_PRINT_8(id, handle, str, p1, p2, p3, p4, p5, p6, p7, p8) sendMsgHighLevel(id, handle, "RHI: f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6, p7, p8)
#else
#define RASP_HIGH_PRINT_0(id, handle, str)
#define RASP_HIGH_PRINT_1(id, handle, str, p1)
#define RASP_HIGH_PRINT_2(id, handle, str, p1, p2)
#define RASP_HIGH_PRINT_3(id, handle, str, p1, p2, p3)
#define RASP_HIGH_PRINT_4(id, handle, str, p1, p2, p3, p4)
#define RASP_HIGH_PRINT_5(id, handle, str, p1, p2, p3, p4, p5)
#define RASP_HIGH_PRINT_6(id, handle, str, p1, p2, p3, p4, p5, p6)
#define RASP_HIGH_PRINT_7(id, handle, str, p1, p2, p3, p4, p5, p6, p7)
#define RASP_HIGH_PRINT_8(id, handle, str, p1, p2, p3, p4, p5, p6, p7, p8)
#endif

#ifndef META_NON_DEBUG
#define RASP_MW_PRINT_0(id, handle, str) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__)
#define RASP_MW_PRINT_1(id, handle, str, p1) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1)
#define RASP_MW_PRINT_2(id, handle, str, p1, p2) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2)
#define RASP_MW_PRINT_3(id, handle, str, p1, p2, p3) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3)
#define RASP_MW_PRINT_4(id, handle, str, p1, p2, p3, p4) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4)
#define RASP_MW_PRINT_5(id, handle, str, p1, p2, p3, p4, p5) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5)
#define RASP_MW_PRINT_6(id, handle, str, p1, p2, p3, p4, p5, p6) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6)
#define RASP_MW_PRINT_7(id, handle, str, p1, p2, p3, p4, p5, p6, p7) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6, p7)
#define RASP_MW_PRINT_8(id, handle, str, p1, p2, p3, p4, p5, p6, p7, p8) MwRaspPrint(id, handle, "f=%s l=%d:" str, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6, p7, p8)
#else
#define RASP_MW_PRINT_0(id, handle, str)
#define RASP_MW_PRINT_1(id, handle, str, p1)
#define RASP_MW_PRINT_2(id, handle, str, p1, p2)
#define RASP_MW_PRINT_3(id, handle, str, p1, p2, p3)
#define RASP_MW_PRINT_4(id, handle, str, p1, p2, p3, p4)
#define RASP_MW_PRINT_5(id, handle, str, p1, p2, p3, p4, p5)
#define RASP_MW_PRINT_6(id, handle, str, p1, p2, p3, p4, p5, p6)
#define RASP_MW_PRINT_7(id, handle, str, p1, p2, p3, p4, p5, p6, p7)
#define RASP_MW_PRINT_8(id, handle, str, p1, p2, p3, p4, p5, p6, p7, p8)
#endif

#endif /* _H_RASP_COM_INT */

