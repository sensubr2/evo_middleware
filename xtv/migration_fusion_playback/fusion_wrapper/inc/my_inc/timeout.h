/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV 
	Module:			XTVFS
	File:			Timeout.h
	Author:			Semion Zak
	Date:			18/07/2000

	Description:	Platform dependent timeouts
					Nec platform
	History:

****************************************************************************/
 /* Timeout values - These indicate how long we will wait until deciding
    that an operation has failed. Set these high if you are not worried about
    bus latches. Values are in ticks */
#if 0
#define TIMEOUT_RDWR  (4*ks_ticks_p_sec())      /*  4 second for a multiblock read or write
                                                    transfer to take. This is from start to finish.
                                                    We can't diddle the timer on each interrupt of
                                                    a multiblock transfer */
#define TIMEOUT_DIAG    (12*ks_ticks_p_sec())   /* 12 seconds maximum to complete diagnostics */
#define TIMEOUT_RESET   (12*ks_ticks_p_sec())   /* 2 seconds maximum to complete reset */
#define TIMEOUT_TYPICAL (12*ks_ticks_p_sec())   /* Max ticks for other commands not listed*/
#define TIMEOUT_FORMAT  (3*60*ks_ticks_p_sec()) /* three minute timeout on format */
#else
#define TIMEOUT_RDWR  (8*ks_ticks_p_sec())      /*  4 second for a multiblock read or write
                                                    transfer to take. This is from start to finish.
                                                    We can't diddle the timer on each interrupt of
                                                    a multiblock transfer */
#define TIMEOUT_DIAG    (24*ks_ticks_p_sec())   /* 12 seconds maximum to complete diagnostics */
#define TIMEOUT_RESET   (24*ks_ticks_p_sec())   /* 2 seconds maximum to complete reset */
#define TIMEOUT_TYPICAL (24*ks_ticks_p_sec())   /* Max ticks for other commands not listed*/
#define TIMEOUT_FORMAT  (2*60*ks_ticks_p_sec()) /* three minute timeout on format */
#endif
/* NEC Mode 2 Errors */
#define IDE_MODE2_QUEUE_TIMEOUT 7                                  
