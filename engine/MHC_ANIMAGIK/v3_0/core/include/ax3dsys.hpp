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
*  Description	       :  3d Initilisation class module.
*  File Name           :  ax3dsys.hpp
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/
class AX3DSys : public AXSys
{
    public:
        static AX_FUNPTR_3DANIMATION_CONFIGURE pfConfigure3DAnimation;
        static AX_FUNPTR_ACTIVATE_3D_ANIMATION  pfActivate3DAnimation;
        static AX_FUNPTR_START_3D_ANIMATION pfStart3DAnimation;
        static AX_FUNPTR_STOP_3D_ANIMATION pfStop3DAnimation;
        static AX_FUNPTR_HIDE_3D_ANIMATION pfHide3DAnimation;
        static AX_FUNPTR_SHOW_3D_ANIMATION pfShow3DAnimation;
        static AX_FUNPTR_DESTROY_3D_ANIMATION pfDestroy3DAnimation;
};

