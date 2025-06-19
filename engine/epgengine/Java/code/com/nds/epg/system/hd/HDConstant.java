/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system.hd
 *  File Name           :  HDConstant.Java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.hd;

/**
 * <p>
 * HDConstant interface provides different constants that is used as
 * parameters during HD Settings
 * </p>
 */

public interface HDConstant {

	/*********************** RESOLUTION CONSTANTS ***************************/
	/* The below Resolution constants are reflecting "DISPLAY_RESOLUTION"
	   enum values directly which is defined in Core (Apisvm.h) */

	/**
	 * Output resolution is being set to incoming video resolution
	 */	
	public static final int RESOULUTION_PASSTHROUGH  = 0;
	
	/**
	 * Constant for 640x480P resolution progressive
	 */
        public static final int RESOLUTION_640X480P = 1;
         
        /**
	 * Constant for 720x480I resolution Interlaced
	 */
	 public static final int RESOLUTION_720X480I = 2;

	/**
	 * Constant for 720x480P resolution Progressive
	 */
	 public static final int RESOLUTION_720X480P = 3;
	
	/**
	 * Constant for 720x576I resolution Interlaced
	 */
	 public static final int RESOLUTION_720X576I = 4;
	
	/**
	 * Constant for 720x576P resolution Progressive
	 */
	 public static final int RESOLUTION_720X576P = 5;
	
	/**
	 * Constant for 1280x720P resolution Progressive
	 */
	 public static final int RESOLUTION_1280X720P = 6;
	
	/**
	 * Constant for 1920x1080I resolution Interlaced
	 */
	 public static final int RESOLUTION_1920X1080I = 7;

	/**
	 * Constant for 1920x1080P resolution Progressive
	 */
	 public static final int RESOLUTION_1920X1080P = 8;

	/**
	 * Constant for 3840x2160P resolution Progressive
	 */
	 public static final int RESOLUTION_3840X2160P = 9;
	 
	/**
	 * Constant for Max display resolutions
	 */
	 public static final int MAX_DISPLAY_RESOLUTIONS = 10;

	/**
	 * Constant for display resolutions Mode. In this mode the resolution will 
	 * be selected according to the EDID desciptor.The auto EDID mode is supported 
	 * only if project had enabled the FEATURE_AUTO_EDID_SUPPORT.
	 * Note: In this mode the referesh rate should be set as RF_RATE_AUTO
	 */
	 public static final int DISPLAY_RESOLUTION_AUTO = 0xFE;


	/************************* END OF RESOLUTION CONSTANT *********************************/

	/* The below Refresh constants are reflecting "REFRESH_RATE" enum
	   values directly which is defined in Core (Apisvm.h) */

	/**
	 * Refresh rate should be set to incoming video refresh rate
	 */		
	public static final int RF_RATE_PASSTHROUGH  = 0;
    
	/**
	 * Refresh rate constant for 25hz
	 */
	public static final int RF_RATE_25HZ = 1;
    	/**
	 * Refresh rate constant for 50hz
	 */
	public static final int RF_RATE_50HZ = 2;
	/**
	 * Refresh rate constant for 30hz
	 */
	public static final int RF_RATE_30HZ = 3;
	/**
	 * Refresh rate constant for 60hz
	 */
	public static final int RF_RATE_60HZ = 4;
	/**
	 * Refresh rate constant for 29_97hz
	 */
	public static final int RF_RATE_29_97HZ = 5;
	/**
	 * Refresh rate constant for 59_94hz
	 */
	public static final int RF_RATE_59_94HZ = 6;
	/**
	 * Refresh rate constant for 247hz
	 */	
	public static final int RF_RATE_247HZ = 7;
	/**
	 * Refresh rate constant for 23_9765hz
	 */
	public static final int RF_RATE_23_976HZ = 8;
	/**
	 * Constant for Max refresh rate
	 */
	 public static final int MAX_REFRESH_RATE = 9;

	/**
	 * Constant for display refresh Mode. In this mode the refresh will 
	 * be selected according to the EDID desciptor.The auto EDID mode is supported 
	 * only if project had enabled the FEATURE_AUTO_EDID_SUPPORT.
	 * Note: In this mode the resolution should be set as RF_RATE_AUTO
	 */
	public static final int RF_RATE_AUTO = 0xFE;	
	
}
