package com.nds.droid.app.helper.toolValidation;

import java.util.Hashtable;

public class BoxInfo {

	private int totalEntriesCount = -1;
	private String boxName = null;
	private Hashtable eventInfoList = null;
	
	public BoxInfo(){
		//eventInfoList = new Vector();
	}
	
	public int getTotalEntriesCount() {
		return totalEntriesCount;
	}

	public void setTotalEntriesCount(int totalEntriesCount) {
		this.totalEntriesCount = totalEntriesCount;
	}

	public String getBoxName() {
		return boxName;
	}
	public void setBoxName(String boxName) {
		this.boxName = boxName;
	}
	public Hashtable getEventInfoList() {
		return eventInfoList;
	}
	public void setEventInfoList(Hashtable eventInfoList) {
		this.eventInfoList = eventInfoList;
	}
	
}
