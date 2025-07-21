/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  mchai
 *  Task/Module Name	    :  JavaReflection
 *  File Name           	:  ConstructorTest.java
 *  Author              	:  DipankarD
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.JavaReflection;

import java.lang.reflect.Constructor;

import com.nds.droid.framework.util.TestLog;

public class ConstructorTest {
	private TestCase1 tc = null;

	public void newInstance() {
		TestLog.debug("newInstance :: " + "com.nds.droid.app.testcases.JavaReflection.TestClassChild");
		Class app_class = null;
		Constructor con;

		try {
			app_class = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassChild");

			/* Calling constructor with argument */
			con = app_class.getConstructor(new Class[] { Short.TYPE,
					Integer.TYPE, Character.TYPE });
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor (short, int char) " + con);
			// newInstance
			TestLog.debug("Calling newInstance with 9, 90, 'D' ");
			TestClassParent testObj = (TestClassParent) con
					.newInstance(new Object[] { new Short((short) 9),
							new Integer(90), new Character('D') });
			if (testObj == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			testObj.justPrintFromDDNext();

			/* Calling constructor without argument */
			con = app_class.getConstructor(null);
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor () " + con);
			// newInstance
			TestLog.debug("Calling newInstance ()");
			testObj = (TestClassParent) con.newInstance(null);
			if (testObj == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			testObj.justPrintFromDDNext();

			/*
			 * Calling constructor without argument but will pass argument in new
			 * instance
			 */
			con = app_class.getConstructor(null);
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor () " + con);
			// newInstance
			TestLog.debug("Calling newInstance ()");
			try {
				testObj = null;
				testObj = (TestClassParent) con.newInstance(new Object[] {
						new Short((short) 9), new Integer(90),
						new Character('D') });
				testObj.justPrintFromDDNext();
			} catch (InstantiationException e1) {
				TestLog
						.debug("ERR: [ConstructorTest.java] :: InstantiationException");
			} catch (IllegalAccessException e2) {
				TestLog
						.debug("ERR: [ConstructorTest.java] :: IllegalAccessException ");
			}
			if (testObj == null) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
			
			/*
			 * Calling constructor with argument but will not pass argument in new
			 * instance
			 */
			con = app_class.getConstructor(new Class[] { Short.TYPE,
					Integer.TYPE, Character.TYPE });
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor () " + con);
			// newInstance
			TestLog.debug("Calling newInstance ()");
			try {
				testObj = null;
				testObj = (TestClassParent) con.newInstance(null);
				testObj.justPrintFromDDNext();
			} catch (InstantiationException e1) {
				TestLog
						.debug("ERR: [ConstructorTest.java] :: InstantiationException");
			} catch (IllegalAccessException e2) {
				TestLog
						.debug("ERR: [ConstructorTest.java] :: IllegalAccessException ");
			}
			if (testObj == null) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			con = app_class
					.getConstructor(new Class[] { Long.TYPE, Long.TYPE });
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor (long, long) " + con);
			// newInstance
			TestClassParent testObj2 = (TestClassParent) con
					.newInstance(new Object[] { new Long(1234567891L),
							new Long(123456789L) });
			if (testObj2 == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			
			con = app_class.getConstructor(new Class[] { new Object().getClass(),
					new Object[1].getClass() });
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor ( Object, Object[] ) " + con);
			// newInstance
			TestLog.debug("Calling newInstance");
			Object o = new Integer (10);
			Object oArr[] = new Object[3];
			oArr[0] = new String("Dipankar Dey");
			oArr[1] = new String("Emp Id - 379");
			oArr[2] = new String("SSE");
			testObj = (TestClassParent) con
					.newInstance(new Object[] {o, oArr});
			testObj.justPrintFromDDNext();
			if (testObj == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [ConstructorTest.java] :: ClassNotFoundException");
		} catch (NoSuchMethodException e) {
			TestLog
					.debug("ERR: [ConstructorTest.java] :: NoSuchMethodException");
		} catch (InstantiationException e) {
			TestLog
					.debug("ERR: [ConstructorTest.java] :: InstantiationException");
		} catch (IllegalAccessException e) {
			TestLog
					.debug("ERR: [ConstructorTest.java] :: IllegalAccessException");
		} catch (Exception e) {
			TestLog
					.debug("ERR: [ConstructorTest.java] :: IllegalAccessException");
		}
	}

	public void getAllConstructor() {
		Class app_class = null;
		Constructor cons[] = null, con;
		TestLog.debug("getAllConstructor :: " + "com.nds.droid.app.testcases.JavaReflection.TestClassChild");
		try {
			app_class = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassChild");

			cons = app_class.getConstructors();
			if (cons == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructors cons.length " + cons.length);
			if (cons.length == 6) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			cons = app_class.getDeclaredConstructors();

			if (cons == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			if (cons.length == 3) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
			TestLog.debug("getDeclaredConstructors cons.length " + cons.length);

			con = app_class.getConstructor(new Class[] { Short.TYPE,
					Integer.TYPE, Character.TYPE });
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor (short, int, char) " + con);

			con = app_class.getDeclaredConstructor(new Class[] { Short.TYPE,
					Integer.TYPE, Character.TYPE });
			if (con == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getConstructor (short, int, char) " + con);
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [ConstructorTest.java] :: ClassNotFoundException");
		} catch (NoSuchMethodException e) {
			TestLog
					.debug("ERR: [ConstructorTest.java] :: NoSuchMethodException");
		}
	}

	public void StartTest(TestCase1 tc) {
		this.tc = tc;
		TestLog.debug("ConstructorTest started..");
		getAllConstructor();
		newInstance();
	}
}
