/**
 * 
 */

package com.nds.loader;

import java.lang.System;

/**
 * @author shrinivask
 * 
 */
public class NativeLoader {

	static {
		System.out.println("NativeLoader.enclosing_method()");
		System.load("/vobs/MHC_BUILD/MHC_BuildTree/build_test_engine/enpab2/epg/debug/components/libengine.so");
		System.out.println("NativeLoader.enclosing_method() after");
	}

	public static void loadEngineSo() {
		/* do nothing (true singleton) */
	}
}
