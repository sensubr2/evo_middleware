/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 *********************************************************************************
 *                                                                             	*
 *  Project Name         :  ResourcePool                                       	*
 *  Task/Module Name     :  com.nds.core.epg.resourcepool                       	*
 *  File Name            :  ColorPalette.Java			                 		*
 *  Author               :  Praveen P. Sabade.                                        		*
 *  Originated           :                                                 		*
 *                                                                             	*
 *  Description          :  								                 		*
 *																			  	*
 *********************************************************************************/

package com.nds.core.epg.resourcepool;

public class ColorPalette {
	int[] palette;
	int colorMode = 0;

	public int getColorMode() {
		return this.colorMode;
	}

	public int[] getPalette() {
		return this.palette;
	}
}
