package com.cisco.evo.itv.testautomation.test;

import org.openqa.selenium.WebDriver;
import com.cisco.evo.itv.testautomation.MainConfig;

public interface EvoTestCase {

	/*
	 * Method to setup the test case
	 */
	public void setUp(String outputPath, String inputPath, MainConfig mconfig);

	/*
	 * Method to execute the test case
	 */
	public void test(WebDriver driver);

	/*
	 * Method to teardown the test case
	 */
	public void tearDown();
}
