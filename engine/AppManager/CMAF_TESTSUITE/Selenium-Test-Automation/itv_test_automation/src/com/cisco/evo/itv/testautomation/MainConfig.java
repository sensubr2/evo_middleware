package com.cisco.evo.itv.testautomation;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.IOException;
import java.util.Enumeration;
import java.util.Hashtable;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import com.cisco.evo.itv.testautomation.Config;
/**
 * reads test configurations from the config file.
 */
public class MainConfig {
	public static final String KEY_SERVERIPADDRESS = "serverIPAddress";
	public static final String KEY_JASMINEREPORTPATH = "jasmineReportFilePath";
	public static final String KEY_JSPAURL = "webkitJSPAURL";

	String serverIPAddress = null;
	String jasmineReportFilePath = null;
	String jspaURL = null;

	private static String readConfigFile(String filePath) {
		File f = new File(filePath);
		return Config.readConfigFile(f);
	}

	public static MainConfig prepareMainConfigFromJSON(String filePath) {

		String jsonString = readConfigFile(filePath);

		System.out.println("parsing :");
		System.out.println(jsonString);
		MainConfig mainconfig = null;
		
		try {
			JSONArray jArr = new JSONArray(jsonString);
					System.out.println("number of config items: " + jArr.length());
					JSONObject jObj = (JSONObject) jArr.get(0);
					String serverIPAddress = jObj.getString(KEY_SERVERIPADDRESS);
					String jasmineReportFilePath = jObj.getString(KEY_JASMINEREPORTPATH);
					String jspaURL = jObj.getString(KEY_JSPAURL);
					
					mainconfig = new MainConfig(serverIPAddress, jasmineReportFilePath, jspaURL);


		} catch (JSONException e) {
			System.out.println("MainConfig.prepareMainConfigFromJSON(): error parsing json, "
					+ e.getMessage());
		}

		return mainconfig;
	}

	public MainConfig(String serverIPAddress, String jasmineReportFilePath, String jspaURL) {
		this.serverIPAddress = serverIPAddress;
		this.jasmineReportFilePath = jasmineReportFilePath;
		this.jspaURL = jspaURL;
	}
	
	public String getserverIPAddress(){
		return serverIPAddress;
	}
	
	public String getJasmineReportFilePath(){
		return jasmineReportFilePath;
	}	
	
	public String getJSPAURL(){
		return jspaURL;
	}	
}
