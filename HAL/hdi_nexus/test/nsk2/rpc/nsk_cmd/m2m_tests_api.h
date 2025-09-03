/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.  
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied. 
==============================================================================
=
=  Project Name 		:	NSK2 
=  Task/Module Name		:	NSK2 Harmonizer API
=  File Name			:	m2m_tests_api.h
=  Author				:	Zvika Naparstek
=  Creation Date		:	March 2011
=
=  Description			:	This is the header file for harmonizer api
=
============================================================================*/

#if !defined(H_N2M_TESTS_API)
#define H_N2M_TESTS_API

unsigned long M2M_InitTest(unsigned char *key/*RPC SIZEPARAM(key_size)*/, unsigned char key_size, unsigned char * IV/*RPC SIZEPARAM(IV_length)*/, unsigned char IV_length, unsigned char * IV2/*RPC SIZEPARAM(IV2_length)*/, unsigned char IV2_length);

unsigned long M2M_SetTestVector(unsigned char *vector/*RPC SIZEPARAM(vector_size)*/, unsigned long vector_size);

unsigned long M2M_DmaOpen(unsigned long *handle/*RPC IN OUT*/);

unsigned long M2M_DmaGetProperties(unsigned long *granularity/*RPC IN OUT*/, unsigned long *alignment/*RPC IN OUT*/, unsigned long *size/*RPC IN OUT*/);

unsigned long M2M_GetCapabilities(unsigned long *size/*RPC IN OUT*/, unsigned char *dscr/*RPC IN OUT SIZECONST(2048)*/, unsigned long *cookie/*RPC IN OUT*/);

unsigned long M2M_LoadKey(unsigned char operation, unsigned char algorithm, unsigned long *failure_stage/*RPC IN OUT*/);

unsigned long M2M_CopyData(unsigned char src_vector, unsigned long offset, unsigned char dest_vector, unsigned long dest_vector_offset, unsigned long block_size);

#ifdef NSK2_RPC
unsigned long M2M_WriteData(unsigned char operation, unsigned char src_vector, unsigned long src_offset, unsigned char dest_vector, unsigned long dest_offset, unsigned long block_size);
#else
NSK2HDI_STATUS M2M_WriteData(NDS_UBYTE operation, NDS_UBYTE *src_vector, NDS_UBYTE *dest_vector, NDS_ULONG block_size);
#endif

void M2M_ResetTestResults(void);

void M2M_GetTestResults(unsigned char *vector/*RPC IN OUT SIZECONST(1024)*/, unsigned char index, unsigned long offset, unsigned long size);

#endif // #if !defined(H_N2M_TESTS_API)