/******************************************************************************
*           Copyright (c) 2006       : NDS                                    *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  BMOCK                                               *
*  File Name           :  mock.cpp                                            *
*  Author              :  Franklin Suvi Jesudhas                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Mock functions.                                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   FranklinJ  $$Date:   May 18 2010  12:13:12   *
*                                                                             *
******************************************************************************/

#include "stdafx.h"

extern "C"
{
	#include "type.h"
	#include "apitype.h"
	#include <string.h>
	#include <stdlib.h>
	#include "type.h"
	#include "device.h"
	#include "xtv1_037.h"
	#include "apitype.h"
	#include "apiinit.h"
	#include "apisvm.h"
	#include "apigui.h"
	#include "apigfx.h"
	#include "apicagen.h"
	#include "apicaprv.h"
	#include "apihdtv.h"
	#include "apidld.h"
	#include "apisienq.h"
	#include "apievent.h"
	#include "apiusrio.h"
	#include "apirtc.h"
	#include "apimodem.h"
	#include "apidld.h"
	#include "apilog.h"
	#include "apicontext.h"

	/*appmgr header files*/
	#include "appmgr.h"
	#include "appmgrevent.h"

	#include "memcfg.h"
	#include "appbase.h"
	#include "states.h"
	#include "parental.h"
	#include "nvram.h"
	#include "data2ird.h"
	#include "dvbsim.h"
	#include "blocked.h"
	#include "videoguard.h"
	#include "system.h"
	#include "stream.h"
	#include "usermonitoring.h"
	#include "transportstream.h"
	#include "dvbsim.h"
	#include "favourites.h"
	#include "onsim.h"
	#include "persistentstore.h"
	#include "hidef.h"
	#include "apisienq.h"
	#include "stream.h"
	#include "purchase.h"
	#include "xtvsim.h"
	#include "autofav.h"
	#include "swdownload.h"

#ifdef FEATURE_AUTO_STANDBY
	#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

	#include "appevent.h"
	#include "clientdef.h"
	#include "xtvcontrol.h"
	#include "xtvappinit.h"
	#include "pmm.h"
	#include "housekeeping.h"
	#include "applog.h"
	#include "api_dvci.h"
}

using namespace bmock;

BMOCK_FUNCTION(STATUS, APIGetCurrentDisplayFormat, 3, (IN(UBYTE, id),
			   RAW_MEM(IN_OUT, TV_ASPECT_RATIOS ,*outAR, 1),
			   RAW_MEM(IN_OUT, DISPLAY_FORMAT ,*outDF, 1)));
BMOCK_FUNCTION(STATUS, APIGetVideoOutputGroups, 1,
			   (RAW_MEM(IN_OUT,AVAILABLE_VIDEO_OUTPUT_GROUPS *,outbuf, 1)))
BMOCK_FUNCTION(STATUS, APISetAspectRatioAndDisplayFormat, 5,
			   (IN(UBYTE, video_out_group_id),
			   IN(DF_SETTINGS_TYPE, df_type),
			   IN(TV_ASPECT_RATIOS, aspect_ratio),
			   IN(DISPLAY_FORMAT, display_format),
			   IN(DF_OVERRIDE_TYPE, override_type)))
