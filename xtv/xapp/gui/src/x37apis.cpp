// X37Apis.cpp : implementation file
//

#ifdef XAPP_PROJECT_3B /* also 3C */

#include "x37apis_3b.cpp"

#elif  XAPP_PROJECT_HPF1
 
#include "x37apis_hpf1.cpp"

#elif  XAPP_PROJECT_DD

#include "x37apis_dd.cpp"

#elif  XAPP_PROJECT_RCM_ON_2SR

#include "x37apis_rcm_2sr.cpp"

#elif  XAPP_PROJECT_PVOD

#include "x37apis_pvod.cpp"

#elif  XAPP_PROJECT_DIRECTV
// TODO: IF@NDS Who is using this API at all ?
//#include "x37apis_dtv.cpp"

#elif XAPP_PROJECT_SKIT

#include "x37apis_skit.cpp"

#elif XAPP_PROJECT_HOT

#include "x37apis_hot.cpp"

#endif


