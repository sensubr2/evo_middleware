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
 *  File Name           :  MDMThumbnailCaching_001_Validation.java
 *  Author              :  Akshay R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MDMThumbnailCaching;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.metadata.ImagePropertyID;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataManager;

/**
 * This test-case periodically queries for the Thumbnail Feature and
 * waits for the "Download Status" to be "Completed" to set the test-case as
 * PASS.
 * 
 * @author akshayr
 *
 */
public class MDMThumbnailCaching_001_Validation extends TestCase implements 
                                      TimerListener   {

    private static final String TC = "MDMThumbnailCaching_001_Validation, ";

    //private static final int NATIVE_TESTCASE_ID_1 = 21933;
    private static final int TNL_DIAG_VALIDATION_WAIT_TIME = (5*60*1000);
    private static final int MAX_EXECUTE_STALL_TIME = (120*60*1000);

    //private NativeTestCaseExecutor droidTestExecutor;

	private MetadataManager mManager = null;
    private TimerManager timerManager = null;

    /* Test Variables */
    private boolean validationSuccess = false;

    public boolean init (String sequenceId, TestCaseParam param) {

        boolean status = false;

        timerManager = TimerManager.getInstace();
		mManager = MetadataManager.getInstance();
		if ((mManager != null) && (timerManager != null)) {

            try {
                timerManager.registerTimerListener(this);
            } catch (InvalidParameterException e) {
                TestLog.info(TC
                        + " [init] timerManager InvalidParameterException"
                        + e.getMessageId());
                return false;
            } catch (Exception e) {
				TestLog.info(TC + " [init] timerManager Exception"
						+ e.getMessage());
                return false;
            }
            
            TestLog.info(TC + " [init] TestCase initialized.");
            status = true;
        }

        return status;
    }

    public void execute() {

		validationSuccess = validateTnlCacheDownLoad();
        if (validationSuccess == false) {
            // Periodically validate TNL cache diagnostics until successful
			TestLog.info(TC
					+ " [execute] TNL Cache not complete. Wait and check again. Setting maximum wait time for "
                  + (MAX_EXECUTE_STALL_TIME/(1000*60)) + " minutes");
            timerManager.setWaitTime(TNL_DIAG_VALIDATION_WAIT_TIME);
			// Stalling for 2 Hours - Approximate time required to chache all
			// Thumbnails.
            stall(MAX_EXECUTE_STALL_TIME);
		} else {
            // Diagnostics validated. Proceed to termination.
			TestLog.info(TC
					+ " [execute] TNL Cache Download validation successful");
        }
        
    }

    public void unInit() {

        if (timerManager != null) {
            timerManager.deRegisterTimerListener(this);
        }

        timerManager = null;

		// Test-Case passes if TNL Download is successful
        if (validationSuccess) {
            TestLog.info(TC + " [unInit] Test case PASS");
            setResult(PASS);
        } else {
            TestLog.info(TC + " [unInit] Test case FAIL");
            setResult(FAIL);
        }
    }

	private boolean validateTnlCacheDownLoad() {
		int downloadStatus = 0;
		try {
			downloadStatus = mManager.getDatabaseLoadStatus(
					MetadataManager.CONTENT_TYPE_IMAGE,
					ImagePropertyID.THUMBNAIL);
			TestLog.debug(TC + "validateTnlCacheDiag is called at "
					+ EPGTime.getMinute(EPGTime.getLocalCurrentTime()));
		} catch (IllegalArgumentException e) {
			TestLog.info(TC
					+ " [validateTnlCacheDownLoad] IllegalArgumentException "
					+ e.getMessage());
			e.printStackTrace();
		} catch (FeatureNotSupportedException e) {
			TestLog.info(TC
					+ " [validateTnlCacheDownLoad] FeatureNotSupportedException "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			TestLog.info(TC + " [validateTnlCacheDownLoad] MetadataException "
					+ e.getMessage());
			e.printStackTrace();
        }

		TestLog.info(TC + " IN validateTnlCacheDiag,  downloadStatus = "
				+ downloadStatus);
		if (downloadStatus == MetadataManager.DATABASE_LOADED) {
            return true;
		} else {
            return false;
        }
    }

    public void waitTimeComplete() {
    	TestLog.info(TC + " waitTimeComplete is called "
				+ EPGTime.getLocalCurrentTime());
		validationSuccess = validateTnlCacheDownLoad();
        if (!validationSuccess) {
            // Wait for sometime and check again 
			TestLog.info(TC
					+ " [waitTimeComplete] TNL Validation failed! Wait and retry again.");
            timerManager.setWaitTime(TNL_DIAG_VALIDATION_WAIT_TIME);
		} else {
            // Execution complete. Proceed to termination 
			TestLog.info(TC
					+ " [waitTimeComplete] TNL Validation successful No need to wait again ");
            stall(0);
        }
    }
}
 
