package com.nds.droid.app.testcases.JavaReflection;

import com.nds.droid.framework.util.TestLog;

public class TestClassChild extends TestClassParent {
	private int x;

	private int y;

	public TestClassChild() {
		TestLog.debug("[TestClassChild.java] I knew it :)");
	}

	public TestClassChild(Object obj, Object[] objArr)
	{
		TestLog.debug("[TestClassChild.java] obj "+obj+" objArr "+ objArr);
	}
	
	public TestClassChild(int i, int j) {
		x = i;
		y = j;

		TestLog.debug("[TestClassChild.java] x " + x + " y " + y);
	}

	public TestClassChild set(int i, int j) {
		return new TestClassChild(i, j);
	}

	public void updateXY(int i, int j) {
		x += i;
		y += j;
		TestLog.debug("[TestClassChild.java] x " + x + " y " + y);
	}

	public int getX() {
		return x;
	}

	public int getY() {
		return y;
	}

	public Long methodWithArrayParameter(Integer[] intArr, int[] p)
			throws IllegalArgumentException {
		TestLog.debug("[TestClassChild.java] From methodWithArrayParameter :)");
		long l = 0;
		for (int i = 0; i < intArr.length; i++) {
			TestLog.debug("[TestClassChild.java] intArr[" + i + "] "
					+ intArr[i].intValue());
			l += intArr[i].intValue();
		}
		for (int i = 0; i < p.length; i++) {
			TestLog.debug("[TestClassChild.java] p[" + i + "] " + p[i]);
			l += p[i];
		}

		return new Long(l);
	}

	public void methodWithArrayParameter(Integer[] intArr, int[] p, int age,
			Boolean sex, char less) {
		TestLog.debug("[TestClassChild.java] From methodWithArrayParameter :)");
		for (int i = 0; i < intArr.length; i++) {
			TestLog.debug("[TestClassChild.java] intArr[" + i + "] "
					+ intArr[i].intValue());
		}
		for (int i = 0; i < p.length; i++) {
			TestLog.debug("[TestClassChild.java] p[" + i + "] " + p[i]);
		}
		TestLog.debug("[TestClassChild.java] age " + age);
		TestLog.debug("[TestClassChild.java] sex " + sex);
		TestLog.debug("[TestClassChild.java] character " + less);
	}

	public static void staticMethod() {
		TestLog.debug("[TestClassChild.java] From static method :(");
	}

	public void justPrint() {
		// throw new
		// ArrayIndexOutOfBoundsException("DDDDDDDDDDDDDDDDDDDDDDDDDDDD");
		TestLog.debug("[TestClassChild.java] I'm in just print :)");
		// MyOwnFunc_2();
	}

	public int ddTestFunc_1(int i) {
		TestLog.debug("[TestClassChild.java] Hello to Reflection:: i'm from ddTestFunc_1 with single argument "
						+ i);
		return (i + i);
	}

	public void ddTestFunc_1(Integer x, int i) {
		TestLog.debug("[TestClassChild.java]Hello to Reflection:: i'm from ddTestFunc_1(Integer("
						+ x + "), int (" + i + ")");
	}

	public void ddTestFunc_1(Integer x, Integer y, Integer z) {
		TestLog.debug("[TestClassChild.java]Hello to Reflection:: i'm from ddTestFunc_2");
	}

	public void ddTestFunc_1(Object o, boolean i, Integer x, char ch) {
		TestLog.debug("[TestClassChild.java]Hello to Reflection:: i'm from ddTestFunc_3");
		TestLog.debug("[TestClassChild.java]Hello to Reflection:: i'm from ddTestFunc_1 Object o("
						+ o
						+ "), boolean i("
						+ i
						+ "), Integer x("
						+ x
						+ "), char ch(" + ch + "))");
	}

	public void ddTestFunc_1(byte b1, byte b2, int it, Object o, char t,
			boolean i, Integer x, char ch) {
		TestLog.debug("[TestClassChild.java]Hello to Reflection:: i'm from ddTestFunc_4(byte b1("
						+ b1
						+ "), byte b2("
						+ b2
						+ "), int it("
						+ it
						+ "), Object o("
						+ o
						+ "), char t("
						+ t
						+ "), boolean i("
						+ i
						+ "), Integer x("
						+ x
						+ "), char ch(" + ch + "))");
	}

}
