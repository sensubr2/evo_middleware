/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Krakatoa 2
 *  Task/Module Name    :  java.util.EventObject object implementation
 *  File Name           :  EventObject.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $$Author:   CoulS  $$Date:   Nov 28 2002 16:45:18  $
 *
 ******************************************************************************/

package java.util;

/**
 * Generic root class for all system "Events".
 */
public class EventObject {

	protected transient Object source;

	/**
	 * Construct a prototypical event object.
	 * 
	 * @param src
	 *            the object on which the event occurred on.
	 */
	public EventObject(Object src) {
		source = src;
	}

	/**
	 * Return the object on which this event occurred.
	 * 
	 * @return the object on which this event occurred.
	 */
	public Object getSource() {
		return source;
	}
}
