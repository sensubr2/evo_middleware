/* **************************************************************************
 *  Copyright (c) 2013  : Cisco Video Technologeis
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  DiskDuration.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Interface related to disk utilites
 *  
 ******************************************************************************/
package com.nds.epg.system;

public interface DiskDuration {
	/**
	 * Method to get Full disk duration
	 * 
	 * @return full disk duration (sec)
	 */
	public long getFullDuration();

	/**
	 * Method to get Used disk duration
	 * 
	 * @return used disk duration (sec)
	 */
	public long getUsedDuration();

	/**
	 * Method to get Free disk duration
	 * 
	 * @return free disk duration (sec)
	 */
	public long getFreeDuration();

	/**
	 * Method to get Estimated disk duration of all Booked programs. This is
	 * applicable for USER partition type only.
	 * 
	 * @return estimated disk duration (sec)
	 */
	public long getEstimatedDuration();

}
