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

/**
 * reads test configurations from the config file.
 */
public class Config {
	public static final String KEY_URL = "url";
	public static final String KEY_RESULT = "result";
	public static final String KEY_ELEMENT_IDS = "elementIDs";
	public static final String KEY_ELEMENT_VALUES = "elementValues";
	public static final String KEY_WAIT_FOR_SECONDS = "waitForSec";
	public static final String KEY_TESTCASE_NAME = "testCaseName";
	
	String url = null;
	Hashtable result = null;
	int waitForSec = 0;
	String testCaseName = null;

	public static String readConfigFile(File file) {
		System.out.println("reading " + file);
		String jsonString = null;
		BufferedReader br = null;
		StringBuilder configFileContent = new StringBuilder();
		try {
			FileReader fr = new FileReader(file);
			String line = null;
			br = new BufferedReader(fr);
			while(null != (line = br.readLine())){
				configFileContent.append(line);
			}

			jsonString = configFileContent.toString();
		} catch (IOException e) {
			System.out.println("Config.readConfigFile(): error reading "
					+ file.getName() + ", " + e.getMessage());
		} finally{
			if(br != null){
				try{
					br.close();
				}catch(IOException e){
					System.out.println("Config.readConfigFile(): error closing file "+ file.getName()+", "+e.getMessage());
				}
			}
		}
		return jsonString;
	}

	public static Config[] prepareConfigFromJSON(File file) {

		String jsonString = readConfigFile(file);

		System.out.println("parsing :");
		System.out.println(jsonString);
		Config[] configArr = null, configArrResult = null;
		try {
			JSONArray jArr = new JSONArray(jsonString);
			System.out.println("number of tests: " + jArr.length());
			if (jArr.length() > 0) {
				configArr = new Config[jArr.length()];
				for (int i = 0; i < configArr.length; i++) {
					Hashtable resultsHT = new Hashtable();
					JSONObject jObj = (JSONObject) jArr.get(i);
					String name = jObj.getString(KEY_URL);
					int waitForSec = jObj.getInt(KEY_WAIT_FOR_SECONDS);
					String testcasename = jObj.getString(KEY_TESTCASE_NAME);
					
					JSONObject results = jObj.getJSONObject(KEY_RESULT);
					JSONArray eleIDs = results.getJSONArray(KEY_ELEMENT_IDS);
					JSONArray eleVals = results
							.getJSONArray(KEY_ELEMENT_VALUES);
					for (int j = 0; j < eleIDs.length(); j++) {
						if (j < eleVals.length()) {
							resultsHT.put(eleIDs.getString(j),
									eleVals.getString(j));
						} else {
							resultsHT.put(eleIDs.getString(j), null);
						}
					}
					configArr[i] = new Config(name, waitForSec, resultsHT, testcasename);
				}

			}
			configArrResult = configArr; 

		} catch (JSONException e) {
			System.out.println("Config.prepareConfigFromJSON(): error parsing json, "
					+ e.getMessage());
		}

		return configArrResult;
	}

	public Config(String url, int waitForSec, Hashtable results, String testCaseName) {
		this.url = url;
		this.result = results;
		this.waitForSec = waitForSec;
		this.testCaseName = testCaseName;
	}
	
	public String getUrl(){
		return url;
	}
	
	public String getTestCaseName(){
		return testCaseName;
	}	
	public int getWaitForMilliSeconds(){
		return waitForSec * 1000;
	}
	
	public Enumeration getElementIDs(){
		return result.keys();
	}
	
	public String getElementValue(String key){
		return (String)result.get(key);
	}
	
}
