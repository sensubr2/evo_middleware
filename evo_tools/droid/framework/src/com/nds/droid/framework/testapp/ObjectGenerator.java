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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.ObjectGenerator
 *  File Name           :  ObjectGenerator.java
 *  Author              :  marimuthup
 *
 ******************************************************************************/
package com.nds.droid.framework.testapp;

import com.nds.droid.framework.util.TestLog;

/**
 * ObjectGenerator - one to one mapping of TestId and its Aggregate Class name
 * 
 * @author marimuthup
 * 
 */

public class ObjectGenerator {

    static Suite getSuite(String suite) {
	TestLog.fwLog("Enter getSuite");
	String sutiteName = "com.nds.droid.app.testcases." + suite + "." + suite + "Suite";
	TestLog.fwLog("GetClassfor Name: " + sutiteName);
	Suite Obj = (Suite) getObject(sutiteName);
	if (Obj != null) {
	    // if(Suite.class.isAssignableFrom(Obj.getClass()) == false){
	    // Obj = null;
	    // }else{
	    Obj.setName(suite);
	    // }
	}
	TestLog.fwLog("Exit getSuite");
	return Obj;
    }

    static TestCase getTestCase(String testID) {
	TestLog.fwLog("Enter getTestCase");
	String className = "com.nds.droid.app.testcases." + testID;
	TestLog.fwLog("GetClassfor Name: " + className);
	TestCase Obj = (TestCase) getObject(className);

	if (Obj != null) {
	    // if(TestCase.class.isAssignableFrom(Obj.getClass()) == false){
	    // Obj = null;
	    // }
	}
	TestLog.fwLog("Exit getTestCase");
	return Obj;
    }

    static private Object getObject(String classsName) {
	Object Obj = null;

	TestLog.fwLog("Enter getObject");

	try {
	    Obj = Class.forName(classsName).newInstance();
	    // isassignable from - to find out if OBJ is derived from BaseClass
	} catch (ClassNotFoundException e) {
	    TestLog.fwLog("ERR: Class Not Found : " + classsName);
	    TestLog.fwLog("Check the className mapping in ClassNames.java");
	    TestLog
		    .fwLog("Note: Test Harness continuing with next Test Case ...");
	} catch (InstantiationException ie) {
	    ie.printStackTrace();
	} catch (IllegalAccessException iae) {
	    iae.printStackTrace();
	}

	TestLog.fwLog("Exit getObject");

	return Obj;
    }
}
