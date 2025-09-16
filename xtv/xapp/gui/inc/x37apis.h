// X37Apis.cpp : implementation file
//

#ifdef XAPP_PROJECT_3B /* also 3C */

#include "x37apis_3b.h"

#elif  XAPP_PROJECT_HPF1
 
#include "x37apis_hpf1.h"

#elif  XAPP_PROJECT_DD

#include "x37apis_dd.h"

#elif  XAPP_PROJECT_RCM_ON_2SR

#include "x37apis_rcm_2sr.h"

#elif  XAPP_PROJECT_PVOD

#include "x37apis_pvod.h"

#elif  XAPP_PROJECT_DIRECTV
// TODO: IF@NDS some one uses those files at all ???
//#include "x37apis_dtv.h"

#elif XAPP_PROJECT_SKIT

#include "x37apis_skit.h"

#elif XAPP_PROJECT_HOT

#include "x37apis_hot.h"

#endif


