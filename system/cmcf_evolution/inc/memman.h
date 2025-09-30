#ifndef _MEMMAN_H_
#define _MEMMAN_H_

#include "system_common.h"
#include "memman_api.h"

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


/*===========================================================================*/
/**   
 * \brief Get memory size information of default pool. 
 *
 * \param[in] infoType type of the information requested:
 *                1. MEMMAN_API_MemInfoBlockHeaderSize: size of a block header;
 *                  Note: Currently supported to return BLOCK_LOG_SIZE for EVOLUTION.   
 *                2. ZERO : in error condition
 * 
 *  \retval size a memory size in bytes.
 */
/*===========================================================================*/
uint32_t MEMMAN_API_GetMemorySize(MEMMAN_API_MemInfo infoType);

 /*===========================================================================*/

 /*!
 *  \brief         This function terminates Diag
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  MEMMAN_API_STATUS_OK if completed successfully.
 *                  MEMMAN_API_STATUS_FAILURE The function has failed.
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          It just terminates DIAG */
 /*===========================================================================*/

SYSTEM_STATUS MEMMAN_TermDiag(void);



/** \cond INTERNAL_API */
/* MEMMAN_Init is deprecated, so this is just provided for backward
 * compatibility */
#define MEMMAN_Init MEMMAN_API_Init
/** \endcond */

/** \}
   */
#endif    /* _MEMMAN_H_ */

