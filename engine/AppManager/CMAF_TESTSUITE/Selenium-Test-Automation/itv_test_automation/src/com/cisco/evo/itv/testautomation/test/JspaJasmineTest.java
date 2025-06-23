package com.cisco.evo.itv.testautomation.test;

import java.io.BufferedWriter;
import java.io.IOException;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;
import org.openqa.selenium.JavascriptExecutor;
import org.openqa.selenium.WebDriver;
import org.openqa.selenium.support.ui.ExpectedCondition;
import org.openqa.selenium.support.ui.WebDriverWait;

import com.cisco.evo.itv.testautomation.MainConfig;
import com.cisco.evo.itv.testautomation.test.*;

public class JspaJasmineTest implements EvoTestCase {
	private static final int JSPA_TIMEOUT_VALUE_IN_SECS = 60;
	BufferedWriter m_wrt = null;
	private static MainConfig mconfig;

	@Override
	public void setUp(String outputPath, String inputPath, MainConfig mconfig) {
		try {
			this.mconfig = mconfig;
			m_wrt = CiscoFileUtil.createNewFile(mconfig.getJasmineReportFilePath());
		} catch (IOException e1) {
			// TODO Auto-generated catch block
			e1.printStackTrace();
		}
	}

	@Override
	public void tearDown() {
		try {
			m_wrt.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
	}

	@Override
	public void test(WebDriver driver) {

		System.out.println("Executing the JSPA Unit Tests");
		driver.get(mconfig.getJSPAURL());

		(new WebDriverWait(driver, JSPA_TIMEOUT_VALUE_IN_SECS))
				.until(new ExpectedCondition<Boolean>() {
					public Boolean apply(WebDriver driver) {
						boolean condt = false;
						String content = (String) ((JavascriptExecutor) driver)
								.executeScript("return window.jsApiReporter.status()");
						System.out.println("content = " + content);
						if (content.compareTo("done") == 0) {
							condt = true;
						}
						return condt;
					}
				});
		System.out.println("JSPA Unit Tests completed");
		try {
			writeOutput(driver);
			Thread.sleep(4000);//  To display the results for sometime.
		} catch (IOException e) {
			e.printStackTrace();
		}catch (InterruptedException e) {
			e.printStackTrace();
		}

	}

	private void writeOutput(WebDriver driver) throws IOException {
		String suites = (String) ((JavascriptExecutor) driver)
				.executeScript("return window.jsApiReporter.suitesString()");

		try {
			JSONObject json = new JSONObject(suites);
			m_wrt.write("<jspa>");
			newLine();
			for (int i = 0; i < json.length(); i++) {
				JSONObject obj1 = json.getJSONObject("suite" + (i + 1));
				m_wrt.write("<suite ");
				m_wrt.write("id=\"" + obj1.getString("id") + "\" ");
				m_wrt.write("status=\"" + obj1.getString("status") + "\" ");
				m_wrt.write("name=\"" + obj1.getString("fullName") + "\" ");
				m_wrt.write(">");
				newLine();

				JSONArray specArr = obj1.getJSONArray("specs");
				for (int j = 0; j < specArr.length(); j++) {
					JSONObject spec = specArr.getJSONObject(j);
					m_wrt.write("<spec ");
					m_wrt.write("id=\"" + spec.getString("id") + "\" ");
					m_wrt.write("status=\"" + spec.getString("status") + "\" ");
					m_wrt.write("name=\"" + spec.getString("fullName") + "\" ");
					// failedExpectations - Ignored
					m_wrt.write(">");
					m_wrt.write("</spec>");
					newLine();
				}
				m_wrt.write("</suite>");
				newLine();
			}
			m_wrt.write("</jspa>");
			newLine();
		} catch (JSONException e) {
			e.printStackTrace();
		}
	}

	private void newLine() throws IOException {
		m_wrt.write("\n");
	}
}