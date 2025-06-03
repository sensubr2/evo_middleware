package com.nds.droid.framework.util;

public interface ResultScreen{
    
    public void draw(String testStatus, String testID);
    
    public void showMessage(String message);

    public void setTestCaseCount(int testCaseCount);
    /**
     * Overridden Method to accept exCnt to update 
     * executeCount in AppResultScreen file while handling
     * reboor scenario
     */
    public void setTestCaseCount(int testCaseCount, int exCnt);

    public void setMasterConfigFileName(String name);

}
