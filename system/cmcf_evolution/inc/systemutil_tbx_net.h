#ifndef _SYSTEMUTIL_TBX_NET_H_
#define _SYSTEMUTIL_TBX_NET_H_

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/

#ifdef __cplusplus
extern  "C"
{
#endif

#ifndef AF_UNSPEC
#define AF_UNSPEC 0
#endif

/**
 *  @addtogroup SYSTEMUTIL_TBX_NET
 *
 *  This sub-library contains a collection of useful implementations
 *
 *  @{
 */

/******************************************************************************/
/*** I N T E R F A C E S ******************************************************/
/******************************************************************************/

/**
 * @brief
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_NET_Init(void);

/**
 * @brief
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_NET_Term(void);

/**
 * @brief
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_NET_GetAddrInfo(const uint8_t *addrStr, int family,
                                             struct sockaddr_storage *addresses,
                                             uint32_t nbAddr, uint32_t *nbAddrReturned);

/**
 * @}
 */

#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_TBX_NET_H_ */

