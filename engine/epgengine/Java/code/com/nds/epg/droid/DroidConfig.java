/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.droid
 *  File Name           :  DroidConfig.java
 *  Author              :  Basawaraj P
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.droid;


import java.io.IOException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.InvalidParameterException;

public class DroidConfig {

	public int openDroidCfgFile() throws 
			IOException {

		int status;

		status = natOpenDroidCfgFile();
		
		if (status != JNI.OK) {
			
			throw new IOException("CAN NOT OPEN FILE.....");

		} 
		return status;
	}

	public String getString(String sectionName, String keyName)
			throws InvalidParameterException {

		String value = natGetStringValue(sectionName, keyName);
	
		if (value == null) {

			throw new InvalidParameterException(2,
					" No Value found for given keyName");
		}

		return value;
	}

	public int getInteger(String sectionName, String keyName)
			throws InvalidParameterException {
		int value = 0;

		if (keyName == null || sectionName == null) {

			throw new InvalidParameterException(2,
					" null param error");
		}
		/* No Need to throw exception when value from config is zero */
		value = natGetIntegerValue(sectionName, keyName);


		return value;
	}
	
	public int closeFile() throws 
			IOException {

		int status;
		
		status = natCloseDroidCfgFile();
		if (status != JNI.OK) {
			
			throw new IOException("CAN NOT CLOSE FILE.....");

		}
		
		return status;
	}

	private native int natOpenDroidCfgFile();
		
	private native String natGetStringValue(String sectionName, String keyName);

	private native int natGetIntegerValue(String sectionName, String keyName);

	private native int natCloseDroidCfgFile();

}

