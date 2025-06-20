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
 *  Project Name        :  VmEngine
 *  Task/Module Name    :  GregorianCalendar
 *  File Name           :  GregorianCalendar.java
 *  Author              :  Steve Coul
 *  Originated          :  uchai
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
 * All calendars supported by the NDS VmEngine are Gregorian. This class is
 * simply a place holder for functionality within the <code>Calendar</code>
 * class.
 */
public class GregorianCalendar extends Calendar {
	/**
	 * Constructs a GregorianCalendar based on the current time in the given
	 * time zone with the default locale.
	 * 
	 * @param zone
	 *            the given time zone.
	 */

	public GregorianCalendar(TimeZone zone) {
		super(zone);
	}
}
