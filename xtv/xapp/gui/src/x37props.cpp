// X37prop.cpp : implementation file
//

#ifdef XAPP_PROJECT_3B /* also 3C */

#include "x37prop_3b.cpp"

#elif  XAPP_PROJECT_HPF1
 
#include "x37prop_hpf1.cpp"

#elif  XAPP_PROJECT_DD

#include "x37prop_dd.cpp"

#elif  XAPP_PROJECT_RCM_ON_2SR

#include "x37prop_rcm_2sr.cpp"

#elif  XAPP_PROJECT_PVOD || XAPP_PROJECT_DIRECTV
//TODO: find out what all those are need ?, using the only avabiable one the pvod one
#include "x37prop_pvod.cpp"

#elif  XAPP_PROJECT_DIRECTV

#include "x37prop_dtv.cpp"

#elif XAPP_PROJECT_SKIT

#include "x37prop_skit.cpp"

#elif XAPP_PROJECT_HOT

#include "x37prop_hot.cpp"

#endif


