package com.nds.droid.framework.parser;

public class TestIDInfo {

	private String name;

	private int nativeID = -1;

	public void setName(String name) {
		this.name = name;

	}

	public String getName() {
		return name;
	}

	public void setNativeID(int id) {
		this.nativeID = id;
	}

	public int getNativeID() {
		return nativeID;
	}
}
