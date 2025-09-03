/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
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
=  Project Name :       NSK2
=  File Name:           nskmdefs.h
=  Author:              Michael Burns
=  Creation Date:       2 Nov 2009
=
=  Description:         This file contains project specific definitions.           
=
============================================================================*/

#ifndef H_NSKMPROJ
#define H_NSKMPROJ

/* The maximum number of NSK access requests that can be pending. This should 
   reflect the number of threads that use NSK high-level drivers */
#ifndef NSKM_NSK_ACCESS_RQSTS_MAX
#define NSKM_NSK_ACCESS_RQSTS_MAX  5
#endif

/* The maximum number of times for repeating an atomic sequence of commands */
#ifndef NSKM_CMD_SEQUENCE_RETRY_MAX
#define NSKM_CMD_SEQUENCE_RETRY_MAX 10
#endif

/* The maximum number of NSK2 handles that NSK2 Manager can manage */
enum { NSKM_NSK_HANDLES_MAX = 1 };

#endif /* #ifndef H_NSKMPROJ */
