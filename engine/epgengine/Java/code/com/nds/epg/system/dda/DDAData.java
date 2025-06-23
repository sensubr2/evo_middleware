/********************************************************************************
 *           Copyright (c) 2019 Synamedia. All rights reserved.                 *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.                       *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.epg.system.dda                                *
 *  File Name           : DDAData.java  DDA->Detect Distrupt Agent              *
 *  Author              : Basavantakumar                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : This interface gives the methods to set the dda data  *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.system.dda;

public interface DDAData {

	/**
	 * Method to set action ID.
	 *
	 * @param actionId
	 *            This indicates type of action this logging will happen.
	 *            actionId value should be one of
	 *            {@link DDAAction#ACTION_CHANNEL_CHANGE}
	 *
	 * @throws IllegalArgumentException
	 *             It throws exception if invalid param is passed.
	 *
	 */
	public void setActionId(int actionId);

	/**
	 * Method to set AOCC(Act Of Channel Change) cause. This method should be 
	 * used after setting actio ID as
	 * {@link com.nds.epg.system.dda.DDAAction#ACTION_CHANNEL_CHANGE}
	 * using method {@link #setActionId(int)}
	 *
	 * @param actofChange
	 *            This indicates the act which has caused the given action.
	 *            It can be one of the act from {@link DDAAction}
	 *
	 * @throws IllegalArgumentException
	 *             It throws exception if invalid params passed or action id was not set
	 *             as {@link com.nds.epg.system.dda.DDAAction#ACTION_CHANNEL_CHANGE}.
	 *
	 */
	public void setAOCC(int actofChange);

	/**
	 * Method to get action ID.
	 *
	 * @return actionId
	 *            This indicates type of action that was set using {@link #setActionId}
	 *
	 */
	public int getActionId();

	/**
	 * Method to get AOCC(Act Of Channel Change)
	 *
	 * @return actionId
	 *            This indicates type of act that was set using {@link #setAOCC}
	 *
	 */
	public int getAOCC();
}


