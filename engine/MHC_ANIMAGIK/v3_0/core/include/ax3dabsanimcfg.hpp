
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


#ifndef __AX_3D_ABS_ANIM_CFG_HXX__
#define __AX_3D_ABS_ANIM_CFG_HXX__

class AX3DAbsAnimCfg : public AXAbstractConfiguration
{

};

class AX3DSceneAnimCfg : public AX3DAbsAnimCfg
{
    public:
        AX3DSceneAnimCfg()
        {
            sceneHandle = NULL;
            startTime = 0;
            endTime = 0;
            loopPlayMode = AX_NO_LOOP_PLAY;
            loopCount = 0;
            srcTexMapList.map = NULL;
            srcTexMapList.size = 0;
        }

        AXSceneHandle sceneHandle;
        AX_UINT32 startTime;
        AX_UINT32 endTime;

        /* Loop Play Mode */
        AX_ANIM_LOOP_PLAY_MODE loopPlayMode;

        /*
         * Method to set loop counter value.
         * Indicates the no. of times animation to repeat Default value is considered as infinite loop counter
         * on LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO. No effect on NO_LOOP_PLAY
         */
        AX_INT32 loopCount;

        /* dst image where the animation have to be rendered*/
        AX_TEXT_MAP_LIST srcTexMapList; 
        
};

#endif /*!__AX_3D_ABS_ANIM_CFG_HXX__*/


