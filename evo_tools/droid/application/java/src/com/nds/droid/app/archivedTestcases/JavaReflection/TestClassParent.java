package com.nds.droid.app.testcases.JavaReflection;

import com.nds.droid.framework.util.TestLog;

public class TestClassParent {
	public TestClassParent(long l1, long l2) {
		TestLog.debug("TestClassParent(long l1, long l2) l1 " + l1);
		TestLog.debug("TestClassParent(long l1, long l2) l2 " + l2);
		TestLog.debug("TestClassParent(long l1, long l2) l1+l2 " + (l1 + l2));
	}

	public TestClassParent() {
		TestLog.debug("TestClassParent constructor");
	}

	public TestClassParent(short sh, int it, char ch) {
		TestLog
				.debug("TestClassParent constructor :: short sh, int it, char ch "
						+ sh + ", " + it + ", " + ch);
	}

	public TestClassChild[] methodReturningObjectArray () {
		TestLog.debug ("[TestClassParent.java] methodReturningObjectArray");
		TestClassChild[] ret = new TestClassChild[2];
		ret[0] = new TestClassChild();
		ret[1] = new TestClassChild();
		return ret;
	}
	
	public static void aStaticMethodInDDNext(char[] dest, Character[] src) {
		for (int i = 0, j = (src.length - 1); i < src.length; i++, j--) {
			dest[j] = src[i].charValue();
		}
	}

	/**
	 * @depricated
	 */
	public void justPrintFromDDNext() throws Exception {
		TestLog.debug("[TestClassParent.java] I'm in just print :)");
	}

	public TestClassChild set(int i, int j, int k) {
		return new TestClassChild(i, k);
	}

	public long longTest(int pi, long l, String str) {
		TestLog.debug("pi value passed is :: " + pi);
		TestLog.debug("l value passed is :: " + l);
		TestLog.debug("str value passed is :: " + str);
		return (l + 123456789L);
	}

	public void ddTestFunc_1FromDDNext(Integer x, int i) {
		TestLog
				.debug("[TestClassParent.java]Hello to Reflection:: i'm from ddTestFunc_1");
	}

	public void ddTestFunc_2FromDDNext(Integer x, Integer y, Integer z) {
		TestLog
				.debug("[TestClassParent.java]Hello to Reflection:: i'm from ddTestFunc_2");
	}

	public void ddTestFunc_3FromDDNext(Object o, boolean i, Integer x, char ch) {
		TestLog
				.debug("[TestClassParent.java]Hello to Reflection:: i'm from ddTestFunc_3");
	}

	public void ddTestFunc_4FromDDNext(byte b1, byte b2, int it, Object o,
			char t, boolean i, Integer x, char ch) {
		TestLog
				.debug("[TestClassParent.java]Hello to Reflection:: i'm from ddTestFunc_4");
	}
}