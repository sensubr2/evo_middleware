package com.cisco.evo.browser.test;

import java.io.BufferedWriter;
import java.io.File;
import java.io.IOException;
import java.text.DateFormat;
import java.text.SimpleDateFormat;
import java.util.Calendar;

import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
//import javax.xml.parsers.ParserConfigurationException;

import org.openqa.selenium.By;
import org.openqa.selenium.WebDriver;
import org.openqa.selenium.WebElement;
import org.w3c.dom.Document;
import org.w3c.dom.Element;

import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
//import org.xml.sax.SAXException;

import com.cisco.evo.util.CiscoFileUtil;

public class WebContentTest extends EvoTestCase {

	BufferedWriter m_wrtOutXML = null;
	String m_testCasePath = null;

	private static final String TEST_RESULT_XSLT_NAME = "TestResultFormat.xslt";
	private static final String RESULT_PASS = "Passed";
	private static final String RESULT_FAIL = "Failed";

	public void setUp(String outputPath, String inputPath) {
		testName("WebContent Test");
		try {
			super.setUp(outputPath, inputPath);

			m_testCasePath = inputPath;
			File input = new File(m_testCasePath);
			System.out.println("Input Dir Path - " + input.getParent());

			File source = new File(input.getParent() + "\\"
					+ TEST_RESULT_XSLT_NAME);
			File desc = new File(outputPath + TEST_RESULT_XSLT_NAME);
			CiscoFileUtil file = new CiscoFileUtil();
			file.copyFile(source, desc);
			m_wrtOutXML = CiscoFileUtil.createNewFile(outputPath
					+ "webtest.xml");
			writeXMLHeader();

		} catch (IOException e1) {
			e1.printStackTrace();
		}
	}

	public void test(WebDriver driver) {

		DocumentBuilderFactory docBuilderFactory = DocumentBuilderFactory
				.newInstance();
		DocumentBuilder docBuilder;
		try {
			docBuilder = docBuilderFactory.newDocumentBuilder();
			Document doc = docBuilder.parse(m_testCasePath);

			NodeList listOfTests = doc.getElementsByTagName("test");
			int totaltests = listOfTests.getLength();
			System.out.println("Total no of Test cases : " + totaltests);
			for (int i = 0; i < totaltests; i++) {
				Node node = listOfTests.item(i);
				final String xmlId = ((Element) node)
						.getElementsByTagName("group").item(0).getChildNodes()
						.item(0).getNodeValue().trim();
				if (node.getNodeType() == Node.ELEMENT_NODE) {
					Element ele = (Element) node;
					String strUrl = ele.getElementsByTagName("url").item(0)
							.getChildNodes().item(0).getNodeValue().trim();

					System.out.println("URL = " + strUrl);

					driver.get(strUrl);

					if (xmlId.equals("IdText")) {
						executeIdText(driver, strUrl, node);
					} else if (xmlId.equals("FrameRate")) {
						executeFrameText(driver, strUrl, node);
					} else if (xmlId.equals("SSLtest")) {
						executeSSltext(driver, strUrl, node);
					} else if (xmlId.equals("CSSElementPropTest")) {
						executeCSS3Text(driver, strUrl, node);
					} else if (xmlId.equals("CSSClassPropTest")) {
						executeCSS3classText(driver, strUrl, node);
					} else if (xmlId.equals("MEMOERYusedJSHeapSize")) {
						executeMEMOERYusedJSHeapSize(driver, strUrl, node);
					} else if (xmlId.equals("MEMOERYusedGraphicsHeapSize")) {
						executeMEMOERYusedGraphicsHeapSize(driver, strUrl, node);
					} else if (xmlId.equals("MEMOERYusedSystemHeapSize")) {
						executeMEMOERYusedSystemHeapSize(driver, strUrl, node);
					} else {
						System.out.println("Id not found " + xmlId);
					}
				}
			}
		} catch (Exception excp) {
			System.out.println(" Error in Test Case  " + excp.getMessage());
		} finally {
			System.out.println("Tests Run Successfully");
			try {
				m_wrtOutXML.write("</testcase>");
				m_wrtOutXML.newLine();
				m_wrtOutXML.close();
			} catch (IOException e) {
				e.printStackTrace();
			}
		}
	}

	public void tearDown() throws IOException {
		super.tearDown();
		try {
			/*
			 * m_wrtOutXML.write("</testcase>"); m_wrtOutXML.newLine();
			 */
			m_wrtOutXML.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
	}

	private void writeXMLHeader() throws IOException {
		m_wrtOutXML
				.write("<?xml version=\"1.0\" encoding=\"UTF-8\"?><?xml-stylesheet type='text/xsl' href= '"
						+ TEST_RESULT_XSLT_NAME + "'?>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<testcase>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<product>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<name>" + "NewCo STB AUTOMATION");
		m_wrtOutXML.write("</name>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("</product>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<tracelog>" + "Trace_Webkit.txt");
		m_wrtOutXML.write("</tracelog>");
		m_wrtOutXML.newLine();
	}

	private void executeIdText(WebDriver driver, String strUrl, Node node)
			throws IOException, InterruptedException {
		System.out.println("START ID test execution");
		final String xmlValue = ((Element) node).getElementsByTagName("value")
				.item(0).getChildNodes().item(0).getNodeValue().trim();
		final String xmlId = ((Element) node).getElementsByTagName("id")
				.item(0).getChildNodes().item(0).getNodeValue().trim();

		Thread.sleep(5000);

		WebElement resultElement = driver.findElement(By.id(xmlId));

		System.out.println("Page title is: " + driver.getTitle());
		System.out.println("Output Result from page: "
				+ resultElement.getText());
		System.out.println("Comapred Value: " + xmlValue);

		String result = null;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());

		if (resultElement.getText().equals(xmlValue)) {
			result = RESULT_PASS;

			if (result.matches("Passed")) {
				super.success();
			} else {
				super.failed();
			}

		} else {
			result = RESULT_FAIL;
		}

		writingXML(strUrl, result, date);
		System.out.println("FINISH ID test execution");
	}

	private void executeFrameText(WebDriver driver, String strUrl, Node node)
			throws IOException, InterruptedException {
		System.out.println("START FRAME test execution");

		final String xmlId = ((Element) node).getElementsByTagName("id")
				.item(0).getChildNodes().item(0).getNodeValue().trim();

		Thread.sleep(15000);

		WebElement resultElement = driver.findElement(By.id(xmlId));
		System.out.println("Page title: " + driver.getTitle());
		System.out.println("Output Result from page: "
				+ resultElement.getText());

		String result = null;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());

		final String valueMin = ((Element) node)
				.getElementsByTagName("value-Min").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		final String valueMax = ((Element) node)
				.getElementsByTagName("value-Max").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		Thread.sleep(3000);
		String str = resultElement.getText();
		String str1 = valueMin;
		String str2 = valueMax;
		double Min = Integer.parseInt(str1);
		double Max = Integer.parseInt(str2);
		String number = "";
		//System.out.println("Str Val" + str);
		for (int i = 0; i < str.length(); i++) {
			char a = str.charAt(i);
			if (Character.isDigit(a) || ('.' == a)) {
				number = number + a;
				//System.out.println("Print Number"+ number);
			}
		}
		double i = Double.parseDouble(number);// .parseInt(number);
		System.out.println("Output " + i + " Min FPS " + Min + " Max FPS "
				+ Max);
		if (Min <= i && Max >= i) {
			result = RESULT_PASS;

			if (result.matches("Passed")) {
				super.success();
			} else {
				super.failed();
			}
		} else {
			result = RESULT_FAIL;
		}

		writingXML(strUrl, result, date);
		System.out.println("FINISH FRAME test execution");
	}

	private void executeSSltext(WebDriver driver, String strUrl, Node node)
			throws IOException, InterruptedException {
		System.out.println("SSL test execution");
		final String xmlValue = ((Element) node).getElementsByTagName("value")
				.item(0).getChildNodes().item(0).getNodeValue().trim();
		final String xmlId = ((Element) node).getElementsByTagName("id")
				.item(0).getChildNodes().item(0).getNodeValue().trim();

		Thread.sleep(30000);

		WebElement resultElement = driver.findElement(By.id(xmlId));

		System.out.println("Page title is: " + driver.getTitle());
		System.out.println("Output Result from page: "
				+ resultElement.getAttribute("id"));
		System.out.println("Comapred Value: " + xmlValue);

		String result = null;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());

		if (resultElement.getAttribute("id").equals(xmlValue)) {
			result = RESULT_PASS;

			if (result.matches("Passed")) {
				super.success();
			} else {
				super.failed();
			}
		} else {
			result = RESULT_FAIL;
		}

		writingXML(strUrl, result, date);
		System.out.println("SSL test execution");
	}

	private void executeCSS3Text(WebDriver driver, String strUrl, Node node)
			throws IOException, InterruptedException {
		System.out.println("CSS3 test execution");
		String result = null;
		Boolean result1 = false;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());
		NodeList nList = ((Element) node).getElementsByTagName("case");

		int len = nList.getLength();

		for (int i = 0; i < len; i++) {

			Node nNode = nList.item(i);

			Element eElement = (Element) nNode;
			WebElement resultElement = driver.findElement(By.id("div1"));
			Thread.sleep(5000);
			/* Results from XML */
			String str = eElement.getAttribute("id");
			String str1 = eElement.getAttribute("value1");
			String str2 = eElement.getAttribute("value2");
			String str3 = eElement.getAttribute("value3");
			String str4 = eElement.getAttribute("value4");
			/* Results from page */
			String str5 = resultElement.getCssValue("font-size");
			String str6 = resultElement.getCssValue("text-align");
			String str7 = resultElement.getCssValue("color");
			String str8 = resultElement.getCssValue("font-style");

			if (str.matches("div1")
					&& (str1.equals(str5) && (str3.equals(str6)
							&& (str2.equals(str7)) && (str4.equals(str8))))) {
				if (resultElement.getCssValue("text-align").equals(str3)) {
					result1 = true;
				} else {
					result1 = false;
					System.out.println("resultFailed : ");
				}
			}

			if (result1 == true) {
				result = RESULT_PASS;

				if (result.matches("Passed")) {
					super.success();
				} else {
					super.failed();
				}
			} else {
				result = RESULT_FAIL;
			}
		}
		writingXML(strUrl, result, date);
		System.out.println("CSS3 test execution");
	}

	private void executeCSS3classText(WebDriver driver, String strUrl, Node node)
			throws IOException, InterruptedException {
		System.out.println("CSS3 test execution");
		String result = null;
		Boolean result1 = false;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());
		NodeList nList = ((Element) node).getElementsByTagName("case");

		int len = nList.getLength();

		for (int i = 0; i < len; i++) {

			Node nNode = nList.item(i);

			Element eElement = (Element) nNode;
			WebElement resultElement = driver.findElement(By
					.className("margin"));
			Thread.sleep(5000);
			String str = eElement.getAttribute("class");
			String str1 = eElement.getAttribute("margin-top");
			String str2 = eElement.getAttribute("margin-bottom");
			String str3 = eElement.getAttribute("margin-right");
			String str4 = eElement.getAttribute("margin-left");
			String str5 = eElement.getAttribute("font-weight");
			String str6 = eElement.getAttribute("width");
			String str7 = eElement.getAttribute("height");
			String str8 = eElement.getAttribute("border-style");
			String str9 = eElement.getAttribute("border-width");
			String str10 = eElement.getAttribute("border-left-color");
			String str11 = eElement.getAttribute("border-right-color");
			String str12 = eElement.getAttribute("border-bottom-color");
			String str13 = eElement.getAttribute("border-top-color");
			String str14 = eElement.getAttribute("line-height");
			String str15 = eElement.getAttribute("border-width1");
			String str16 = eElement.getAttribute("vertical-align");
			String str33 = eElement.getAttribute("white-space");
			String str35 = eElement.getAttribute("text-decoration");
			String str36 = eElement.getAttribute("border-radius");
			System.out.println("str " + str);
			String str17 = resultElement.getCssValue("margin-top");
			String str18 = resultElement.getCssValue("margin-bottom");
			String str19 = resultElement.getCssValue("margin-right");
			String str20 = resultElement.getCssValue("margin-left");
			String str21 = resultElement.getCssValue("font-weight");
			String str22 = resultElement.getCssValue("width");
			String str23 = resultElement.getCssValue("height");
			String str24 = resultElement.getCssValue("border-style");
			String str25 = resultElement.getCssValue("border-width");
			String str26 = resultElement.getCssValue("border-left-color");
			String str27 = resultElement.getCssValue("border-right-color");
			String str28 = resultElement.getCssValue("border-bottom-color");
			String str29 = resultElement.getCssValue("border-top-color");
			String str30 = resultElement.getCssValue("line-height");
			String str31 = resultElement.getCssValue("border-width");
			String str32 = resultElement.getCssValue("vertical-align");
			String str34 = resultElement.getCssValue("white-space");
			String str37 = resultElement.getCssValue("text-decoration");
			String str38 = resultElement.getCssValue("border-radius");

			if (str.equals("margin")
					&& (str1.equals(str17) && (str2.equals(str18)
							&& (str3.equals(str19)) && (str4.equals(str20))
							&& (str5.equals(str21)) && (str6.equals(str22))
							&& (str7.equals(str23)) && (str8.equals(str24))
							&& (str9.equals(str25)) && (str10.equals(str26))
							&& (str11.equals(str27)) && (str12.equals(str28)) && (str13
							.equals(str29) && (str14.equals(str30) && (str15
							.equals(str31) && (str16.equals(str32) && (str33
							.equals(str34) && (str35.equals(str37) && (str36
							.equals(str38))))))))))) {
				if (resultElement.getCssValue("margin-top").equals(str1)) {
					result1 = true;
				} else {
					result1 = false;
					System.out.println("resultFailed : ");
				}
			}

			if (result1 == true) {
				result = RESULT_PASS;

				if (result.matches("Passed")) {
					super.success();
				} else {
					super.failed();
				}
			} else {
				result = RESULT_FAIL;
			}
		}
		writingXML(strUrl, result, date);
		System.out.println("CSS3 test execution");
	}

	private void executeMEMOERYusedJSHeapSize(WebDriver driver, String strUrl,
			Node node) throws IOException, InterruptedException {
		System.out.println("MEMORY test execution");

		final String xmlId = ((Element) node).getElementsByTagName("id")
				.item(0).getChildNodes().item(0).getNodeValue().trim();

		Thread.sleep(5000);

		WebElement resultElement = driver.findElement(By.id(xmlId));

		driver.findElement(By.xpath("/html/body/input")).click();
		Thread.sleep(1000);
		resultElement = driver.findElement(By.id("mem"));
		System.out.println("Page title: " + driver.getTitle());
		System.out.println("usedJSHeapSize: " + resultElement.getText());

		String result = null;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());

		final String valueMin = ((Element) node)
				.getElementsByTagName("value-Min").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		final String valueMax = ((Element) node)
				.getElementsByTagName("value-Max").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		Thread.sleep(5000);
		String str = resultElement.getText();
		String str1 = valueMin;
		String str2 = valueMax;
		int Min = Integer.parseInt(str1);
		int Max = Integer.parseInt(str2);
		String number = "";
		for (int i = 0; i < str.length(); i++) {
			char a = str.charAt(i);
			if (Character.isDigit(a)) {
				number = number + a;
			}
		}
		int i = Integer.parseInt(number);
		System.out.println("Output " + i + " Min FPS " + Min + " Max FPS "
				+ Max);
		if (Min <= i && Max >= i) {
			result = RESULT_PASS;

			if (result.matches("Passed")) {
				super.success();
			} else {
				super.failed();
			}
		} else {
			result = RESULT_FAIL;
		}

		writingXML(strUrl, result, date);
		System.out.println("MEMORY test execution");
	}

	private void executeMEMOERYusedGraphicsHeapSize(WebDriver driver,
			String strUrl, Node node) throws IOException, InterruptedException {
		System.out.println("MEMORY test execution");

		final String xmlId = ((Element) node).getElementsByTagName("id")
				.item(0).getChildNodes().item(0).getNodeValue().trim();

		Thread.sleep(5000);

		WebElement resultElement = driver.findElement(By.id(xmlId));

		driver.findElement(By.xpath("/html/body/input")).click();
		Thread.sleep(1000);
		resultElement = driver.findElement(By.id("mem1"));
		System.out.println("Page title: " + driver.getTitle());
		System.out.println("usedGraphicsHeapSize: " + resultElement.getText());

		String result = null;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());

		final String valueMin = ((Element) node)
				.getElementsByTagName("value-Min").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		final String valueMax = ((Element) node)
				.getElementsByTagName("value-Max").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		Thread.sleep(5000);
		String str = resultElement.getText();
		String str1 = valueMin;
		String str2 = valueMax;
		int Min = Integer.parseInt(str1);
		int Max = Integer.parseInt(str2);
		String number = "";
		for (int i = 0; i < str.length(); i++) {
			char a = str.charAt(i);
			if (Character.isDigit(a)) {
				number = number + a;
			}
		}
		int i = Integer.parseInt(number);
		System.out.println("Output " + i + " Min FPS " + Min + " Max FPS "
				+ Max);
		if (Min <= i && Max >= i) {
			result = RESULT_PASS;

			if (result.matches("Passed")) {
				super.success();
			} else {
				super.failed();
			}
		} else {
			result = RESULT_FAIL;
		}

		writingXML(strUrl, result, date);
		System.out.println("MEMORY test execution");
	}

	private void executeMEMOERYusedSystemHeapSize(WebDriver driver,
			String strUrl, Node node) throws IOException, InterruptedException {
		System.out.println("MEMORY test execution");

		final String xmlId = ((Element) node).getElementsByTagName("id")
				.item(0).getChildNodes().item(0).getNodeValue().trim();

		Thread.sleep(5000);

		WebElement resultElement = driver.findElement(By.id(xmlId));

		driver.findElement(By.xpath("/html/body/input")).click();
		Thread.sleep(1000);
		resultElement = driver.findElement(By.id("mem2"));
		System.out.println("Page title: " + driver.getTitle());
		System.out.println("usedSystemHeapSize: " + resultElement.getText());

		String result = null;
		DateFormat dateFormat = new SimpleDateFormat("HH:mm:ss");
		Calendar cal = Calendar.getInstance();
		String date = dateFormat.format(cal.getTime());

		final String valueMin = ((Element) node)
				.getElementsByTagName("value-Min").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		final String valueMax = ((Element) node)
				.getElementsByTagName("value-Max").item(0).getChildNodes()
				.item(0).getNodeValue().trim();
		Thread.sleep(5000);
		String str = resultElement.getText();
		String str1 = valueMin;
		String str2 = valueMax;
		int Min = Integer.parseInt(str1);
		int Max = Integer.parseInt(str2);
		String number = "";
		for (int i = 0; i < str.length(); i++) {
			char a = str.charAt(i);
			if (Character.isDigit(a)) {
				number = number + a;
			}
		}
		int i = Integer.parseInt(number);
		System.out.println("Output " + i + " Min FPS " + Min + " Max FPS "
				+ Max);
		if (Min <= i && Max >= i) {
			result = RESULT_PASS;

			if (result.matches("Passed")) {
				super.success();
			} else {
				super.failed();
			}
		} else {
			result = RESULT_FAIL;
		}

		writingXML(strUrl, result, date);
		System.out.println("MEMORY test execution");
	}

	String getValue(Node node) {
		return ((Element) node).getElementsByTagName("url").item(0)
				.getChildNodes().item(0).getNodeValue().trim();
	}

	private void writingXML(String strUrl, String result, String date)
			throws IOException {
		m_wrtOutXML.write("<test>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<url>" + strUrl + "</url>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<title>" + "test" + "</title>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<result>" + result + "</result>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("<timespan>" + date + "</timespan>");
		m_wrtOutXML.newLine();
		m_wrtOutXML.write("</test>");
		m_wrtOutXML.newLine();
	}
}
