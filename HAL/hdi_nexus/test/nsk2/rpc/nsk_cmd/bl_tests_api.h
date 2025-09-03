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
=  File Name			:	bl_tests_api.h
=  Author				:	Zvika Naparstek
=  Creation Date		:	March 2011
=
=  Description			:	This is the header file for harmonizer api
=
============================================================================*/

#if !defined(H_BL_TESTS_API)
#define H_BL_TESTS_API

unsigned long BL_SetTestVector(unsigned char *vector/*RPC SIZEPARAM(vector_size)*/, unsigned long vector_size);

unsigned long BL_GetHashCapabilities(unsigned long *granularity/*RPC IN OUT*/, unsigned long *alignment/*RPC IN OUT*/, unsigned long *size/*RPC IN OUT*/, unsigned char *prop/*RPC IN OUT SIZECONST(64)*/);

unsigned long BL_SetData(unsigned long size, unsigned long alignment);

unsigned long BL_SetAlgorithm(unsigned long algorithm);

unsigned long BL_RunTest(unsigned long block_size, unsigned long granularity, unsigned char *results/*RPC IN OUT SIZECONST(64)*/, unsigned long *res_size/*RPC IN OUT*/);

#endif // #if !defined(H_BL_TESTS_API)