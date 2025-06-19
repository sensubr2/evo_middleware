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
*  Project Name        :
*  Task/Module Name    :  com.nds.core.OSDPlane object implementation
*  File Name           :  OSDPlane.java
*  Author              :  Bonnie M
*  Originated          :  Bonnie M
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:
*
******************************************************************************/

package com.nds.core;

    /**
     * Access to OnScreen display plane. This class is a final class and
     * can't be extended. It exposes APIs to perform
     * OSD Plane related tasks.
     */

public final class OSDPlane {

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//

	
    private static native boolean stopOSDComposition();
    private static native boolean resumeOSDComposition();

     /**
     * To freeze the OSD Plane. This call basically stops the refresh operation.
     * Once freeze is done, update on OSD plane, still plane, animation plane
     * and overlays will not be updated on the output(TV) till an unfreeze is done.
     *  Disclaimer: 1. EPG must unfreeze the OSD plane after use.
     *	 2. In case of multiple freeze, EPG must call unfreeze() how many ever times it called freeze()
     *	 3. This API works on HDI(4 surface platforms - simulator) and CDI platforms.
     */
    public static boolean freeze()
    {
		return stopOSDComposition();
    }
     /**
     * To unfreeze the OSD Plane. This call basically resumes the refresh operation.
     *	When the unfreeze is done updated OSD plane will start getting updated
     *  on the output(TV).
     */
    public static boolean unfreeze()
    {
        return resumeOSDComposition();
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//
	/**
	 * This API applies the transition on the OSD Plane.
	 * @return
	 * 			Return value indicates whether the transition was initiated successfully.
	 *
	 * @throws IllegalArgumentException
	 *             If the arguments are not valid. For example if the transition object is null or the configuration of the transition is not valid.
	 *
	 * @throws UnsupportedOperationException
	 *             If the transition is not supported.
	 *
	 */
	public static boolean applyTransition(Transition transition, TransitionListener transitionListener) throws IllegalArgumentException, UnsupportedOperationException
	{
		int transition_response =-1;

		if(transition == null)
		{
			throw new IllegalArgumentException("Illegal transition to apply.");
		}

		/* Set the transition listener */
		if (osdTransitionListener == null)
		{
			osdTransitionListener = new OSDTransitionListener();
			natSetListener(osdTransitionListener);
		}

		/* if a transition is already running. No other transitions can be scheduled */
		if (osdTransitionListener.state == TransitionListener.TRANSITION_STARTED)
		{
			return false;
		}

		if(transition.TRANSITION_TYPE_FADE == transition.getTransitionType())
		{

			FadeTransition fd = new FadeTransition();
			fd = (FadeTransition) transition;

			if ( ( fd.startAlpha > FadeTransition.FULLY_OPAQUE ) || ( fd.startAlpha < FadeTransition.FULLY_TRANSPARENT ) || ( fd.endAlpha > FadeTransition.FULLY_OPAQUE ) || ( fd.endAlpha < FadeTransition.FULLY_TRANSPARENT ) || ( fd.duration <= 0 ) )
			{
				throw new IllegalArgumentException("Transition configurations are invalid");
			}

			/* Register the listener */
			theListener = transitionListener;

			/** Timer base Logic to be applied here **/
			transition_response = natApplyTransition(fd.startAlpha, fd.endAlpha, fd.duration);

			if( transition_response == -1 )
			{
				return false;
			}
			else
			{
				transitionListener.transitionState(transitionListener.TRANSITION_STARTED);
				osdTransitionListener.state = TransitionListener.TRANSITION_STARTED;
			}

			/*** till HERE ****/
		}
		else
		{
			throw new UnsupportedOperationException("Transition type is not supported");
		}


		return true;
	}

	private static native void natSetListener(OSDTransitionListener osdListener);
	private static native int natApplyTransition(int startAlpha, int endAlpha, int duration);

	/* private member to recieve status of Transitions */
	private static OSDTransitionListener osdTransitionListener = null;
	private static TransitionListener	theListener = null;
	private static class OSDTransitionListener{

		/* EventHandler for Middleware */
		void event( int code )
		{
			state = code;
			if (theListener != null)
			{
				theListener.transitionState(code);
			}
		}

		protected OSDTransitionListener() {
			state = TransitionListener.TRANSITION_COMPLETED;
		}

		/* Maintains the state of the OSD Transistion */
		private int state;
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}
