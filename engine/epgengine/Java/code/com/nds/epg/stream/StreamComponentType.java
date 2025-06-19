/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  ComponentType.java    								*
 *  Author              :  Latish G		                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.stream;

/**
 * ComponentType constants are the different types of components that could be present 
 * present in the stream. The application can query the status of any of the components or 
 * choose to enable/disable the decoding of any of them. If the component is to be purchased,
 * application can indicate the component type in the purchase option.
 * 
 */
public interface StreamComponentType {
	/** Video component */
	int VIDEO_MASK = 0x00000001;

	/** Audio component */
	int AUDIO_MASK = 0x00000002;

	/** Low speed data component */
	int DATA_MASK = 0x00000004;

	/** Subtitle component */
	int SUBTITLE_MASK = 0x00000008;

	/** Teletext component */
	int TELETEXT_MASK = 0x00000010;

	/** DSMCC data component */
	int DSMCC_MASK = 0x00000020;

	/** Trigger component */
	int TRIGGER_MASK = 0x00000040;

	/** component type is unkown */
	int UNKOWN = 0x80000000;
	
	/** Maximum component type value */
	int MAX_COMPONENT_TYPE = 0x07;

}
