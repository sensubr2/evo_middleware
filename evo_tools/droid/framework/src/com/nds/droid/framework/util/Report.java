/**
 * 
 */
package com.nds.droid.framework.util;

/**
 * @author gururajb
 *
 */
public class Report {
	
	private int scenario = 0;
	
	public static final int TESTCASE_REPORT = 1;
	
	public static final int SUITE_REPORT = 2;
	
	public static final int COMPLETE_REPORT = 3;
	
	private boolean result = true;
	
	protected String name = null;
	
	/**
	 * @param scenario
	 * @param result
	 * @param name
	 */
	public Report(int scenario, boolean result, String name) {
		this.scenario = scenario;
		this.result = result;
		this.name = name;
	}	
	
	public boolean isPassed() {
		return result;
	}
	
	/**
	 * @return the scenarioName
	 */
	public String getName() {
		return name;
	}
	
	/**
	 * @return the scenario
	 */
	public int getScenario() {
		return scenario;
	}
}
