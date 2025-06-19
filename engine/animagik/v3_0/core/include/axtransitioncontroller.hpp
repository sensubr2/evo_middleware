/* ***********************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	AXEffectController.hpp
*  Description		:	Interface to get the current progression time for the time based animation effect
*  Author		    :	Isha Dave
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision: 05  $$Author:ishab     $$Date: 2012 Jan 14    $
*
***************************************************************************************/


#ifndef __AXTRANSITIONCONTROLLER_HPP__
#define __AXTRANSITIONCONTROLLER_HPP__

class AXAnimator;

class AXTransitionController : public AXBase
{
    public:
        AXTransitionController();
        AX_UINT32 getCurrentProgressionTime(AXAnimator *animObj);
        ~AXTransitionController();
        void setDuration(AX_UINT32 duration);

    private:
        void updateStart();
        void updateEnd();
        void updateCruise();

        AXInterpolator interpolator;
        AX_UINT32 startTime;
        AX_UINT32 endTime;
        AX_UINT32 currentTimeProgression;
        AX_UINT32 timeElapsed;
        AX_UINT32 duration;
};



#endif  //__AXTRANSITIONCONTROLLER_HPP__

