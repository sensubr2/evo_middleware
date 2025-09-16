/*===========================================================================*/
/** @mainpage optv_lrt.h 
*
*
*
*
*
*
*/
/*===========================================================================*/

#include "xtvtypes.h"
#include "ndstypes.h"
#include "tv_core.h"
#include "xt_t448.h"

/******************** TYPE DEFINITIONS ****************************************/

typedef XCONNECTION XCONN_MW_TAG;


/********************************************************************************************************/

/** @brief the function gets xconnection from the identifying MW tag.
*
*  @param[in]  tag					MW tag identifying the connection
*
*  @param[out] pConnection			The xconnection matching the tag
*
*  @return #XSTATUS_OK              Upon successful completion.
*									Other #XSTATUS value if an error occurred.
************************************************************************************/
XSTATUS XMW_CONN_GetFromTag ( XCONNECTION   tag,
							  XCONNECTION	*pConnection);



 
/** @} 
    * End of group belonging
    */
