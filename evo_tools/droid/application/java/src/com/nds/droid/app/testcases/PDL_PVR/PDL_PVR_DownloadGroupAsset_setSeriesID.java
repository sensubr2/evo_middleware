/*****************************************************************************
 *  
Copyright (c) 2015  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PVR         
 * 	 Task/Module Name 	:	 PDL_PVR
 * 	 File Name			:	 PDL_PVR_DownloadGroupAsset_setSeriesID.java            
 * 	 Author				:	 V B S Ravi R                   
 * 	 Date				:	 NOV 20, 2015           
 *****************************************************************************/

package com.nds.droid.app.testcases.PDL_PVR;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Title:
 * 
 * INIT 
 * 
 * Execute
 * 
 * 
 * UNIT
 *
 * 
 * validation: 1) Search should be complete 2) Search retrieval should have > 0
 * results(should list group asset that is configured in droid.cfg file) 3)
 * should list the episodes of group and should have valid Title, start time and
 * duration, download should be completed, seriesId should be set to pass test
 * case
 * 
 */

public class PDL_PVR_DownloadGroupAsset_setSeriesID extends TestCase {

    private String TN = " PDL_PVR_DownloadGroupAsset_setSeriesID, ";

    /**
     * Do nothing
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = true;
        log("init, start,  ");

        log("init, end");
        return status;
    }

    /**
     * Do nothing
     */
    public void execute() {

    }

    /**
     * Validate the Download.
     */
    public void unInit() {
        log("unInit, Entry");
        if(PDL_PVRSuite.pdlPVRGroupAssetDownload.validation()){
            log("unInit,Setting result to pass");
            setResult(PASS);
        }else{
            log("unInit,Setting result to fail");
            setResult(FAIL);
        }
       
        cleanup();
        log("unInit, end");
    }

    private void cleanup() {
        log("cleanup, start");

        log("cleanup, end");
    }

    private void log(String msg) {
        TestLog.debug(msg);
    }

}
