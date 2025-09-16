#include "optv_lrt.h"

#define XTV_STANDARD

#include "xtvfsapi.h"

XSTATUS SIM_XMW_TIME_GetCurrent( XTIME *pTime)
{
  return X_OK;
}

//XSTATUS XMW_CONN_GetFromTag ( XCONN_MW_TAG   tag,
//							  XCONNECTION	*pConnection)
//{
//	return XMW_LRT_CONN_GetFromTag ( XCONN_MW_TAG   tag,
//							  XCONNECTION	*pConnection);
//}
//
//XSTATUS XMW_CONN_GetStreamComponentInfo(XCONNECTION		         connection,
//                                        MW_STREAM_COMPONENT_REF *pComponent_ref,
//                                        XBOOL        			*pIs_running,
//										XSTREAM_COMPONENT_INFO	*pComponent_info)
//{
//	return XMW_LRT_CONN_GetStreamComponentInfo(XCONNECTION		         connection,
//                                        MW_STREAM_COMPONENT_REF *pComponent_ref,
//                                        XBOOL        			*pIs_running,
//										XSTREAM_COMPONENT_INFO	*pComponent_info);
//}
//
//XSTATUS XMW_TIME_GetCurrent( XTIME *pTime)
//{
//	 return XMW_LRT_TIME_GetCurrent( XTIME *pTime);
//}
