package com.nds.droid.app.testcases.JavaReflection;

public class ClassTest {
	private TestCase4 tc = null;

	private void setPassFail(Object o, boolean invart) {
		if (o == null && !invart) {
			tc.testFailed();
		} else {
			tc.testPassed();
		}
	}

	public void TestGetClassAndClassType() {
		int[] arr = new int[3];
		long[] larr = new long[3];
		short[] arr2 = new short[3];
		String str = "";

		Class cname = new byte[0].getClass();
		setPassFail(cname, false);
		System.out.println("bytearr getname " + cname.getName());
		System.out.println("getClassType");
		ClassTest[] taArr = new ClassTest[3];
		ClassTest ta = new ClassTest();

		Class c = arr.getClass();
		setPassFail(c, false);
		System.out.println("int[] getClass " + c);
		c = c.getComponentType();
		setPassFail(c, false);
		System.out.println("int[] getComponentType " + c);
		str += c.toString() + ", ";

		c = larr.getClass();
		setPassFail(c, false);
		System.out.println("long[] getClass " + c);
		c = c.getComponentType();
		setPassFail(c, false);
		System.out.println("long[] getComponentType " + c);
		str += c.toString() + ", ";

		c = ta.getClass();
		setPassFail(c, false);
		System.out.println("TestApp getClass " + c);
		c = c.getComponentType();
		setPassFail(c, true);
		System.out.println("TestApp getComponentType " + c);

		c = arr2.getClass();
		setPassFail(c, false);
		System.out.println("short[] getClass " + c);
		c = c.getComponentType();
		setPassFail(c, false);
		System.out.println("short[] getComponentType " + c);
		str += c.toString() + ", ";

		c = taArr.getClass();
		setPassFail(c, false);
		System.out.println("TestApp[] getClass" + c);
		c = c.getComponentType();
		setPassFail(c, false);
		System.out.println("TestApp[] getComponentType" + c);
		str += c.toString();

		System.out.println(str);
	}

	public void StartTest(TestCase4 tc) {
		this.tc = tc;
		TestGetClassAndClassType();
	}
}
