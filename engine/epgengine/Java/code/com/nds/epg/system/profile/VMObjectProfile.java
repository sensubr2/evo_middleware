/********************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.epg.system.profile                            *
 *  File Name           : VMObjectProfile.java                                  *
 *  Author              : Shivesh Gupta                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : Has methods specific to VM object profiling module    *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.system.profile;

/**
 * This interface will define the methods specific to profile VM component.
 */
public interface VMObjectProfile extends Profile {
	
	public void printAll();

	public long getMCHAITotalSize();
}
