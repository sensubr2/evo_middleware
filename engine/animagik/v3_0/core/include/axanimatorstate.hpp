
/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  Internal basic data types for composite model Modules
*  File Name           :  abstractanim.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/

#ifndef __AX_ANIMATOR_STATE_HXX__
#define __AX_ANIMATOR_STATE_HXX__

typedef enum
{
    /*
     * Animator has been created
     */
    AX_ANIMATOR_STATE_CREATED = 0x0001,

    /*
     * Animator has been started and it is in running state
     */
    AX_ANIMATOR_STATE_RUNNING = 0x0002,

    /*
     * Animator has been stopped by user or completed its rendering
     */
    AX_ANIMATOR_STATE_STOPPED = 0x0004,

    /*
     * Animator has been paused by user for rendering
     */
    AX_ANIMATOR_STATE_PAUSED = 0x0008,

    /*
     * Animator has been destroyed by user
     */
    AX_ANIMATOR_STATE_DESTROYED = 0x0010
}AXAnimatorState;


typedef enum
{
    AX_REARRANGE_THROUGH_SETZINDEX = 0x01,
    AX_REARRANGE_THROUGH_SENDTOBACK = 0x02,
    AX_REARRANGE_THROUGH_BRINGTOFRONT = 0x03
}AXRearrangeAnimator;

#endif /*!__AX_ANIMATOR_STATE_HXX__*/

