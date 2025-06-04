/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDLLite_PDLSuite.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_Metadata;

import java.io.IOException;

import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;

/**
 * In this suite file pre-requisites operation are done
 * 1) project specific config params are read from droid.cfg file
 */

public class EMD_MetadataSuite extends Suite  {

	private String SN = "EMD_MetaData ";
	
	static final int WAIT_TIME_0_SEC = 0;
	static final int WAIT_TIME_3_SEC = 3000;
	static final int WAIT_TIME_6_SEC = 6000;
	static final int WAIT_TIME_10_SEC = 10000;
	static final int WAIT_TIME_20_SEC = 20000;
	static final int WAIT_TIME_60_SEC = 60000;
	static final int WAIT_TIME_90_SEC = 90000;

	public static String regionID;
	public static int catalogueID;
	public static int classificationID;
	public static long caSystemID;
	public static String swVersion;
	public static String currency;
	public static int sort;
	public static int sortOrder;
	public static int[] multiBookingIndices = new int[12];	

	public static boolean pvrModeReady = false;
	private int ipStatus = -1;
	public static boolean pdlliteSetupReady = false;
	public static int Service_live;
	
	public static String filePath = null;
	
	public void init(TestCaseParam param) {
	log("init start");
		
		/* read project specific cfg params from droid.cfg file */
		readDroidCfgParam();
		
		stall(WAIT_TIME_20_SEC);
	log("init end");
	}

	public void unInit() {
	log("unInit start");

	log("unInit end");
	}

	public void readDroidCfgParam(){
		DroidConfig droidCfg = new DroidConfig();
		
	log("readDroidCfgParam start");
		
		try {
			droidCfg.openDroidCfgFile();
			
			regionID = droidCfg.getString("PDLLite_PDL", "REGION_ID");
			catalogueID = droidCfg.getInteger("PDLLite_PDL", "CATALOGUE_ID");
			classificationID =  droidCfg.getInteger("PDLLite_PDL", "CLASSIFICATION_ID");
			swVersion = droidCfg.getString("PDLLite_PDL", "SW_VERSION");
			currency = droidCfg.getString("PDLLite_PDL", "CURRENCY");
			caSystemID = (long)droidCfg.getInteger("PDLLite_PDL", "CA_SYSTEM_ID");			
			sort = droidCfg.getInteger("PDLLite_PDL", "SORT");
			sortOrder = droidCfg.getInteger("PDLLite_PDL", "SORT_ORDER");
			multiBookingIndices[0] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX1");
			multiBookingIndices[1] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX2");
			multiBookingIndices[2] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX3");
			multiBookingIndices[3] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX4");
			multiBookingIndices[4] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX5");
			multiBookingIndices[5] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX6");
			multiBookingIndices[6] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX7");
			multiBookingIndices[7] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX8");
			multiBookingIndices[8] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX9");
			multiBookingIndices[9] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX10");
			multiBookingIndices[10] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX11");
			multiBookingIndices[11] = droidCfg.getInteger("PDLLite_PDL", "MULTI_BOOKING_INDEX12");
			Service_live = droidCfg.getInteger("SERVICE_NUMBER", "IP_HD_SERVICE_LIVE");
			filePath = droidCfg.getString("PDLLite_PDL", "FILEPATH");
			for (int i = 0; i < 12; i++)	{
			log("index["+ i + "]" + "val["+ multiBookingIndices[i] + "]");
			}
			
			log("init regionID: " + regionID);
			log("init catalogueID: " + catalogueID);
			log("init classificationID: " + classificationID);			
			log("init swVersion: " + swVersion);	
			log("init currency: " + currency);
			log("init caSystemID: " + caSystemID);
			log("init sort: " + sort);
			log("init sortOrder: " + sortOrder);			
			log("init filePath: " + filePath);
			
			droidCfg.closeFile();
		} catch (IOException e) {
		log("readDroidCfgParam IOException while openDroidCfgFile or closeFile call " + e.getMessage());			
			e.printStackTrace();
		}catch (InvalidParameterException e1) {
		log("readDroidCfgParam InvalidParameterException while openDroidCfgFile or closeFile call " + e1.getMessage());			
			e1.printStackTrace();
		}
		
	log("readDroidCfgParam end");
	}
	
	public int getIPConnectionStatus() {
		int ipConnStatus = -1;
		
	log("getIPConnectionStatus start");		
		
		IPManager ipManager = IPManager.getInstance();
		IPDiagnostics ipDiagnostic;
		try {
			ipDiagnostic = ipManager.getIPDiagnostics();
			ipConnStatus = ipDiagnostic.getIPConnectionStatus();
		} catch (IPException e) {
		log("getIPConnectionStatus, getIPDiagnostics/getIPConnectionStatus IPException e.getMessage: " + e.getMessage() + "!!!!");			
			e.printStackTrace();
		}
		
	log("getIPConnectionStatus" + " ipConnStatus:" + ipConnStatus);
	log("getIPConnectionStatus end");
		
		return ipConnStatus;		
	}

    private void log(String msg){
//        System.out.println(msg);
        TestLog.info(SN+msg);
    }
}
