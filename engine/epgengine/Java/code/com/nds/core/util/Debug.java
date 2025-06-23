/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.appbase
 *  File Name           :  Debug.java
 *  Author              :  PramodK
 *  Originated          :
 *
 *
 ******************************************************************************/

package com.nds.core.util;

public class Debug {

	/** Component type constant for EPG */
	public static final byte COMPONENT_TYPE_EPG = 1;

	/** Component type constant for EPGE */
	public static final byte COMPONENT_TYPE_EPGE = 2;

	/** Component type constant for iTvApp*/
	public static final byte COMP_TYPE_ITV_APPLICATION = 3;

	/** Fatal level constant */
	private static final byte FATAL = 0;

	/** Error level constant */
	private static final byte ERROR = 1;

	/** Warning level constant */
	private static final byte WARN = 2;

	/** Caution level constant */
	private static final byte CAUTION = 3;

	/** Notice level constant */
	private static final byte NOTICE = 4;

	/** Debug message constant */
	private static final byte DEBUG = 5;

	private static final byte SEVERITY_NONE = 7;

	/** Instance for EPG Debug Class */
	private static Debug _instanceEpg = null;

	/** Instance for EPGE Debug Class */
	private static Debug _instanceEngine = null;

	/** Instance for Itv Application Debug Class */
	private static Debug _instanceItv = null;

	private  boolean debugEnable = false;

	private byte componentId = 0;

	private Debug() {
	}

	/**
	 * This method creates an instance of the Debug for a particular component depending upon
	 * the parameter component type.
	 *
	 * @param compType
	 *            type of the component   - <li>COMP_TYPE_EPG</li> <li>COMP_TYPE_EPGENGINE</li> <li>COMP_TYPE_ITV</li>
	 *
	 * @return An Instance of the Debug depending upon component type -
	 *         subsequent calls to this method will return the same instance
	 */
	public static Debug getInstance(byte componentType) {

		 Debug _instance = null;

		switch (componentType) {
		case COMPONENT_TYPE_EPG:
			if (_instanceEpg == null) {
				_instanceEpg = new Debug();
			}
			_instance = _instanceEpg;
			break;

		case COMPONENT_TYPE_EPGE:
			if (_instanceEngine == null) {
				_instanceEngine = new Debug();
			}
			_instanceEngine.componentId = natGetEngineXDebugComponentId();
			_instance = _instanceEngine;
			break;

		case COMP_TYPE_ITV_APPLICATION:
			if (_instanceItv == null) {
				_instanceItv = new Debug();
			}
			_instance = _instanceItv;
			break;
		default:
			break;
		}

		return _instance;
	}

	/**
	 * Prints the message in the console and also to a file in HDD along with
	 * severity level, file name and fiunction name if Core Type is greater than or equal to CORE_40.
	 * otherwise Prints the message in console.
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
	 *
	 * @param s
	 *            message
	 * @param severityLevel
	 *            Severity level among NOTICE, ERROR, WARN , DEBUG etc.
	 * @param className
	 *            Optional parameter, the file name in which the log is printed,
	 *            to ignore this parameter blank string ""
	 * @param methodName
	 *            Optional parameter, the method name in which the log is
	 *            printed, to ignore this parameter blank string ""
	 *
	 *
	 */
	private void printLog(String className, String methodName,
			byte severityLevel, String s) {
		if (debugEnable) {
			natPrintLog(componentId, severityLevel, className, methodName, s);
		}
	}

	/**
	 * Prints the debug message in the console and also to a file in hard disk
	 * along with class name, method name and severity level - Debug
	 * if Core Type is greater than or equal to CORE_40.
	 * otherwise Prints the message in console.
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
	 *
	 * @param s
	 *            message
	 * @param className
	 *            Optional parameter, the file name in which the log is printed,
	 *            to ignore this parameter pass blank string ""
	 * @param methodName
	 *            Optional parameter, the method name in which the log is
	 *            printed, to ignore this parameter blank string ""
	 */
	public void printDebug (String className, String methodName, String s) {

		printLog(className, methodName, DEBUG, s);

	}

	/**
	 * Prints the warning message in the console and also to a file in hard disk
	 * along with class name, method name and severity level - WARN
	 * if Core Type is greater than or equal to CORE_40.
	 * otherwise Prints the message in console.
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
	 *
	 * @param s
	 *            message
	 * @param className
	 *            Optional parameter, the file name in which the log is printed,
	 *            to ignore this parameter pass blank string ""
	 * @param methodName
	 *            Optional parameter, the method name in which the log is
	 *            printed, to ignore this parameter blank string ""
	 *
	 */
	public void printWarn(String className, String methodName, String s) {

		printLog(className, methodName, WARN, s);

	}

	/**
	 * Prints the notice message in the console and also to a file in hard disk
	 * along with class name, method name and severity level - NOTICE
	 * if Core Type is greater than or equal to CORE_40.
	 * otherwise Prints the message in console.
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
	 *
	 * @param s
	 *            message
	 * @param className
	 *            Optional parameter, the file name in which the log is printed,
	 *            to ignore this parameter pass blank string ""
	 * @param methodName
	 *            Optional parameter, the method name in which the log is
	 *            printed, to ignore this parameterblank string ""
	 *
	 */
	public void printNotice(String className, String methodName, String s) {

		printLog(className, methodName, NOTICE, s);

	}

	/**
	 * Prints the fatal message in the console and also to a file in hard disk
	 * along with class name, method name and severity level - FATAL
	 * if Core Type is greater than or equal to CORE_40.
	 * otherwise Prints the message in console.
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
	 *
	 * @param s
	 *            message
	 * @param className
	 *            Optional parameter, the file name in which the log is printed,
	 *            to ignore this parameter pass blank string ""
	 * @param methodName
	 *            Optional parameter, the method name in which the log is
	 *            printed, to ignore this parameter pass null
	 *
	 */
	public void printFatal(String className, String methodName, String s) {

		printLog(className, methodName, FATAL, s);

	}

	/**
	 * Prints the error message in the console and also to a file in hard disk
	 * along with class name, method name and severity level - ERROR
	 * if Core Type is greater than or equal to CORE_40.
	 * otherwise Prints the message in console.
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
	 *
	 * @param s
	 *            message
	 * @param className
	 *            Optional parameter, the file name in which the log is printed,
	 *            to ignore this parameter pass blank string ""
	 * @param methodName
	 *            Optional parameter, the method name in which the log is
	 *            printed, to ignore this parameter blank string ""
	 *
	 */

	public void printError(String className, String methodName, String s) {

		printLog(className, methodName, ERROR, s);

	}

	/**
	 * Prints the cation message in the console and also to a file in hard disk
	 * along with class name, method name and severity level - CAUTION
	 * if Core Type is greater than or equal to CORE_40.
	 * otherwise Prints the message in console.
	 * @see com.nds.core.Environment.CORE_31
	 * @see com.nds.core.Environment.CORE_40
	 *
	 * @param s
	 *            message
	 * @param className
	 *            Optional parameter, the file name in which the log is printed,
	 *            to ignore this parameter pass blank string ""
	 * @param methodName
	 *            Optional parameter, the method name in which the log is
	 *            printed, to ignore this parameter blank string ""
	 *
	 *

	public void printCaution(String className, String methodName, String s) {

		printLog(className, methodName, CAUTION, s);

	}
	*/

	/**
	 * This method enables/disables the debug prints.
	 *
	 * @param flag
	 *            true - enable debug logs and false - disable debug logs
	 */
	public void enableDebug(boolean flag) {
		debugEnable = flag;
	}

	/**
	 * This method is used to know whether debug logs are enabled or disabled.
	 *
	 *@return debugEnable
	 */

	public boolean isDebugEnabled() {
		return debugEnable;
	}

	/**
	*This method registers the with XDEBUG module for logging the debug logs.
	* if Core Type is greater than or equal to CORE_40.
	* @param compName
	*		 	name of the component which is registering
	* @throws InvalidParameterException
	*			If compName is null
	* @return componentId  of the registered component is succes, -1 on failure.
	*/

	public byte registerXdebugComponent(String componentName)
		throws IllegalArgumentException {
			if(componentName == null || componentName.length() == 0){
				throw new IllegalArgumentException("Null Component Name");
				}
			componentId = natRegisterXdebugComponent(componentName, debugEnable);
			return componentId;
	}


	private static native void natPrintLog(byte componentId, byte severityLevel, String fileName, String methodName, String s);

	private static native byte natRegisterXdebugComponent(String componentName, boolean enableXdebug);

	private static native byte natGetEngineXDebugComponentId();

}

