/* ***********************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	axmoveeffect.hpp
*  Description		:	Interface to define move effect in Animagik
*  Author		    :	Isha Dave
*
****************************************************************************************************/

#ifndef __AXMOVEEFFECT_HPP__
#define __AXMOVEEFFECT_HPP__

class AX_Position
{
	public:
		AX_INT32 x;
		AX_INT32 y;
};


class AXMoveEffect: public AXAbstractEffect
{
	public:
		/*
		 * Move effect Constructor
		 */
		AXMoveEffect(AX_Position startPosition, AX_Position endPosition);

		/*
		 * To return the current frame for display wrt to current time.
		 */
		AX_ERROR_CODE applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj);

		/*
         * Method to set the start params of animation effect
         */
		AX_ERROR_CODE setStartEffect(AXFrameProperties *currentFrame);

        /*ReSet the effect properties after the Reverse*/
        AX_ERROR_CODE resetEffect();


	private:
		AX_Position startPosition;  // co-ordinate position  at start
		AX_Position endPosition;	  // co-ordinate position  at end
		AX_BOOL stillEffect;  // flag true if start and end position same and vice versa
		AX_Position userStartPosition;  // co-ordinate position  at start
		AX_Position userEndPosition;	  // co-ordinate position  at end

};

#endif  //__AXMOVEEFFECT_HPP__
