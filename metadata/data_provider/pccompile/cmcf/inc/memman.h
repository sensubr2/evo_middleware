#ifndef _MEMMAN_H_
#define _MEMMAN_H_

#include "system_common.h"

/** \addtogroup MEMMAN
  * \{
  */

/*===========================================================================*/
/**
  * \brief Returns component version string
  *
  * \param[out] pStaticVersionString null terminated version string
  * \return returns MEMMAN_OK
  *
  * Retrieves the standard component's version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_GetVersionString(char* pStaticVersionString);

/*===========================================================================*/
/**
  * \brief Initialises the component client's library
  *
  * \return returns MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  *
  * Initializes the component's client library
  */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_Init(void);

/*===========================================================================*/
/**
  * \brief Terminates the component client's library
  *
  * \return returns MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  *
  * Terminates the component's client library
  */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_Term(void);



/** \cond INTERNAL_API */
/* MEMMAN_Init is deprecated, so this is just provided for backward
 * compatibility */
#define MEMMAN_Init MEMMAN_API_Init
/** \endcond */

/** \}
   */
#endif    /* _MEMMAN_H_ */

