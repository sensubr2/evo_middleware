package com.cisco.evo.browser.test;

import java.io.BufferedWriter;
import java.io.IOException;
import org.openqa.selenium.WebDriver;

import com.cisco.evo.util.CiscoFileUtil;

public abstract class EvoTestCase {

	private int m_TotalTestCases = 0;
	private int m_TotalPassed = 0;
	String m_TestName;
	BufferedWriter m_wrtResultXML = null;

	/*
	 * Method to setup the test case
	 */
	public void setUp(String outputPath, String inputPath) throws IOException {
		String fileName = outputPath + "result.xml";
		m_wrtResultXML = CiscoFileUtil.createNewFile(fileName);
	}

	/*
	 * Method to execute the test case
	 */
	public void test(WebDriver driver) {

	}

	/*
	 * Method to teardown the test case
	 */
	public void tearDown() throws IOException {
		m_wrtResultXML.write("<result name=\"" + m_TestName + "\" total=\""
				+ m_TotalTestCases + "\" passed=\"" + m_TotalPassed + "\" /> \n");

		m_wrtResultXML.close();
	}

	protected void success() {
		m_TotalTestCases++;
		m_TotalPassed++;
	}

	protected void failed() {
		m_TotalTestCases++;
	}

	protected void testName(String testName) {
		m_TestName = testName;
	}
}
