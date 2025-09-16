#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV
#define MS_SUB_COMPONENTS_ID	_MIL_G_DBG
typedef enum
{/* New Block (also contains information about lost messages) */
 START_NEW_BLOCK__BLOCK_NO_d_LAST_BLOCK_LOST_d_BUFFER_FULLNESS_d = 1,
 /* Lost sync */
 LOST_SYNC__BYTES_LOST_d,
 /* Excessively long milestone */
 LONG_MILESTONE_ABORTED__SEQ_NO_d_COMP_ID_d_SUBCOMP_ID_d_MIL_ID_d_STAT_d
} XDEBUG_DEBUG_MILESTONES;


