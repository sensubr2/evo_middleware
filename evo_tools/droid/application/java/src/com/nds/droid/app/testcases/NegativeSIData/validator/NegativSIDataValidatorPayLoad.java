package com.nds.droid.app.testcases.NegativeSIData.validator;

import java.util.Hashtable;

import com.nds.epg.globalsearch.GlobalSearchResultList;

/**
 * The Payload for the Negative SI data which can be used for different kind of validation.
 * 
 * @author Subrata Saha
 *
 */
public class NegativSIDataValidatorPayLoad {
	private int windowStartTime = -1;
	private int windowEndTime = -1;
	private GlobalSearchResultList serachResultList = null;
	private Hashtable serviceList = null;
	
	public int getWindowStartTime() {
		return windowStartTime;
	}
	
	public void setWindowStartTime(int windowStartTime) {
		this.windowStartTime = windowStartTime;
	}
	
	public int getWindowEndTime() {
		return windowEndTime;
	}
	
	public void setWindowEndTime(int windowEndTime) {
		this.windowEndTime = windowEndTime;
	}
	
	public GlobalSearchResultList getSerachResultList() {
		return serachResultList;
	}
	
	public void setSerachResultList(GlobalSearchResultList serachResultList) {
		this.serachResultList = serachResultList;
	}
	
	public Hashtable getServiceList() {
		return serviceList;
	}
	
	public void setServiceList(Hashtable serviceList) {
		this.serviceList = serviceList;
	}
}
