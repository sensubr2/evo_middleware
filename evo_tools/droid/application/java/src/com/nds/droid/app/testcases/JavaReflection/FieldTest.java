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
 *  File Name           	:  FieldTest.java
 *  Author              	:  DipankarD
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.JavaReflection;

import java.lang.reflect.Modifier;

import com.nds.droid.framework.util.TestLog;

class FieldTestSuper {
	public final int FINAL_INT = 11;
	static int kx;

	int[] ddIntArr = null;

	// char ddCh = 'P';
	long[] ddLongArr = null;

	int ddInt;

	Integer ddIntObj = null;

	Object ddObj = null;
}

class FieldTestChild extends FieldTestSuper {
	static int t = 789;

	int[] ddIntArr = null;

	char ddCh;

	long[] ddLongArr = null;

	int ddInt;

	long logo = 98765432112345678L;

	// long ddIntObj = 0;//null;
	Object ddObj = null;

	FieldTestChild() {
		TestLog.debug("DFDFDFDFDFDFDF");
	}
}

class Point {
	int x, y;

	Point(int x, int y) {
		this.x = x;
		this.y = y;
	}

	public String toString() {
		return "(point.x = " + x + ", point.y = " + y + ")";
	}

	boolean isEquals(Point point) {
		return (x == point.x) && (y == point.y);
	}
}

class PrimiCls {
	byte b;

	char ch;

	boolean bool;

	short sh;

	int i;

	long l;

	Point point;

	PrimiCls() {
		b = (byte) 1;
		ch = 'D';
		bool = false;
		sh = (short) 1;
		i = 1;
		l = 1;
		point = new Point(100, 200);
	}

	void print() {
		TestLog.debug("(point.x = " + point.x + ", point.y = " + point.y
				+ "), b = " + b + ", ch = " + ch + ", bool = " + bool
				+ ", sh = " + sh + ", i = " + i + ", l = " + l);
	}

}

public class FieldTest {
	private TestCase3 tc;

	/**
	 * Instantiates a new test app.
	 */
	public FieldTest() {
	}

	void TestStatic() {
		TestLog.debug("TestStatic :: class FieldTestChild");
		Class c;
		try {
			c = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.FieldTestChild");

			TestLog.debug("TestStatic :: getting static field t");
			java.lang.reflect.Field fN = c.getField("t");
			if (fN == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			TestLog.debug("B'4 set t " + 0x505);

			fN.set(null, new Integer(0x505));

			if (fN.getInt(null) == 0x505) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
			
			fN = c.getField("FINAL_INT");
			if (fN == null) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			FieldTestSuper fts = new FieldTestSuper();
			if (fN.getInt(fts) == 11) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
			TestLog.debug("B'4 set FINAL_INT " + fN.getInt(fts));

			fN.setInt(fts, 0x505);

			if (fN.getInt(fts) == 0x505) {
				tc.testFailed();
			} else {
				tc.testPassed();
			}
			
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestStatic :: ClassNotFoundException");
		} catch (NoSuchFieldException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestStatic :: NoSuchFieldException");
		} catch (IllegalAccessException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestStatic :: IllegalAccessException");
		}
	}

//	private void setAll(java.lang.reflect.Field f, Object primiCls) {
//		try {
//			f.setBoolean(primiCls, true);
//			f.setByte(primiCls, (byte) 2);
//			f.setChar(primiCls, 'F');
//			f.setShort(primiCls, (short) 2);
//			f.setInt(primiCls, 2);
//			f.setLong(primiCls, 2);
//		} catch (Exception e) {
//			TestLog.debug("Exception setAll");
//		}
//	}

	PrimiCls primiCls = new PrimiCls();

	Point point2 = new Point(300, 400);

	void TestSetAll() {
		TestLog.debug("===================TestSetAll===================");
		TestLog.debug("PrimiCls");
		primiCls.print();

		Class c = null;
		try {
			c = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.PrimiCls");
			java.lang.reflect.Field f;
			f = c.getField("b");
			f.setByte(primiCls, (byte) 2);
			if (f.getByte(primiCls) == 2) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			f = c.getField("point");
			f.set(primiCls, point2);
			if (point2.isEquals((Point) f.get(primiCls))) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			point2.x = 90;
			point2.y = 99;

			f = c.getField("ch");
			f.setChar(primiCls, 'F');
			if (f.getChar(primiCls) == 'F') {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			f = c.getField("bool");
			f.setBoolean(primiCls, true);
			if (f.getBoolean(primiCls) == true) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			f = c.getField("sh");
			f.setShort(primiCls, (short) 2);
			if (f.getShort(primiCls) == 2) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			f = c.getField("i");
			f.setInt(primiCls, 2);
			if (f.getInt(primiCls) == 2) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}

			f = c.getField("l");
			f.setLong(primiCls, 2);
			if (f.getLong(primiCls) == 2) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestSetAll :: ClassNotFoundException");
		} catch (NoSuchFieldException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestSetAll :: NoSuchFieldException");
		} catch (IllegalAccessException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestStatic :: IllegalAccessException");
		}
	}

	void TestFields() {
		java.lang.reflect.Field f[] = null;
		Class c = null;
		java.lang.reflect.Field f2 = null;
		TestLog.debug("TestFields :: class FieldTestChild");
		try {
			c = java.lang.Class.forName("com.nds.droid.app.testcases.JavaReflection.FieldTestChild");

			f2 = c.getField("kx");
			if (f2 != null) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
			if (Modifier.isStatic(f2.getModifiers())) {
				f2.setInt(null, 123456);
				int statcint = f2.getInt(null);

				if (statcint == 123456) {
					tc.testPassed();
				} else {
					tc.testFailed();
				}
				TestLog.debug("statcint " + statcint);
			}
		} catch (ClassNotFoundException e1) {
			TestLog
					.debug("ERR: [FieldTest.java] TestFields :: ClassNotFoundException");
		} catch (NoSuchFieldException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestFields :: NoSuchFieldException");
		} catch (IllegalAccessException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestStatic :: IllegalAccessException");
		}
		Class temp;
		try {
			TestLog.debug("FieldTestChild get all fields");
			c = java.lang.Class.forName("FieldTestChild");

			f = c.getFields();
			if (f != null) {
				tc.testPassed();
			} else {
				tc.testFailed();
			}
			for (int i = 0; i < f.length; i++) {
				TestLog.debug("getName : " + f[i].getName());
				temp = f[i].getDeclaringClass();
				TestLog.debug("[" + temp + "].getDeclaringClass : "
						+ temp.getName());
				temp = f[i].getType();
				TestLog.debug("[" + temp + "].getType : " + temp.getName());
				TestLog.debug("getModifiers : " + f[i].getModifiers());
				TestLog.debug("f[i] : " + f[i]);
				TestLog.debug("------------------------------");
			}
		} catch (ClassNotFoundException e) {
			TestLog
					.debug("ERR: [FieldTest.java] TestFields :: ClassNotFoundException");
		}
	}

	public void StartTest(TestCase3 tc) {
		this.tc = tc;
		TestStatic();
		TestSetAll();
		TestFields();
	}
}
