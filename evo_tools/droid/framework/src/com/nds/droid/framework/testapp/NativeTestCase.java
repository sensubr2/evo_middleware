package com.nds.droid.framework.testapp;

public abstract class NativeTestCase extends TestCase {

	protected int testCaseID = 0;
	
	public void setTestCaseID(int testCaseID){
		
		this.testCaseID = testCaseID;
	}

}
