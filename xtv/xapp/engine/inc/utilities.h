/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   \- Assumptions:
    1. The destination is set by XAPP_SetDestination, and is 0 by default
    2. There is one svl_handle and one xsi_client_handle 
	3. There is one client and one catalog handle for xapp
	4. All handles (i.e, RB handle, playback connection, etc) are kept by xapp 
	   and therefore not passed as arguments in any of the APIs.
	   They can all be reached by calling the APIs that retrieve them.

  \- open issues:

     - We might need some additional APIs for result and system status checking
	 - As for now, all variables are kept as in a single decoder system. 
	   In order to support DD they would all have to change
     


  ===========================================================================
   File name: XAPP_utils.h    Author: ysudri  Date: 9/5/06

\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#include "xtvtypes.h"
#include "tdate.h"



XSTATUS XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts);
XSTATUS XFourBytesToUlong(_out_	XULONG	*val, _in_	const XUCHAR *bts);
XSTATUS XUshortToTwoBytes(_out_	XUCHAR	*bts, _in_	XUSHORT val);
XSTATUS XUlongToFourBytes(_out_	XUCHAR	*bts, _in_	XULONG	val);
XSTATUS XAPP_Utilities_TDATE_ToGregorian(TDATE_TIME date_time,TDATE_GREGORIAN	*gregorian);
XTIME	XAPP_Utilities_TDATE_Add( _in_ XTIME date_time,_in_ XLONG  duration );
