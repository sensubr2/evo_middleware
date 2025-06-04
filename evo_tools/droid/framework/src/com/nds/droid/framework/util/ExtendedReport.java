/**
 * 
 */
package com.nds.droid.framework.util;

/**
 * @author gururajb
 *
 */
public class ExtendedReport extends Report{
	
	private int totalCount = 0;
		
	private int passCount = 0;
	
	private int failCount = 0;
	
	private int errorCount = 0;

	private int suiteCount = 0;
	
	ExtendedReport(int passCount, int failCount, int errorCount, int totalCount, int suiteCount, String name, int scenario, boolean result){
		super(scenario, result, name);
		this.passCount = passCount;
		this.failCount = failCount;
		this.errorCount = errorCount;
		this.totalCount = totalCount;
		this.suiteCount = suiteCount;
		this.name = name;
	}
	
	public int getTotalTestCasesExecuted()	{
		return totalCount;		
	}
	
	public int getTotalPassCount()	{
		return this.passCount;
	}
	
	public int getTotalFailCount()	{
		return this.failCount;
	}
	
	public int getTotalErrorCount()	{
		return this.errorCount;
	}

	public int getTotalSuiteCount()   {
		return suiteCount;
	}
}
