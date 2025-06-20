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


#ifndef __AX_INTERNAL_ANIM_STATE_HXX__
#define __AX_INTERNAL_ANIM_STATE_HXX__


typedef enum
{
    /*Animation Object has been created*/
    ANIM_STATE_INVALID = 0x0000,

    /*
     * Animation Object is configured by the user
     */
    ANIM_STATE_START, /*0x0001*/

    /*
     * Animation Object is activated
     */
    ANIM_STATE_RUNNING, /*0x0002*/
    /*
     * Animation Object is Started by the user and it is running
     */
    ANIM_STATE_STOPPED, /*0x0003*/
    /*
     * Animation Object is either Stopped by the user or completed animating
     */
    ANIM_STATE_PAUSED, /*0x0004*/
    /*
     * Animation Object is paused by the user
     */
    ANIM_STATE_RESUME, /*0x0005*/
    /*
     * Animation Object is destroyed by the user
     */
    ANIM_STATE_DESTROYED, /*0x0006*/

    /*
     * Animation Object is destroyed by the user
     */
    ANIM_STATE_REVERSE /*0x0007*/

}AXNativeObjectState;

#endif /*!__AX_INTERNAL_ANIM_STATE_HXX__*/

