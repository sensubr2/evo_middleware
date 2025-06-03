/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTT_DRM
 *  File Name               :   OTT_DRMSuite.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.videoguard.VideoGuardException;

public class OTTDrmServicesSuite extends Suite {
	
	public static final int SVC_FILTER_DELIVERY_TYPE_MASK = 0x200000;
	public static final int STALL_TIME_3HR = 180 * 60000;
	public static final int FORWARD = 2000;
	public static final int BACKWARD = -2000;
	public static final int PAUSE = 0;
	public static final int STALL_FOR_5_SECS = 5000;
	public static final int STALL_FOR_4_SECS = 4000;
	public static final int STALL_FOR_15_SECS = 15000;
	public static final int STALL_FOR_60_SECS = 60000;
	public static final int STALL_FOR_0_SECS = 0;
	public static final int STALL_FOR_10_SECS = 10000;

	public static final int STREAM_SPEED_PAUSE  = 0;
	public static final int STREAM_SPEED_NORMAL = 1000;
	public static final int STALL_2_MINS 		= 60 * 1000;
	public static final int STALL_60_SECS 		= 30 * 1000;
	public static final int STALL_30_SECS 		= 15 * 1000;
	
	private String className = "OTTDrmServicesSuite: ";

	/* Index number */
	public static final int FTA_SERVICE  = 11;
	public static final int DRM_SERVICE1 = 13;
	public static final int DRM_SERVICE2 = 14;
	public static final int BLOCKABLE_SERVICE = 17;
	public static final int CA_SERVICE 	 = 15;
	public static final int UNAUTHORISED_SERVICE = 19;

	public static final int CA_CHANNEL_INDX  = 15;
	public static final int DRM_CHANNEL_INDX = 13;
	
	public static final int UNAUTHORISED_CA_SERVICE = 19;

	public static final int SRVC_INDX_CA_CLEAR		= 1;
	public static final int SRVC_INDX_CA_SCRAMBLED	= 3;
	public static final int SRVC_INDX_OTT_CLEAR		= 11;
	public static final int SRVC_INDX_OTT_DRM		= 13;

	public static final int SRVC_INDX_CA_PARENTAL	= 2;

	public void init(TestCaseParam param)
	{
		TestLog.info("Inside OTTDrmServicesSuite init()");

		try 
		{
			TestLog.info("<<<<<< BOUQUET_ID : " +VideoGuardManager.getInstance().getBouquetID());
		} 
		catch (VideoGuardException e)
		{
			TestLog.info(className + "doMdmQueryForCatalogueId: !!!!! VideoGuardException:"+ e.getExceptionId());
		}
	}
	
	public void unInit() 
	{
		TestLog.info("Inside OTTDrmServicesSuite unInit()");
	}
}
