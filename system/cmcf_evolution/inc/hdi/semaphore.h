#ifndef _CMCF_SEM_H
#define _CMCF_SEM_H

#include "ucos.h"

/** \defgroup SEMAPHORE Semaphore wrappers for HDI platform
  * \{
  */

/*!< \brief System specific semaphore definition.  */
typedef  OS_EVENT* sem_t;

/*===========================================================================*/
/**
 * \brief Initialize semaphore object SEM to VALUE.  If PSHARED then share it
 *        with other processes.
 *
 * \param[out] __sem -  semaphore to be initialized.
 * \param[in] __pshared - Not used .
 * \param[in] __value   - Initial value of semaphore.
 *
 * \retval #SYSTEM_STATUS_OK upon success.
 *
 */
/*===========================================================================*/
int sem_init (sem_t *__sem, int __pshared, unsigned int __value);

/*===========================================================================*/
/**
 * \brief Free resources associated with semaphore object SEM.
 *        Just a stub .
 *
 * \param[in] __sem -  semaphore to be destroyed.
 *
 * \retval #SYSTEM_STATUS_OK upon success.
 *
 */
/*===========================================================================*/
int sem_destroy (sem_t *__sem);

/*===========================================================================*/
/**
 * \brief Wait for SEM being posted.
 *
 * \param[in] __sem -  semaphore to wait.
 *
 * \retval #SYSTEM_STATUS_OK upon success.
 *
 */
/*===========================================================================*/
int sem_wait (sem_t *__sem);

/*===========================================================================*/
/**
 * \brief Post SEM.
 *
 * \param[in] __sem -  semaphore to post.
 *
 * \retval #SYSTEM_STATUS_OK upon success.
 *
 */
/*===========================================================================*/
int sem_post (sem_t *__sem);

/** \}
   */

#endif  /* _CMCF_SEM_H */

