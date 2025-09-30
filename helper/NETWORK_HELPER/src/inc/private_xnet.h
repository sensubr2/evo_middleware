#ifndef __private_xnet_h__
#define __private_xnet_h__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/types.h>

#define STBS_HW_ADDR_TYPE_ETHERNET        (0x0001U)  /*!< @brief Type of MAC address (Ethernet Hardware address) */

/*! @} */

/*!
 * @addtogroup  NETWORK_INTERFACE_ADDRESS_STATE
 * @brief
 *  Enumeration defining the different state of the IP address describe in
 *  @e struct @e XNetIpAddress.
 * @sa
 *  XNetIpAddress
 * @{
 */
#define STBS_IP_ADDRESS_STATE_NORMAL        (0U) /*!< @brief The address is normal. */


#define STBS_INTERFACE_FLAG_UP                       (0x0001U) /*!< @brief Administrative status: UP is present means that system administrator want the interface to be active. */
#define STBS_INTERFACE_FLAG_BROADCAST                (0x0002U) /*!< @brief Interface supports broadcast traffic. */
#define STBS_INTERFACE_FLAG_DEBUG                    (0x0004U) /*!< @brief Internal debugging flag. */
#define STBS_INTERFACE_FLAG_LOOPBACK                 (0x0008U) /*!< @brief Loopback interface. */
#define STBS_INTERFACE_FLAG_POINTOPOINT              (0x0010U) /*!< @brief Point-to-point link. */
#define STBS_INTERFACE_FLAG_RUNNING                  (0x0040U) /*!< @brief Operating status: resources have been allocated. */
#define STBS_INTERFACE_FLAG_NOARP                    (0x0080U) /*!< @brief ARP/NDP protocols are disable. */
#define STBS_INTERFACE_FLAG_PROMISC                  (0x0100U) /*!< @brief Promiscuous mode is enable. */
#define STBS_INTERFACE_FLAG_ALLMULTI                 (0x0200U) /*!< @brief All multicast packets are received (no filter). */
#define STBS_INTERFACE_FLAG_MULTICAST                (0x8000U) /*!< @brief Interface supports multicast traffic. */


/* The following flags are from xnet.h and are directly a copy of the interface flags */
#define STBS_IP_ADDRESS_FLAG_STATE          (0x0001U) /*!< @brief The field @e state has been filled. */
#define STBS_IP_ADDRESS_FLAG_DESTINATION    (0x0002U) /*!< @brief The field @e destination has been filled. */
#define STBS_IP_ADDRESS_FLAG_BROADCAST      (0x0004U) /*!< @brief The field @e broadcast has been filled. */
#define STBS_IP_ADDRESS_FLAG_LIFETIMES      (0x0008U) /*!< @brief The structure @e lifetimes has been filled. */


typedef struct
{
    unsigned int        addressType;
    union
    {
        unsigned char    ethernet[6];
    } address;
} StbsHWAddress;

typedef struct
{
    struct
    {
        unsigned int    bytes; /*!< @brief Number of bytes transmitted. */
        unsigned int    packetsSent; /*!< @brief Number of packets sent. */
        unsigned int    packetErrors; /*!< @brief Number of erroneous transmissions. */
        unsigned int    packetsDropped; /*!< @brief Number of packets droped due to the transmission queue being full. */
        unsigned int    collisions; /*!< @brief Number of collisions on transmission. */
    } tx;
    struct
    {
        unsigned int    bytes; /*!< @brief Number of bytes received. */
        unsigned int    packetsReceived; /*!< @brief Number of packets received. */
        unsigned int    packetErrors; /*!< @brief Number of erroneous receptions. */
        unsigned int    packetsDropped; /*!< @brief Number of packets dropped due to the receive queue being full. */
        unsigned int    multicast; /*!< @brief Number of multicast packets received. */
    } rx;
} StbsIfStatistics;


extern int stbs_if_get_hw_address(int ifaceIndex,StbsHWAddress *const hwAddress);

extern int stbs_if_get_addresses(int ifaceIndex,void *const vifIpAddresses,const unsigned int numAddresses,unsigned int *const numAddressesReturned,const unsigned int ifFilter);

extern int stbs_if_add_address(int ifaceIndex,const void *const vifIpAddress);

extern int  stbs_if_del_address (int ifaceIndex,const void *const vifIpAddress);

extern int  stbs_if_get_MTU (int ifaceIndex,unsigned int *const  mtu);

extern int  stbs_if_set_MTU (int ifaceIndex,const unsigned int mtu);

/* Get the flags for a given interface. */ 
extern int  stbs_if_get_flags (int ifaceIndex,unsigned int *const flags);

extern int  stbs_if_get_statistics (int ifaceIndex,StbsIfStatistics *const stats);

#endif
