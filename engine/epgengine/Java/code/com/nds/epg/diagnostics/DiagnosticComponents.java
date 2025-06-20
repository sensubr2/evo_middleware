/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DiagnosticsManager.java
 *  Author              :  Raghu G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

/**
 * The <code>DiagnosticComponents</code> interface is a generic interface that
 * defines the various software components with their identifiers, whose
 * diagnostics information is made available to the application. For e.g, the
 * iEngine, VMEngine, AppEngine and others.
 */
public interface DiagnosticComponents {

	/**
	 * Identifier determing the iEngine software component
	 * 
	 */
	public static final byte IENGINE = 1;

	/**
	 * Identifier determing the VMEngine software component
	 * 
	 */
	public static final byte VMENGINE = 2;

	/**
	 * Identifier determing the HTML Engine software component
	 * 
	 */
	public static final byte HTMLENGINE = 3;

	/**
	 * Identifier determing the AppMgr software component
	 * 
	 */
	public static final byte APPMGR = 4;

	/**
	 * Identifier determing the Application software component
	 * 
	 */
	public static final byte APPLICATION = 5;

	/**
	 * Identifier determing the CASM software component
	 * 
	 */
	public static final byte CASM = 6;

	/**
	 * Identifier determing the AppEngine software component
	 * 
	 */
	public static final byte APPENGINE = 7;

	/**
	 * Identifier determing the Core software component
	 * 
	 */
	public static final byte MIDDLEWARE = 8;

	/**
	 * Identifier determing the Reciever software component
	 * 
	 */
	public static final byte RECVSOFTWARE = 9;

	/**
	 * Identifier determining the HDI2CDI software component
	 * 
	 */
	public static final byte HDI2CDISHIM = 10;

	/**
	 * Identifier determining the GRAPHICS software component
	 * 
	 */
	public static final byte GRAPHICS = 11;

	/**
	 * Identifier determining the VERIFIER GLUE software component
	 * 
	 */
	public static final byte VERIFIER_GLUE = 12;

	/**
	 * Identifier determining the XTV software component
	 * 
	 */
	public static final byte XTV = 13;
	/**
	 * Identifier determining the EPGENGINE software component
	 *
	 */
	public static final byte EPGENGINE = 14;

     /**
     * Identifier determining the NetFront Browser software component
     * 
     */
    public static final byte NETFRONT_BROWSER= 15;

     /**
     * Identifier determining the Application Catalog Management software component
     * 
     */
    public static final byte ACM= 16;
    
}
