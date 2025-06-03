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
 *  Task/Module Name    :  com.nds.droid.framework.parser.SimpleElementIterator
 *  File Name           :  SimpleElementIterator.java
 *  Author              :  marimuthup & basavantak
 *
 *****************************************************************************
 */
package com.nds.droid.framework.parser;

import java.util.Enumeration;
import java.util.Vector;

import com.nds.droid.framework.util.TestLog;

/**
 * SimpleElementIterator - Value Object's Vector Iterator
 * 
 * @author marimuthup
 * 
 */

public class SimpleElementIterator {

	SimpleElement element = null;

	TestCaseInfo testCaseInfo = null;

	SuiteInfo suiteInfo = null;

	GFXPropertyInfo propInfo = null;

	SequenceInfo sequence = null;

	ParameterInfo parameter = null;

	ImageProperties imageProperties = null;

	boolean isTestCaseTag = false;

	boolean isSuiteTag = false;

	boolean isSequenceTag = false;

	boolean isParamTag = false;

	boolean isValueTag = false;

	public SimpleElementIterator(SimpleElement element) {
		TestLog.fwLog("Entering SimpleElementIterator: constructor");
		this.element = element;
	}

	public SuiteInfo extractSuiteInfo() {
		TestLog.fwLog("Entering SimpleElementIterator: extractSuiteInfo");
		String tagName = element.getTagName();
		TestLog.fwLog("tagName is : " + tagName);

		if (tagName.equals("suite")) {
			isSuiteTag = true;
			suiteInfo = new SuiteInfo();

			Enumeration keys = element.attributes.keys();
			while (keys.hasMoreElements()) {
				String key = (String) keys.nextElement();
				String value = (String) element.attributes.get(key);

				if (key.equals("name")) {
					suiteInfo.setName(value);
				} else if (key.equals("desc")) {
					suiteInfo.setDesc(value);
				}
			}
		} else if (isSuiteTag && tagName.equals("param")) {
			parameter = new ParameterInfo();
			Enumeration keys = element.attributes.keys();
			while (keys.hasMoreElements()) {
				String key = (String) keys.nextElement();
				String value = (String) element.attributes.get(key);

				if (key.equals("name")) {
					parameter.setName(value);
				} else if (key.equals("desc")) {
					parameter.setDesc(value);
				} else if (key.equals("type")) {
					parameter.setType(value);
				} else if (key.equals("value")) {
					parameter.setValue(value);
				}
			}

			if (parameter != null) {
				suiteInfo.addParameter(parameter);
			}
		} else if (isSuiteTag && tagName.equals("screencaptureprop")) {
			propInfo = new GFXPropertyInfo();
			Enumeration keys = element.attributes.keys();
			while (keys.hasMoreElements()) {
				String key = (String) keys.nextElement();
				String value = (String) element.attributes.get(key);

				if (key.equals("screencapture")) {
					propInfo.setScreenCapture(value.trim().equals("true") ? true
							: false);
				} else if (key.equals("basepath")) {
					propInfo.setBasePath(value);
				}
			}

			suiteInfo.setPropertyInfo(propInfo);
		}

		Enumeration en = element.childElements.elements();
		while (en.hasMoreElements()) {
			element = (SimpleElement) en.nextElement();
			extractSuiteInfo();
		}

		return suiteInfo;
	}

	public TestCaseInfo extractTestCaseInfo() {
		TestLog.fwLog("Entering SimpleElementIterator: extractTestCaseInfo");
		String tagName = element.getTagName();
		TestLog.fwLog("tagName is : " + tagName);

		if (tagName.equals("testcase")) {
			isTestCaseTag = true;
			testCaseInfo = new TestCaseInfo();
			Enumeration keys = element.attributes.keys();
			while (keys.hasMoreElements()) {
				String key = (String) keys.nextElement();
				String value = (String) element.attributes.get(key);

				if (key.equals("name")) {
					testCaseInfo.setName(value);
				} else if (key.equals("desc")) {
					testCaseInfo.setDesc(value);
				} else if (key.equals("screencapture")) {
					testCaseInfo.setImageCaptureFlag(value.trim()
							.equals("true") ? true : false);
				}
			}
		} else if (isTestCaseTag && tagName.equals("sequence")) {
			isSequenceTag = true;
			sequence = new SequenceInfo();
			Enumeration keys = element.attributes.keys();
			while (keys.hasMoreElements()) {
				String key = (String) keys.nextElement();
				String value = (String) element.attributes.get(key);

				if (key.equals("name")) {
					sequence.setName(value);
				} else if (key.equals("desc")) {
					sequence.setDesc(value);
				} else if (key.equals("enable")) {
					sequence.setEnable(value.trim().equals("true") ? true
							: false);
				}
			}
			testCaseInfo.addSequence(sequence);
		} else if (isSequenceTag && tagName.equals("param")) {
			parameter = new ParameterInfo();
			Enumeration keys = element.attributes.keys();
			while (keys.hasMoreElements()) {
				String key = (String) keys.nextElement();
				String value = (String) element.attributes.get(key);

				if (key.equals("name")) {
					parameter.setName(value);
				} else if (key.equals("desc")) {
					parameter.setDesc(value);
				} else if (key.equals("type")) {
					parameter.setType(value);
				} else if (key.equals("value")) {
					parameter.setValue(value);
				}
			}

			if (parameter != null) {
				sequence.addParameter(parameter);
			}

		} else if (isSequenceTag && tagName.equals("screencompare")) {
			imageProperties = new ImageProperties();

			Enumeration keys = element.attributes.keys();
			while (keys.hasMoreElements()) {
				String key = (String) keys.nextElement();
				String value = (String) element.attributes.get(key);

				if (key.equals("tolerance")) {
					imageProperties.setTolerance(value);
				} else if (key.equals("x")) {
					imageProperties.setXPos(value);
				} else if (key.equals("y")) {
					imageProperties.setYPos(value);
				} else if (key.equals("width")) {
					imageProperties.setWidth(value);
				} else if (key.equals("height")) {
					imageProperties.setHeight(value);
				}
			}

			sequence.setImageProperties(imageProperties);
		}

		Enumeration en = element.childElements.elements();
		while (en.hasMoreElements()) {
			element = (SimpleElement) en.nextElement();
			extractTestCaseInfo();
		}

		return testCaseInfo;
	}

	public void cleanup() {
		TestLog.fwLog("Entering SimpleElementIterator: cleanup");
		if (element != null) {
			element = null;
		}
		if (suiteInfo != null) {
			suiteInfo.cleanup();
		}
		if (testCaseInfo != null) {
			testCaseInfo.cleanup();
		}
		if (sequence != null) {
			sequence.cleanup();
		}
		if (parameter != null) {
			parameter.cleanup();
		}
		if (propInfo != null) {
			propInfo.cleanup();
		}
		if (imageProperties != null) {
			imageProperties = null;
		}
	}
}
