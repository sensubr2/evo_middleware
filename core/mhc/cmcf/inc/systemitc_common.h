#ifndef _SYSTEM_ITC_COMMON_H_
#define _SYSTEM_ITC_COMMON_H_

#include "system_common.h"

/** \addtogroup SYSTEMITC
  * \{
  */

/*!< \brief Common API ID for SYSTEMITC error codes. */
#define SYSTEMITC_COMMON_ID (1U)
/*!< \brief Component ID for SYSTEMITC. */
#ifndef SYSTEMITC_COMP_ID
#define SYSTEMITC_COMP_ID (99U)
#endif /* SYSTEMITC_COMP_ID */
/*!< \brief Default return for success. */
#define SYSTEMITC_OK     (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_NONE,      0))
/*!< \brief Error return where there is not a more suitable specific error values available. */
#define SYSTEMITC_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   1))
/*!< \brief A bad parameter has been passed to one of the SYSTEMITC functions.  Often caused when a NULL queue pointer is passed. */
#define SYSTEMITC_ERR_PARAMETER (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   2))
/*!< \brief This return value indicates that #SYSTEMITC_API_PendEvent() has timed out without a message having been received. */
#define SYSTEMITC_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   3))

/*===========================================================================*/
/**
 * \brief Returns the SYSTEMITC version string.
 * Retrieves the standard component version string, whose length cannot
 * exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * \param[out] pStaticVersionString null terminated version string.
 *
 * \retval #SYSTEMITC_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_GetVersionString(char *pStaticVersionString);

 /** \}
   */
#endif /* _SYSTEM_ITC_COMMON_H_ */

