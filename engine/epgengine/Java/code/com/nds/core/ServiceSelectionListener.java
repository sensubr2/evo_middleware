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
*  Task/Module Name    :  com.nds.core.ServiceSelectionListener  object implementation
*  File Name           :  ServiceSelectionListener .java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   gibsonw  $$Date:   Sep 29 2003 10:25:12  $
*
******************************************************************************/

package com.nds.core;

import java.net.URL;

/**
 * <p>Specifies the interface to a listener for service selection events generated
 * from within the <code>com.nds.core.ServiceSelection</code> class.</p>
 */

public
interface ServiceSelectionListener
{
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//

	/**
	 * This method is invoked after a successful channel tune.
	 * <P>For Evolution: if the new service has data, <code>serviceSelected(URL base)</code>
	 * will be invoked.
	 *
	 * @param	base	A URL providing the root of any current data directory,
	 *					when a tune has completed to a service which holds data.
     *                  The string representation of this URL will take the form
     *                  dsmcc:/&lt;DSMCC CAROUSEL ID&gt;/ For example:
     *                  <I>dsmcc:/00000004/</I>
	 * @return <code>true</code> if the event is handled by the application or
     *         <code>false</code> otherwise. Returning <code>false</code> will cause
     *         the application to exit unless the start trigger event is handled
     *         with a default start trigger handler that has been installed with
     *         {@link com.nds.core.CoreApp#installDefaultStartTriggerHandler}.
	 */
	public
	boolean serviceSelected( URL base );
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * This method is invoked after a successful channel tune instead of
	 * <code>serviceSelected(URL base)</code>, if the new service doesn't have
	 * data.
        *
	 * @return The return value for this method is ignored.
	 */
	public
	boolean serviceSelected();

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * This method is invoked after a successful channel tune instead of
	 * <code>serviceSelected(URL base)</code> if the new service appeared to have
     * data content but the start trigger did not arrive in the time required. This
     * will cause the application to exit unless the start trigger event is handled
     * with a default start trigger handler that has been installed with
     * {@link com.nds.core.CoreApp#installDefaultStartTriggerHandler}
     *
	 * @return The return value for this method is ignored.
	 */
	public
	boolean serviceSelectedURLTimeout();
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * This method is invoked after a service tune which couldn't be completed
	 * for an unknown reason.
	 *
	 * @return The return value for this method is ignored.
	 */
	public
	boolean serviceNotSelected();

}

