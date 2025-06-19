/* ******************************************************************************
 *           Copyright (c) 2010       : NDS              	
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	
 * without whose prior written permission its contents must not be published,  	
 * adapted or reproduced in any form or disclosed or issued to any third party.	
 ********************************************************************************
 *                                                                             
 *  Project Name        	:  EpgEngine                                      
 *  Task/Module Name  		:  com.nds.epg.droid								
 *  File Name           	:  MemTracer.java               						
 *  Author              	:  ashwinn		                                       
 *  Originated          	:									                  	
 *                                                                             	
 *  Description         	:  Class supporting droid framework to trace memory leak		
 ********************************************************************************/
package com.nds.epg.droid;

public class MemTracer {

	private static MemTracer instance = new MemTracer();

	private MemTracer(){
	}	

	public static MemTracer getInstance(){

		return instance;

	}	
		
	public void startTraceMemoryLeak() {

		natStartTraceMemoryLeak();
	}

	/**
	 * Method used to get count of memory leak.
	 * 
	 * @return the count of memory leak.
	 */

	public int getMemoryLeak() {

		int memoryLeakValue = 0;

		memoryLeakValue = natGetMemoryLeak();

		return memoryLeakValue;
	}

	private static native void natStartTraceMemoryLeak();

	private static native int natGetMemoryLeak();

}