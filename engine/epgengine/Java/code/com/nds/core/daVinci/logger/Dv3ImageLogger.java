//[FEATURE_DV3_IMAGE_LOGGER_START]//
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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.daVinci.logger
*  File Name           :  DV3ImageLogger.java
*  Author              :  Ruchi gupta
*  Originated          :  
*
******************************************************************************/
package com.nds.core.daVinci.logger;

import java.awt.Rectangle;


/**
 * This class defines the interfaces for comparing the OSD content with the
 * reference image
 */
public class Dv3ImageLogger 
{
    private static native boolean natCompare(String fileName, int x, int y, int width, int height, int tolerance);

    private static native void natCaptureOSD(String fileName, int x, int y, int width, int height);


    /** capture the OSD screen and write into the give file  */
    public static void captureOSD(String fileName)
    {
        natCaptureOSD(fileName, 0, 0, 0, 0);
    }

	/** capture the given area from OSD screen and write into the give file  */
    public static void captureOSD(String fileName, Rectangle area )
    {
        natCaptureOSD(fileName, area.x, area.y, area.width, area.height);
    }
   
   /**
       * Compare the reference image with the OSD content with 100% tolerance
       * The <code> refImage </code> size should be equal to the current OSD resolution.
       */
    public static boolean compare(String fileName) 
    {
        return natCompare(fileName, 0, 0, 0, 0, 100);
    }

   /**
       * Compare the reference image with the OSD content with user given tolerance
       * The <code> refImage </code> should be equal to the current OSD resolution.
	*  @param tolerance - the tolerance value in percentage to be considered for comparison.
       */
    public  static boolean compare(String fileName, int tolerance) 
    {
        return natCompare(fileName, 0, 0, 0, 0, tolerance);
    }

   /**
       * Compare the reference image with the OSD content with user given tolerance
       * The <code> refImage </code> should be equal to the current OSD resolution.
      	*  @param area        - area to be considered for comparison.
     	*  @param tolerance - the tolerance value in percentage to be considered for comparison.
       */
    public  static boolean compare(String fileName, Rectangle area, int tolerance) 
    {
        return natCompare(fileName, area.x, area.y, area.width, area.height, tolerance);
    }

}
//[FEATURE_DV3_IMAGE_LOGGER_END]//

