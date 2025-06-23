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
 *  File Name           : Profile.java                                          *
 *  Author              : Shruthi H.M                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : Has methods generic to all profiling modules          *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.system.profile;

/**
 * This interface will define the generic methods which are essential to profile
 * STB Components.
 */
public interface Profile {

	/*
	 * Note: The profile ID's defined here are in sync with the ID's in the
	 * Enum: SUPPORTED_PROFILES, defined in System.h
	 */ 
	/**
	 * <code>GRAPHICS_PROFILE</code> indicates the profile ID for Graphics 
	 * component 
	 */
	public static final int GRAPHICS_PROFILE = 1;

	/**
	 * <code>VM_OBJECT_PROFILE</code> indicates the profile ID for VM 
	 * component 
	 */
	public static final int VM_OBJECT_PROFILE = 2;

	/**
	 * MAX_PROFILES_SUPPORTED indicates the maximum number of components
	 * supporting profiling(MAX_PROFILES_SUPPORTED-1)
	 */

	public static final int MAX_PROFILES_SUPPORTED = 3;

	/**
	 * Enable the profiling for the respective components. Calling enable() will
	 * cause all subsequent Native calls to be profiled until disable() or
	 * clear().
	 */
	public void enable();

	/**
	 * Disable the profiling for the respective components. Calling disable()
	 * will cause all subsequent Native calls to stop profiling.
	 */
	public void disable();
	
	/**
	 * This prints the Profiling data to the console.
	 */
	public void print();

	/**
	 * This method clears the previous profiling data.
	 */
	public void clear();

	/**
	 * Returns the profile id like ({@link #GRAPHICS_PROFILE} or 
	 * {@link #VM_OBJECT_PROFILE})
	 * when a particular profile is enabled.
	 */
	public int getProfileID();

}
