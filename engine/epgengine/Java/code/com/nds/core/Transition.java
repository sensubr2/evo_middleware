package com.nds.core;

/** 
 * Generic interface used to identify classes which use transition.
 */
public abstract class Transition {
	/**
	* This suggests that the type of transition used is FADE.
	*/
	public static final int TRANSITION_TYPE_FADE =1;
	/**
	* This API returns the type of transition being applied.
	*/
	public abstract int getTransitionType();
}

