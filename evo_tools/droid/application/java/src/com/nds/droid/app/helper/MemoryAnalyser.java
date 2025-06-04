/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.app.helper 
 *  File Name           :  MemoryAnalyser.java
 *  Author              :  ashwinn
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import com.nds.droid.framework.testapp.MemAnalyser;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.MemTracer;

public class MemoryAnalyser implements MemAnalyser {

	/**
	 * Method used to start tracing the memory allocation.
	 */

	public void start() {
		MemTracer.getInstance().startTraceMemoryLeak();
	}

	/**
	 * Method used to get the count of memory leak.
	 * 
	 * @return the count of memory leak.
	 */

	public int getMemoryLeak() {
		int memoryLeakValue = 0;
		memoryLeakValue = MemTracer.getInstance().getMemoryLeak();
		return memoryLeakValue;
	}

}