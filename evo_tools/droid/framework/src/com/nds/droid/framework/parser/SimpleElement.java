/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.parser.SimpleElement
 *  File Name           :  SimpleElement.java
 *  Author              :  marimuthup
 *
 *****************************************************************************
 */
package com.nds.droid.framework.parser;

import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Vector;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.parser.TestIDInfo;

/**
 * <code>SimpleElement</code>
 * 
 * @author <a href="mailto:marimuthup@nds.com">Marimuthu</a>
 */
public class SimpleElement {

	public Hashtable attributes;

	public Vector childElements;

	private String[] possibleTags = { "project", "suite", "sequence", "param",
			"testcase", "link", "screencompare", "screencaptureprop" };

	private String[] possibleAttributeNames = { "name", "enable", "desc",
			"result", "type", "value", "nativeid", "tolerance", "x", "y",
			"width", "height", "screencapture", "basepath" };

	private String testDescription = null;

	private String suiteDescription = null;

	static String suiteName = new String();

	public String tagName;

	public String text;

	public SimpleElement(String tagName) {
		TestLog.fwLog("Entering SimpleElement: constructor");

		setTagName(tagName);
		attributes = new Hashtable();
		childElements = new Vector();
	}

	/**
	 * @return Returns the tagName.
	 * @uml.property name="tagName"
	 */
	public String getTagName() {
		TestLog.fwLog("Entering SimpleElement: getTagName");
		return tagName.trim().toLowerCase();
	}

	/**
	 * @param tagName
	 *            The tagName to set.
	 * @uml.property name="tagName"
	 */
	public void setTagName(String tagName) {
		TestLog.fwLog("Entering SimpleElement: setTagName");
		this.tagName = tagName.trim().toLowerCase();
		if (!isValidTagName()) {
			TestLog.fwLog("ERR: [" + tagName + "] invalid tag found in the XML");
		}
	}

	/**
	 * @return Returns the text.
	 * @uml.property name="text"
	 * 
	 *               public String getText() { return text; }
	 */

	/**
	 * @param text
	 *            The text to set.
	 * @uml.property name="text"
	 */
	public void setText(String text) {
		TestLog.fwLog("Entering SimpleElement: setText");
		this.text = text;
	}

	public String getAttribute(String name) {
		String value = null;
		TestLog.fwLog("Entering SimpleElement: getAttribute");
		try {
			value = (String) attributes.get(name);
		} catch (NullPointerException e) {
			TestLog.fwLog(" passed null parameter.");
		}
		return value;
	}

	public void setAttribute(String name, String value) {
		TestLog.fwLog("Entering SimpleElement: setAttribute");
		name = name.trim().toLowerCase();

		if (attributes.containsKey(name)) {
			TestLog.fwLog("ERR: [" + name
					+ "] attribute already assigned to this tag");
			TestLog.fwLog("UTHFW: Framework ignoring this duplicate attribute");
		} else {
			attributes.put(name, value);
		}
	}

	public void addChildElement(SimpleElement element) {
		TestLog.fwLog("Entering SimpleElement: addChildElement");
		childElements.addElement(element);
	}

	public boolean hasChildElement() {
		TestLog.fwLog("Entering SimpleElement: hasChildElement");
		if (childElements.size() > 0) {
			return true;
		}
		return false;
	}

	public String display() {
		String msg = null;

		TestLog.fwLog("Entering SimpleElement: display");
		msg += tagName;
		msg += "[" + attributes.toString() + "] \r\n";
		Enumeration enumeration = childElements.elements();
		while (enumeration.hasMoreElements()) {
			SimpleElement n = (SimpleElement) enumeration.nextElement();
			n.display();
		}
		return msg;
	}

	/**
	 * Removes the invalid elements from SimpElement vector list.
	 */
	public void removeInvalidElements() {
		Enumeration enumaration;
		SimpleElement element;

		TestLog.fwLog("Entering SimpleElement: removeInvalidElements");
		if (hasChildElement()) {
			enumaration = childElements.elements();
			while (enumaration.hasMoreElements()) {
				element = (SimpleElement) enumaration.nextElement();
				if (element.isValidElement() == false) {
					TestLog.logResult("Removing invalid element "
							+ element.getTagName());
					childElements.removeElement(element);
					element = null;
					enumaration = childElements.elements(); // update
					// enumaration value
					// count
				} else {
					element.removeInvalidElements();
				}
			}
		}
	}

	/*
	 * This method removes the current suite from masterconfig vector list, also
	 * frees the SimpleElement objects.
	 */
	private void abortSuite() {
		String sName = null;
		TestLog.fwLog("Entering SimpleElement: abortSuite");
		SimpleElement suite = (SimpleElement) childElements.elementAt(0);
		Enumeration enumeration = suite.childElements.elements();
		while (enumeration.hasMoreElements()) {
			SimpleElement tc = (SimpleElement) enumeration.nextElement();
			tc = null;
		}
		sName = suite.getAttribute("desc");
		suite = null;
		TestLog.fwLog("Removing the suite \"" + sName + "\" from vector");
		childElements.removeElementAt(0);
	}

	/*
	 * public String getNext1() { TestLog.fwLog("Entering: getNext");
	 * 
	 * Enumeration enumeration; String clientFileName = null; String
	 * tempSuiteName = null; testDescription = null; suiteDescription = null;
	 * enumeration = childElements.elements();
	 * 
	 * while (enumeration.hasMoreElements()) { SimpleElement n = (SimpleElement)
	 * enumeration.nextElement();
	 * 
	 * if (n.tagName.equals("suite")) { if (n.getAttribute("name") != null) {
	 * tempSuiteName = n.getAttribute("name");
	 * setSuiteDescription(n.getAttribute("desc"));
	 * if(!tempSuiteName.equals(suiteName)) { suiteName = tempSuiteName;
	 * //Create Suite xml and return the path clientFileName =
	 * "config/testcases/" + suiteName + "/" +suiteName+ ".xml"; break; } } else
	 * { // If wrong suite tag is not equal to suite skip // complete suite
	 * TestLog.fwLog("Given suite tag " + "\"" + n.tagName + "\"" +
	 * " is wrong "); abortSuite(); continue; }
	 * 
	 * if (tempSuiteName != null) { while (clientFileName == null &&
	 * !n.childElements.isEmpty()) { clientFileName = n.getClientFileName();
	 * setTestDescription(n.getTestDescription()); } tempSuiteName = null; }
	 * 
	 * // Remove the test suite from project childElement vector list if
	 * (n.childElements.isEmpty()) { n = null; childElements.removeElementAt(0);
	 * }
	 * 
	 * if (clientFileName == null) { continue; } else { break; } } if
	 * (!enumeration.hasMoreElements() && clientFileName == null) {
	 * TestLog.fwLog("There are no clients files to open"); }
	 * TestLog.fwLog("Exiting GetNext: "+clientFileName); return null; }
	 */
	public TestIDInfo getNext() {
		TestLog.fwLog("Entering: getNext suiteName = " + suiteName);
		String clientFileName = null;
		testDescription = null;
		suiteDescription = null;
		String tempSuiteName = null;
		Enumeration enumeration;
		TestIDInfo idInfo = null;

		enumeration = childElements.elements();

		while (enumeration.hasMoreElements()) {
			SimpleElement n = (SimpleElement) enumeration.nextElement();

			if (n.tagName.equals("suite")) {
				if (n.getAttribute("name") != null) {
					tempSuiteName = n.getAttribute("name");
					setSuiteDescription(n.getAttribute("desc"));
					if (!tempSuiteName.equals(suiteName)) {
						TestLog.fwLog("suiteName = " + suiteName
								+ " tempSuiteName : " + tempSuiteName);
						// Create Suite xml and return the path
						suiteName = tempSuiteName;
						clientFileName = "config/testcases/" + suiteName + "/"
								+ suiteName + "Suite.xml";
						idInfo = new TestIDInfo();
						idInfo.setName(clientFileName);
						break;
					}
				}
			}

			if (tempSuiteName != null) {
				while ((clientFileName == null) && !n.childElements.isEmpty()) {
					idInfo = n.getClientFileName();
					clientFileName = idInfo.getName();
					setTestDescription(n.getTestDescription());
				}
				tempSuiteName = null;
			}

			// Remove the test suite from project childElement vector list
			if (n.childElements.isEmpty()) {
				n = null;
				childElements.removeElementAt(0);
			}

			if (clientFileName == null) {
				continue;
			} else {
				break;
			}
		}
		if (!enumeration.hasMoreElements() && (clientFileName == null)) {
			TestLog.fwLog("There are no clients files to open");
		}
		TestLog.fwLog("OUT1 suiteName = " + suiteName);
		return idInfo;
	}

	/**
	 * This method iterate through the MasterConfig SimpleElement and returns
	 * the next available test case name in the MasterConfig List. This method
	 * removes the suite SimpelElement from the MasterConfig SimpleElement
	 * vector list, if suite has no testcase simpleElemnts in it's vector list.
	 */
	/*
	 * public String getClientOfMasterFile() {
	 * TestLog.fwLog("Entering SimpleElement: getClientOfMasterFile"); String
	 * clientFileName = null; testDescription = null; suiteDescription = null;
	 * Enumeration enumeration;
	 * 
	 * enumeration = childElements.elements();
	 * 
	 * while (enumeration.hasMoreElements()) { SimpleElement n = (SimpleElement)
	 * enumeration.nextElement();
	 * 
	 * if (n.tagName.equals("suite")) { if (n.getAttribute("name") != null) {
	 * suiteName = n.getAttribute("name");
	 * setSuiteDescription(n.getAttribute("desc")); } }
	 * 
	 * if (suiteName != null) { while (clientFileName == null &&
	 * !n.childElements.isEmpty()) { clientFileName = n.getClientFileName();
	 * setTestDescription(n.getTestDescription()); } suiteName = null; }
	 * 
	 * // Remove the test suite from project childElement vector list if
	 * (n.childElements.isEmpty()) { n = null; childElements.removeElementAt(0);
	 * }
	 * 
	 * if (clientFileName == null) { continue; } else { break; } } if
	 * (!enumeration.hasMoreElements() && clientFileName == null) {
	 * TestLog.fwLog("There are no clients files to open"); } return
	 * clientFileName; }
	 */
	/**
	 * This method forms the full path name of the the given client file. This
	 * path is hard coded. Each testcase has to follow this directory structure
	 * while adding new testcase.
	 */
	public TestIDInfo getClientFileName() {
		TestLog.fwLog("Entering SimpleElement: getClientFileName");

		String clientFileName = null;
		String clientName = null;
		testDescription = null;
		String nativeID = null;
		TestIDInfo idInfo = new TestIDInfo();

		SimpleElement n = (SimpleElement) childElements.elements()
				.nextElement();

		if (n.tagName.equals("testcase")) {
			nativeID = n.getAttribute("nativeid");
			clientName = n.getAttribute("name");
			setTestDescription(n.getAttribute("desc"));
		}

		if (nativeID != null) {
			idInfo.setNativeID(Integer.parseInt(nativeID));
		} else {
			idInfo.setNativeID(-1);
		}

		if (clientName != null) {
			TestLog.fwLog("clientName before conversion into directory format : "
					+ clientName);

			/*
			 * ULive01942252 Earlier if we do sub packaging in java files, so
			 * corresponding XML file sub packaging for testcases was not
			 * supported, instead we need to put all XML files for tescases in
			 * the same Suite folder, so now with clientName.replace('.', '/')
			 * changes it is supported.
			 * 
			 * Replacing all '.' with '/' in clientName for making the same
			 * directory structure for reading XML file values for testcases,
			 * whatever it is in case of java files. please see corresponding
			 * changes in @ConfigFileParser.getTestCaseID() API Asif K
			 */
			clientName = clientName.replace('.', '/');

			TestLog.fwLog("clientName after coversion into directory format : "
					+ clientName);

			clientFileName = "config/" + "testcases/" + suiteName + "/"
					+ clientName + ".xml";
			TestLog.fwLog("Inside getClientFileName clientFileName :"
					+ clientFileName);
		}

		TestLog.fwLog("clientFileName is :" + clientFileName);
		// Remove the test case from childElement vector list
		n = null;
		childElements.removeElementAt(0);

		idInfo.setName(clientFileName);

		return idInfo;
	}

	/**
	 * If the SimpleElemnt object is of type "suite", this method returns the
	 * testcase count operating on size of the vector list of the suite object.
	 * If the "project" SimpleElement object calls this method, this method
	 * iterate through the project child vector elements list ( i.e all the
	 * suite's) and get the test case count for each 'suite'.Sums up all the
	 * counts and returns the final value.
	 */
	public int getTestCaseCount() {
		Enumeration enumeration;
		SimpleElement element;
		int tCount = 0;

		if (tagName.equals("suite")) {
			tCount = childElements.size();
		} else if (hasChildElement()) {
			enumeration = childElements.elements();
			while (enumeration.hasMoreElements()) {
				element = (SimpleElement) enumeration.nextElement();
				tCount += element.getTestCaseCount();
			}
		}
		return tCount;
	}

	/*
	 * This method return the Suite count operating on the size of the 'project'
	 * child vector list
	 */
	public int getSuiteCount() {
		int count = 0;

		if (tagName.equals("project")) {
			count = childElements.size();
		}

		return count;
	}

	private void setTestDescription(String desc) {
		TestLog.fwLog("Entering SimpleElement: setTestDescription");
		testDescription = desc;
	}

	public String getTestDescription() {
		TestLog.fwLog("Entering SimpleElement: getTestDescription");
		return testDescription;
	}

	private void setSuiteDescription(String desc) {
		TestLog.fwLog("Entering SimpleElement: setSuiteDescription");
		suiteDescription = desc;
	}

	public String getSuiteDescription() {
		TestLog.fwLog("Entering SimpleElement: getSuiteDescription");
		return suiteDescription;
	}

	private boolean isValidTagName() {
		TestLog.fwLog("Entering SimpleElement: isValidTagName");
		for (int i = 0; i < possibleTags.length; i++) {
			if (getTagName().equals(possibleTags[i])) {
				return true;
			}
		}
		return false;
	}

	private boolean isValidAttribute(String name) {
		int i = 0;
		// TestLog.fwLog("Entering SimpleElement: isValidAttribute");
		boolean validAttribute = false;

		for (i = 0; i < possibleAttributeNames.length; i++) {
			if (name.equals(possibleAttributeNames[i])) {
				validAttribute = true;
			}
		}
		return validAttribute;
	}

	private boolean isValidElement() {
		Enumeration keys = attributes.keys();
		String key;
		String value;
		boolean valid = true;

		// TestLog.fwLog("Entering SimpleElement: isValidElement");

		if (isValidTagName() == false) {
			TestLog.logResult("Invalid tag \"" + getTagName() + "\" found");
			TestLog.logResult("Invalid tag value is " + getAttribute("name"));
			valid = false;
		} else {
			while (keys.hasMoreElements()) {
				key = (String) keys.nextElement();
				value = getAttribute(key);

				if (isValidAttribute(key) == false) {
					TestLog.logResult("Invalid attribute " + key + " found");
					TestLog.logResult("Invalid attribute " + key
							+ "'s description is :" + getAttribute(key));
					valid = false;
					break;
				}
				if (value.length() < 1) {
					TestLog.logResult("Attribute \"" + key + "\" of the tag \""
							+ getTagName() + "\" does not have any value");
					valid = false;
					break;
				}
			}
		}

		return valid;
	}

	public String getNextConfigFile() {

		TestLog.fwLog("Inside SimpleElement : getNextConfigFile");

		String fileName = null;

		suiteName = null;

		if (childElements != null) {
			Enumeration enumeration = childElements.elements();
			if (enumeration.hasMoreElements()) {
				SimpleElement simpleElement = (SimpleElement) enumeration
						.nextElement();
				fileName = simpleElement.getAttribute("name");
				childElements.removeElementAt(0);
			}

			else {
				fileName = null;

			}
		}

		return fileName;

	}
}
