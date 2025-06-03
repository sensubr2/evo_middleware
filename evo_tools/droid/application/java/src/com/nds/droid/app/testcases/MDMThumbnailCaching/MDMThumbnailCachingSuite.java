/* ***************************************************************************
 *  Copyright (c) 2014  : CISCO Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MDMThumbnailCaching/Droid
 *  Task/Module Name    :  MDMThumbnailCaching
 *  File Name           :  MDMThumbnailCachingSuite.java
 *  Author              :  Akshay R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.MDMThumbnailCaching;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Class for MDMThumbnailSuite Initialization
 * As of now, no operation is done.
 *
 * @author akshayr
 *
 */
public class MDMThumbnailCachingSuite extends Suite   {

    private static final String TestSuite = "MDMThumbnailCachingSuite ";
    
    public void init (TestCaseParam param) {
        
        TestLog.info(TestSuite + " [init] Done");
    }

    public void unInit() {

        TestLog.info(TestSuite + " [unInit] Done");
    }
}

