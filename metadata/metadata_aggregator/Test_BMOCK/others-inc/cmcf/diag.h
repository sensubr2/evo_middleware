#ifndef DIAG_H_
#define DIAG_H_

#include "system_common.h"
#include "diag_common.h"

/**
  * \defgroup CMCF_EVOLUTION_DIAGNOSTICS CMCF_EVOLUTION_DIAGNOSTICS
  */

/**
* \addtogroup CMCF_EVOLUTION_DIAGNOSTICS
* \{
*/

#define DIAG_ID         (3)

/** \brief Status returned when an action is successfully performed */
#define DIAG_STATUS_SUCCESS     SYSTEM_MAKE_COMPONENT_STATUS(DIAG_COMP_ID, DIAG_ID, SEVERITY_NONE, DIAG_CMN_E_SUCCESS)


#define DIAG_Init()    ((SYSTEM_STATUS) DIAG_STATUS_SUCCESS)

#define DIAG_Term()    ((SYSTEM_STATUS) DIAG_STATUS_SUCCESS)


/** \}
   */

#endif    /* DIAG_H_ */

