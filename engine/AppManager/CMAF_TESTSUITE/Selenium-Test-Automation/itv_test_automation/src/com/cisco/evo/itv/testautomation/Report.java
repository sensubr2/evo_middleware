package com.cisco.evo.itv.testautomation;

import java.util.HashSet;
import java.util.Iterator;
import java.util.Set;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * generates report json.
 */
public class Report {
	public static final String SUCCESS = "pass";
	public static final String FAILURE = "fail";

	private String page;
	private boolean result;
	private Set failureDescSet;
	private String testCaseName;
	
	public Report(){
		failureDescSet = new HashSet();
	}
	
	public void setPage(String pg){
		page = pg;
	}
	
	public void setTestCaseName(String tcName){
		testCaseName = tcName;
	}
	
	public void setResult(boolean res){
		result = res;
	}
	
	public void addFailureDescription(String desc){
		failureDescSet.add(desc);
	}

	public JSONObject toJSONObject(){
		JSONObject obj = new JSONObject();
		JSONArray failureArr = new JSONArray();
		Iterator itr = failureDescSet.iterator();
		try{
			obj.put("page", page);
			obj.put("status", (result==true?SUCCESS:FAILURE));
			obj.put("testcasename", testCaseName);
			
			while(itr.hasNext()){
				failureArr.put(itr.next());
			}
			obj.put("failureDescription", failureArr);
			
		}catch(JSONException e){
			System.out.println("Report.toJSONObject() exception : "+e.getMessage());
			obj = null;
		}
		return obj;
	}

	public static JSONObject createReportNode(Report[] reports, String dir, String file){
		JSONObject reportNode = new JSONObject();
		JSONArray arrNode = new JSONArray();
		for(int i=0; reports != null && i< reports.length; i++){
			arrNode.put(reports[i].toJSONObject());
		}

		try{
			reportNode.put("dir", dir);
			reportNode.put("file", file);
			reportNode.put("results", arrNode);
		}catch(JSONException e){
			System.out.println("Report.createReportNode() "+e.getMessage());
		}
		
		return reportNode;
	}
	
	public static String generateReport(Iterator itr){
		JSONArray resultsArr;
		JSONArray jArr = new JSONArray();
		JSONObject jObj, reportObj,testReport;
		int passCount = 0, failCount = 0;
		String report = "";
		
		while(itr.hasNext()){
			jObj = (JSONObject)itr.next();
			jArr.put(jObj);
			
			try{
				resultsArr = jObj.getJSONArray("results");
				int i = resultsArr.length();
				for(int j=0; j<i;j++){
					reportObj = (JSONObject)resultsArr.get(j);
					if(SUCCESS.equals(reportObj.getString("status"))){
						passCount++;
					}else{
						failCount++;
					}
					
				}
			}catch(JSONException ex){
				System.out.println("Report.generateReport() cannot get 'results' or 'status'. : "+ex.getMessage());
				failCount++;
			}
		}
		
		testReport = new JSONObject();
		jObj = new JSONObject();
		try{
			jObj.put("passCount", passCount);
			jObj.put("failCount", failCount);
			jObj.put("status", failCount>0?FAILURE:(passCount>0?SUCCESS:""));
			testReport.put("testSummary", jObj);
			testReport.put("testDetails", jArr);
			
			report = testReport.toString();
		}catch(JSONException ex){
			System.out.println("Report.generateReport() exception in preparing json, "+ex.getMessage());
		}
		
		System.out.println("Report.generateReport() output:");
		System.out.println(report);
		return report;
	}
}
