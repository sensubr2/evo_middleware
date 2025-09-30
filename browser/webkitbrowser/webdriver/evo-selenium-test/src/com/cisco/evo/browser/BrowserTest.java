package com.cisco.evo.browser;

import java.io.BufferedWriter;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.PrintStream;
//import java.net.MalformedURLException;
import java.net.URL;
import java.util.Iterator;
import java.util.Set;

import org.openqa.selenium.JavascriptExecutor;
import org.openqa.selenium.WebDriver;
import org.openqa.selenium.qtwebkit.QtWebKitDriver;
import org.openqa.selenium.remote.DesiredCapabilities;
import org.reflections.Reflections;

import com.cisco.evo.browser.test.EvoTestCase;
import com.cisco.evo.util.CiscoFileUtil;

public class BrowserTest {

	public static void main(String[] args) throws IOException {
		// (new BrowserTest()).executeTesCase(null, null);
		(new BrowserTest()).startTestExecution(args);
		return;
	}

	public void startTestExecution(String[] args) throws IOException {
		String hubURL = null;
		String outputPath = null;
		String inputPath = null;
		if (args.length != 3) {
			System.out.println("Need to pass following arguments ");
			System.out.println("1. STB IP Address like 10.100.88.51");
			System.out.println("2. Path for storing the results ");
			System.out.println("3. Path where the test cases (xml) are stored");
			return;
		}

		switch (args.length) {
		case 3:
			inputPath = args[2];
		case 2:
			outputPath = args[1];
		case 1:
			hubURL = "http://" + args[0] + ":9517";
			break;
		default:
			break;
		}

		// Create out Dir
		File dir = new File(outputPath);
		if (!dir.exists()) {
			dir.mkdir();
		}

		try {
			setupSystemOut(outputPath);
		} catch (FileNotFoundException e1) {
			e1.printStackTrace();
		}

		System.out.println("hubURL = " + hubURL);
		System.out.println("path = " + outputPath);

		// hubURL = "http://10.100.89.51:9517";
		// Create a new instance of the Firefox driver
		// Notice that the remainder of the code relies on the interface,
		// not the implementation.
		DesiredCapabilities capability = new DesiredCapabilities();
		capability.setCapability("browserStartWindow", "*");
		capability.setCapability("browserClass",
				"WindowWithEmbeddedViewTestWidget");
		WebDriver driver = null;
		try {
			driver = new QtWebKitDriver(new URL(hubURL), capability);
		} catch (Exception excp) {
			System.out.println(" Error in the 1st Test Case  "
					+ excp.getMessage());
		}

		inititaliseResultXML(outputPath);

		// Find all the test case and execute them
		executeTesCase(driver, outputPath, inputPath);

		finalizeResultXML(outputPath);

		// Close the browser
		((JavascriptExecutor) driver).executeScript("window.close()");

		driver.quit();
	}

	private void finalizeResultXML(String outputPath) {
		System.out.println("finalizeResultXML");
		String fileName = outputPath + "result.xml";

		try {
			BufferedWriter m_wrtResultXML1 = CiscoFileUtil
					.createNewFile(fileName);
			m_wrtResultXML1.newLine();
			m_wrtResultXML1.write("</resulttest>");
			m_wrtResultXML1.close();
		} catch (IOException e) {
			// TODO Auto-generated catch block
			
			e.printStackTrace();
		}

	}

	private void inititaliseResultXML(String outputPath) {
		System.out.println("Going to inititaliseResultXML");
		String fileName = outputPath + "result.xml";

		try {
			BufferedWriter m_wrtResultXML1 = CiscoFileUtil
					.createNewFile(fileName);
			m_wrtResultXML1.write("<resulttest>");
			System.out.println("writing <resulttest>");
			m_wrtResultXML1.newLine();
			m_wrtResultXML1.close();
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}

	}

	private void executeTesCase(WebDriver driver, String outputPath,
			String inputPath) throws IOException {
		Reflections reflections = new Reflections("com.cisco.evo.browser.test");

		Set<Class<? extends EvoTestCase>> subTypes = reflections
				.getSubTypesOf(EvoTestCase.class);

		System.out.println("subTypes = " + subTypes.size() + " "
				+ subTypes.iterator().next());
		Iterator<Class<? extends EvoTestCase>> itr = subTypes.iterator();
		while (itr.hasNext()) {
			Class<?> cl = itr.next();
			System.out.println("Class Name = " + cl.getName());
			try {
				EvoTestCase testCase = (EvoTestCase) Class
						.forName(cl.getName()).newInstance();
				if (driver != null) {
					testCase.setUp(outputPath, inputPath);
					testCase.test(driver);
					testCase.tearDown();
				}
			} catch (InstantiationException e) {
				e.printStackTrace();
			} catch (IllegalAccessException e) {
				e.printStackTrace();
			} catch (ClassNotFoundException e) {
				e.printStackTrace();
			}
		}
	}

	private void setupSystemOut(String outputPath) throws FileNotFoundException {
		File file = new File(outputPath + "Trace_Webkit.txt");
		FileOutputStream fis = new FileOutputStream(file);
		PrintStream out = new PrintStream(fis);
		System.setOut(out);
	}
}
