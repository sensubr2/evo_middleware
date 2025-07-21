/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Mosaic
 *  File Name               :  MosaicSuite.java
 *  Author                  :  Reyna Bai
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Mosaic;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class MosaicSuite extends Suite{

    /** Mosaic locator original network id*/
    public static int MOSAIC_ONID;
    
    /** Mosaic locator service id*/
    public static int MOSAIC_TSID;
    
    /** Mosaic locator service id*/
    public static int MOSAIC_SERVICEID;

    /** Mosaic rows */
    public static int MOSAIC_ROWS;

    /** Mosaic cols */
    public static int MOSAIC_COLS;
    
    /** Mosaic cell count*/
    public static int MOSAIC_CELL_COUNT;
    
    /** Mosaic cell list data*/
    public static MosaicCellData mosaicCellDatas[] = null;

    public static int TUNE_TO_MOSAIC_WAIT;

    public static int MOVE_FOCUS_WAIT;

    public static int ADDITIONAL_WAIT;

    public void init(TestCaseParam param) {
        initializeParameters(param);

    }

    public void unInit() {

    }

    /**
     * The method to get mosaic cell data by logical cell id.
     * this method can only be called after initializeParameters.
     * 
     * @param param
     *            logicalID: logical cell id.
     */

    public static MosaicCellData getMosaicCellData(int logicalID) {

        int index = -1;

        TestLog.debug("in getMosaicCellData, input logicalID:" + logicalID);
        
        for(int i=0; i<MOSAIC_CELL_COUNT; i++){

            TestLog.debug("in getMosaicCellData, mosaicCellDatas[" + i +"].getLogicalCellID():" + mosaicCellDatas[i].getLogicalCellID());
            
            if (logicalID == mosaicCellDatas[i].getLogicalCellID()) {
                index = i;
            }
        }

        if (-1 != index) {
            
            return mosaicCellDatas[index];
            
        } else {

            return null;
        }
        
    }

    /**
     * The method initializes the constants with the values read from the
     * MosaicSuite.xml. The constants will be used by the test cases
     * 
     * @param param
     *            TestCaseParam object to extract the initial parameters
     */
    private void initializeParameters(TestCaseParam param) {
    
        TestLog.debug("enter MosaicSuite initializeParameters");
                
        MOSAIC_ONID = ParameterExtractor.getIntParamValue(
                param, "mosaic_loc_onId");
        
        MOSAIC_TSID = ParameterExtractor.getIntParamValue(
                param, "mosaic_loc_tsId");
        
        MOSAIC_SERVICEID = ParameterExtractor.getIntParamValue(
                param, "mosaic_loc_serviceId");
                
        MOSAIC_ROWS = ParameterExtractor.getIntParamValue(
                param, "mosaicRows");

        MOSAIC_COLS = ParameterExtractor.getIntParamValue(param,
                "mosaicCols");
                
        MOSAIC_CELL_COUNT = ParameterExtractor.getIntParamValue(
                param, "mosaicCellCount");
                
        mosaicCellDatas = new MosaicCellData[MOSAIC_CELL_COUNT];

        TUNE_TO_MOSAIC_WAIT = ParameterExtractor.getIntParamValue(
                param, "tune_to_moasic_wait");

        MOVE_FOCUS_WAIT = ParameterExtractor.getIntParamValue(
                param, "move_focus_wait");

        ADDITIONAL_WAIT = ParameterExtractor.getIntParamValue(
                param, "additional_wait");
        
        
        for(int i=0; i<MOSAIC_CELL_COUNT; i++){
        
            String cellPatam = ParameterExtractor.getStringParamValue(
            param, "cell"+i);
                
            int begin = 0, end, k = 0;
            String tmps[] = new String[9];
            String tmp;
            boolean isFinished = false;

            while (isFinished == false) {
                end = cellPatam.indexOf(',', begin);
                if (end == -1) {
                    isFinished = true;
                    end = cellPatam.length();
                }
                tmp = cellPatam.substring(begin, end);
                begin = end + 1;

                if (tmp != null && tmp.length() > 0) {
                    tmps[k] = tmp;
                    k++;
                }
            }       
            
            for(int j=0; j<tmps.length; j++){
                TestLog.debug("tmps-"+j+" is: "+Integer.parseInt(tmps[j]));
            }
            
            TestLog.debug("in initializeParameters cell"+i+" is:"+cellPatam);
            mosaicCellDatas[i] = new MosaicCellData(Integer.parseInt(tmps[0]), 
                                                         Integer.parseInt(tmps[1]), 
                                                         Integer.parseInt(tmps[2]), 
                                                         Integer.parseInt(tmps[3]), 
                                                         Integer.parseInt(tmps[4]), 
                                                         Integer.parseInt(tmps[5]), 
                                                         Integer.parseInt(tmps[6]), 
                                                         Integer.parseInt(tmps[7]), 
                                                         Integer.parseInt(tmps[8]));
            TestLog.debug("in initializeParameters cell after MosaicCellData init");
            
        }
    }
}
