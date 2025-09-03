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
=
============================================================================*/

#ifndef _HARM_IMAGE_API_H
#define _HARM_IMAGE_API_H


/***************************************************************************
* Function name		: LoadKte1
* Description	    : Load Signed CWs and Signed Switches
* Return type		: int  
* Argument			: unsigned char in_buffer[320]
***************************************************************************/
int LoadKte1 (unsigned char *in_buffer/*RPC SIZECONST(320)*/);

/***************************************************************************
* Function name		: LoadKte2
* Description	    : Load Unsigned CWs and Signed Switches
* Return type		: int  
* Argument			: unsigned char in_buffer[320]
***************************************************************************/
int LoadKte2 (unsigned char *in_buffer/*RPC SIZECONST(320)*/);

/***************************************************************************
* Function name		: ReadOtpMode
* Description	    : Read OTP Mode - reads the bitmap of modes for all of the keys
* Return type		: int  
* Argument			: unsigned char *mode
***************************************************************************/
int ReadOtpMode (unsigned char *mode/*RPC IN OUT*/);

/***************************************************************************
* Function name		: ReadOtpValue
* Description	    : Read an OTP Value from Serialization Data Area
* Return type		: int  
* Argument			: unsigned char index
* Argument			: unsigned char value[16]
***************************************************************************/
int ReadOtpValue (unsigned char index ,unsigned char *value/*RPC SIZECONST(16)*/);


/***************************************************************************
* Function name		: DeriveOtpValue
* Description	    : Derive a Value from a Hidden OTP Key
* Return type		: int  
* Argument			: unsigned char index
* Argument			: unsigned char value[16]
***************************************************************************/
int DeriveOtpValue (unsigned char index, unsigned char *value/*RPC SIZECONST(16)*/);

/***************************************************************************
* Function name		: GetTimerCntr
* Description	    : Get Slow Clock Counter
* Return type		: int  
* Argument			: unsigned long *counter
***************************************************************************/
int GetTimerCntr (unsigned long *counter/*RPC IN OUT*/);

/***************************************************************************
* Function name		: SetPattern
* Description	    : Set up a Pattern for Matching
* Return type		: int  
* Argument			: unsigned char patSize
* Argument			: unsigned char patRetSize
* Argument			: unsigned char patData[12]
***************************************************************************/
int SetPattern (unsigned char patSize, unsigned char patRetSize, unsigned char *patData/*RPC SIZECONST(12)*/);

/***************************************************************************
* Function name		: GetString
* Description	    : Get String after Matched Pattern
* Return type		: int  
* Argument			: unsigned char patRetData[256]
***************************************************************************/
int GetString (unsigned char *patRetData/*RPC SIZECONST(256)*/);

/***************************************************************************
* Function name		: GetRand
* Description	    : Get a Block of Random Numbers
* Return type		: int  
* Argument			: unsigned char block[16]
***************************************************************************/
int GetRand (unsigned char * block/*RPC SIZECONST(16)*/);

#endif
