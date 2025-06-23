/* ******************************************************************************
 *           Copyright (c) 2018       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name           :  VMEngine                                            	*
 *  Task/Module Name   :  com.nds.epg.syshistory								*
 *  File Name           	:  SysHistoryException.java    			   						    *
 *  Author              	:  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Sys history related exceptions 	          	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.syshistory;

/**
 * This method is used for handling the exception related information.
 */
public class SysHistoryException extends Exception {
	public static final int NOT_INITIALISED = 2;

	public static final int INVALID_PARAMETER = 3;

	public static final int UNKNOWN_COMPONENT = 4;

	public static final int EXCEEDS_MAX_SESSION = 5;

	public static final int MEMORY_UNAVAILABLE = 6;

	public static final int FAILED = 7;

	private int ret;
	public SysHistoryException(int ret) {
		// TODO Auto-generated constructor stub
		this.ret = ret;
	}

	public String getMessage() {
		return (getMessage(ret));
	}

	public static String getMessage(final int exceptionID) {

		String message = null;

		switch (exceptionID) {
		case NOT_INITIALISED:
			message = "NOT_INITIALISED";
			break;
		case INVALID_PARAMETER:
			message = "INVALID_PARAMETER";
			break;
		case UNKNOWN_COMPONENT:
			message = "UNKNOWN_COMPONENT";
			break;
		case EXCEEDS_MAX_SESSION:
			message = "EXCEEDS_MAX_SESSION";
			break;
		case MEMORY_UNAVAILABLE:
			message = "MEMORY_UNAVAILABLE";
			break;
		case FAILED:
			message = "FAILED";
			break;
		default:
			message = "Unrecognised exception";
			break;

		}
		return message;
	}

}
