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
 *  File Name           	:  MethodTest.java
 *  Author              	:  DipankarD
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.JavaReflection;

import java.lang.reflect.Method;

import com.nds.droid.framework.util.TestLog;

public class MethodTest {
	private TestCase2 tc;

	public void getAllMethods() {
		Method m1[] = null;
		Class app_class = null;
		TestLog.debug("getAllMethods :: " + "com.nds.droid.app.testcases.JavaReflection.TestClassChild");
		try {
			app_class = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassChild");
			m1 = app_class.getMethods();
			if (m1 == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getMethods " + m1.length);

			m1 = app_class.getDeclaredMethods();
			if (m1 == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("getDeclaredMethods " + m1.length);
		} catch (ClassNotFoundException e) {
			TestLog.debug("ERR: [MethodTest.java] :: ClassNotFoundException");
		}
	}

	public void getMethodByName() {

		try {
			Class clsDD;

			clsDD = Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassChild");

			TestLog.debug("getMethodByName :: TestClassChild");
			TestLog.debug("Getting method set (int, int, int)");
			Method meth = clsDD.getMethod("set", new Class[] { Integer.TYPE,
					Integer.TYPE, Integer.TYPE });
			if (meth == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}

			TestLog.debug("method :: " + meth);
			TestLog.debug("Invoking set ");
			TestClassChild testDD = (TestClassChild) meth.invoke(clsDD
					.newInstance(), new Object[] { new Integer(99),
					new Integer(999), new Integer(9999) });
			if (testDD == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("Getting method updateXY (int, int)");
			meth = clsDD.getMethod("updateXY", new Class[] { Integer.TYPE,
					Integer.TYPE });
			if (meth == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("method " + meth);
			TestLog.debug("Invoking updateXY ");
			meth.invoke(testDD, new Object[] { new Integer(100),
					new Integer(1000) });

			TestLog
					.debug("Getting method ddTestFunc_1(Object o, boolean i, Integer x, char ch)");
			meth = clsDD.getMethod("ddTestFunc_1", new Class[] {
					new Object().getClass(), Boolean.TYPE,
					new Integer(0).getClass(), Character.TYPE });
			if (meth == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("method :: " + meth);
			TestLog.debug("Invoking ddTestFunc_1 ");
			meth.invoke(clsDD.newInstance(), new Object[] { new Integer(99),
					new Boolean(true), new Integer(9999), new Character('D') });
		} catch (ClassNotFoundException e) {
			TestLog.debug("ERR: [MethodTest.java] :: ClassNotFoundException");
		} catch (NoSuchMethodException e) {
			TestLog.debug("ERR: [MethodTest.java] :: NoSuchMethodException");
		} catch (IllegalArgumentException e) {
			TestLog.debug("ERR: [MethodTest.java] :: IllegalArgumentException");
		} catch (InstantiationException e) {
			TestLog.debug("ERR: [MethodTest.java] :: InstantiationException");
		} catch (IllegalAccessException e) {
			TestLog.debug("ERR: [MethodTest.java] :: IllegalAccessException");
		}
	}

	public void TestgetMethodWithArrayParameter ( ) {
		Class app_class = null;
		Method m = null;
		TestClassChild dd = new TestClassChild();

		TestLog.debug("TestgetMethodWithArrayParameter :: TestClassChild");
		try {

			app_class = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassChild");

			TestLog
					.debug("getting methodReturningObjectArray ()");
			m = app_class.getMethod("methodReturningObjectArray", null);
			if (m == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug(" method " + m);
			TestLog.debug("calling methodReturningObjectArray ");
			TestClassChild[] l = (TestClassChild[]) m.invoke(dd, null);
			if (l == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			if (l.length == 2) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
			TestLog.debug("methodReturningObjectArray returns (TestClassChild[]) "
					+ l.length);
			
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [MethodTest.java : getMethodWithArrayParameter] :: ClassNotFoundException");
		} catch (NoSuchMethodException e) {
			TestLog
					.debug("ERR: [MethodTest.java : getMethodWithArrayParameter] :: NoSuchMethodException");
		}
	}
	
	public void getMethodWithArrayParameter() {

		Class app_class = null;
		Method m = null;
		TestClassChild dd = new TestClassChild();

		TestLog.debug("getMethodWithArrayParameter :: TestClassChild");
		try {

			app_class = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassChild");

			TestLog
					.debug("getting methodWithArrayParameter (Integer[], int[])");
			m = app_class.getMethod("methodWithArrayParameter", new Class[] {
					new Integer[0].getClass(), new int[0].getClass() });
			if (m == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug(" method " + m);
			TestLog.debug("calling methodWithArrayParameter ");
			Long l = (Long) m.invoke(dd, new Object[] {
					new Integer[] { new Integer(119), new Integer(229) },
					new int[] { 19, 29 } });
			if (l == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("methodWithArrayParameter returns (long) "
					+ l.longValue());
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [MethodTest.java : getMethodWithArrayParameter] :: ClassNotFoundException");
		} catch (NoSuchMethodException e) {
			TestLog
					.debug("ERR: [MethodTest.java : getMethodWithArrayParameter] :: NoSuchMethodException");
		}

		try {
			TestLog
					.debug("getting methodWithArrayParameter (Integer[], int[], Integer) [Method not present]");
			m = null;
			m = app_class.getMethod("methodWithArrayParameter", new Class[] {
					new Integer[0].getClass(), new int[0].getClass(),
					new Integer(0).getClass() });
		} catch (NoSuchMethodException e) {
			TestLog
					.debug("ERR: [MethodTest.java : getMethodWithArrayParameter] :: NoSuchMethodException");
		}
		if (m == null) {
			tc.testPassed();
		} else {
			tc.testFailed();
		}
	}

	public void staticMethodTest() {
		Class app_class = null;
		Method m;
		Character[] src = new Character[5];
		char dest[] = new char[5];
		TestLog.debug("staticMethodTest :: TestClassChild");
		try {
			app_class = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassChild");

			TestLog
					.debug("getting aStaticMethodInDDNext (char[], Character[])");
			m = app_class.getMethod("aStaticMethodInDDNext", new Class[] {
					new char[0].getClass(), new Character[0].getClass() });
			if (m == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug(" method " + m);
			TestLog.debug("calling aStaticMethodInDDNext ");
			for (int i = 0; i < src.length; i++) {
				src[i] = new Character((char) ('A' + i));
			}
			TestLog.debug("b'for reverse copy src  ");
			String str = "";
			for (int i = 0; i < src.length; i++) {
				str += src[i];
			}
			TestLog.debug(str);
			m.invoke(null, new Object[] { dest, src });
			str = "";
			TestLog.debug("after reverse copy dest ");
			for (int i = 0; i < dest.length; i++) {
				str += dest[i];
			}
			TestLog.debug(str);

		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [MethodTest.java : staticMethodTest] :: ClassNotFoundException");
		} catch (NoSuchMethodException e) {
			TestLog
					.debug("ERR: [MethodTest.java : staticMethodTest] :: NoSuchMethodException");
		}
	}

	public void LongParameterTest() {
		Class app_class = null;
		Method m;
		TestClassParent dd = new TestClassParent();
		TestLog.debug("LongParameterTest :: TestClassParent");
		try {
			app_class = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.TestClassParent");

			TestLog.debug("getting longTest (long l)");
			m = app_class.getMethod("longTest", new Class[] { Integer.TYPE,
					Long.TYPE, new String().getClass() });
			if (m == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug(" method " + m);
			TestLog.debug("calling longTest ");
			Long l = (Long) m.invoke(dd, new Object[] { new Integer(387),
					new Long(12345678912345678L), new String("Dipankar Dey") });
			if (l == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("calling longTest l = " + l.longValue());
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [MethodTest.java : LongParameterTest] :: ClassNotFoundException");
		} catch (NoSuchMethodException e) {
			TestLog
					.debug("ERR: [MethodTest.java : LongParameterTest] :: NoSuchMethodException");
		}

	}

	public void StartTest(TestCase2 tc) {
		this.tc = tc;
		getAllMethods();
		getMethodByName();
		getMethodWithArrayParameter();
		staticMethodTest();
		LongParameterTest();
		TestgetMethodWithArrayParameter ();
	}

}
