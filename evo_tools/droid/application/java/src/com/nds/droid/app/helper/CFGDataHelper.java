package com.nds.droid.app.helper;

import java.io.IOException;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.droid.DroidConfig;

public class CFGDataHelper {

	private int status = 0;
	// Actual TS
	private int actTS_SD_CLR_Service = 0;
	private int actTS_SD_SCR_Service = 0;
	private int actTS_HD_CLR_Service = 0;
	private int actTS_HD_SCR_Service = 0;
	private int actTS_Radio_Service = 0;
	private int actTS_Default_Service = 0; // any service from actual TS
	// Other TS
	private int othTS_SD_CLR_Service = 0;
	private int othTS_SD_SCR_Service = 0;
	private int othTS_HD_CLR_Service = 0;
	private int othTS_HD_SCR_Service = 0;
	private int othTS_Radio_Service = 0;
	private int othTS_Default_Service = 0; // any service from other TS
	private int high_Parental_Service = 0;
	private int without_EIT_Serivce = 0;
	private int numEITDays = 0;
	private int bootUpTime = 0;


	public CFGDataHelper() {
		DroidConfig droidCfg = new DroidConfig();
		try {
			/**
			 * open "droid.cfg" file
			 */
			status = droidCfg.openDroidCfgFile();
			TestLog.debug("cfg file open status: " + status);

			if (status == JNI.OK) {

				/**
				 * get cfg param values
				 */
				actTS_SD_CLR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"ACT_TS_SD_CLR_SERVICE");

				actTS_SD_SCR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"ACT_TS_SD_SCR_SERVICE");

				actTS_HD_CLR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"ACT_TS_HD_CLR_SERVICE");

				actTS_HD_SCR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"ACT_TS_HD_SCR_SERVICE");

				actTS_Radio_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"ACT_TS_RADIO_SERVICE");

				actTS_Default_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"ACT_TS_DEFAULT_SERVICE");

				othTS_SD_CLR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"OTH_TS_SD_CLR_SERVICE");

				othTS_SD_SCR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"OTH_TS_SD_SCR_SERVICE");

				othTS_HD_CLR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"OTH_TS_HD_CLR_SERVICE");

				othTS_HD_SCR_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"OTH_TS_HD_SCR_SERVICE");

				othTS_Radio_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"OTH_TS_RADIO_SERVICE");

				othTS_Default_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"OTH_TS_DEFAULT_SERVICE");
				high_Parental_Service = droidCfg.getInteger("SERVICE_NUMBER",
						"HIGH_PARENTAL_SERVICE");
				without_EIT_Serivce   = droidCfg.getInteger("SERVICE_NUMBER",
						"WITHOUT_EIT_SERVICE");
				numEITDays = droidCfg.getInteger("EIT_INFO",
						"NUM_EIT_DAYS");

				bootUpTime = droidCfg.getInteger("PA",
						"BOOTUP_TIME");

				/**
				 * close "droid.cfg" file
				 */
				status = droidCfg.closeFile();
				TestLog.debug("cfg file close status: " + status);
			}

		} catch (IOException e) {
			TestLog.debug("CfgHelper: IOException: " + e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("CfgHelper: InvalidParameterException: "
					+ e.getMessage());
			e.printStackTrace();
		}
	}

	public int getNumEITDays() {
		return numEITDays;
	}

	public int getActTS_SD_CLR_Service() {
		return actTS_SD_CLR_Service;
	}

	public int getActTS_SD_SCR_Service() {
		return actTS_SD_SCR_Service;
	}

	public int getActTS_HD_CLR_Service() {
		return actTS_HD_CLR_Service;
	}

	public int getActTS_HD_SCR_Service() {
		return actTS_HD_SCR_Service;
	}

	public int getActTS_Radio_Service() {
		return actTS_Radio_Service;
	}

	public int getActTS_Default_Service() {
		return actTS_Default_Service;
	}

	public int getOthTS_SD_CLR_Service() {
		return othTS_SD_CLR_Service;
	}

	public int getOthTS_SD_SCR_Service() {
		return othTS_SD_SCR_Service;
	}

	public int getOthTS_HD_CLR_Service() {
		return othTS_HD_CLR_Service;
	}

	public int getOthTS_HD_SCR_Service() {
		return othTS_HD_SCR_Service;
	}


	public int getOthTS_Radio_Service() {
		return othTS_Radio_Service;
	}

	public int getOthTS_Default_Service() {
		return othTS_Default_Service;
	}

	public int getHigh_Parental_Service() {
		return high_Parental_Service;
	}

	public int getService_Without_EIT() {
		return without_EIT_Serivce;
	}

	public int getWithout_EIT_Serivce() {
		return without_EIT_Serivce;
	}

	public int getBootUpTime() {		
		return bootUpTime ;
	}

}
