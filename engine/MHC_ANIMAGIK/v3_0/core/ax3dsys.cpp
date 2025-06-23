/*****************************************************************************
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
 *  Description         :  Class represents the 3D initialisation
 *  File Name           :  ax3dsys.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axaniminterface.h"
#include "axclient.hpp"
#include "ax3dtype.hpp"
#include "aximage.hpp"
#include "axhost.hpp"
#include "axsharedsurf.hpp"
#include "axnonsharedsurf.hpp"
#include "axsys.hpp"
#include "ax3dsys.hpp"
#include "axlogger.hpp"

/*Static 3d class variables are defined below*/

/*Used to configure the host to configure the 3D animation*/
AX_FUNPTR_3DANIMATION_CONFIGURE  AX3DSys::pfConfigure3DAnimation;

/*Used to activate the host to configure the 3D animation*/
AX_FUNPTR_ACTIVATE_3D_ANIMATION AX3DSys::pfActivate3DAnimation; 

/*Used to start the host to configure the 3D animation*/
AX_FUNPTR_START_3D_ANIMATION  AX3DSys::pfStart3DAnimation;

/*Used to stop the host to configure the 3D animation*/
AX_FUNPTR_STOP_3D_ANIMATION  AX3DSys::pfStop3DAnimation;

/*Used to Hide the host to configure the 3D animation*/
AX_FUNPTR_HIDE_3D_ANIMATION  AX3DSys::pfHide3DAnimation;

/*Used to show the host to configure the 3D animation*/
AX_FUNPTR_SHOW_3D_ANIMATION  AX3DSys::pfShow3DAnimation;

/*Used to destroy the host to configure the 3D animation*/
AX_FUNPTR_DESTROY_3D_ANIMATION  AX3DSys::pfDestroy3DAnimation;

