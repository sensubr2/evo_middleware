
#define SPM_NETWORK_EVENT_UNDEF                     (0U)
#define SPM_NETWORK_EVENT_START                     (1U)
#define SPM_NETWORK_EVENT_TERM                      (2U)
#define SPM_NETWORK_EVENT_NCM_CONFIG_OPEN           (3U)
#define SPM_NETWORK_EVENT_NCM_CONFIG_OPEN_FAILED    (4U)
#define SPM_NETWORK_EVENT_NCM_CONFIG_AVAILABLE      (5U)
#define SPM_NETWORK_EVENT_SAVED_TO_PREFS            (6U)
#define SPM_NETWORK_EVENT_ERROR_TO_CLIENT           (7U)
#define SPM_NETWORK_EVENT_SET_BRIDGE_CONFIG         (8U)
#define SPM_NETWORK_EVENT_SET_MAIN_CONFIG           (9U)
#define SPM_NETWORK_EVENT_SET_ETH_CONFIG            (10U)
#define SPM_NETWORK_EVENT_SET_MOCA_CONFIG           (11U)
#define SPM_NETWORK_EVENT_SET_WIFI_CONFIG           (12U)
#define SPM_NETWORK_EVENT_SET_WIFI_GW_CONFIG        (13U)
#define SPM_NETWORK_EVENT_NCM_CONFIG_APPLY          (14U)
#define SPM_NETWORK_EVENT_SET_WIFI_CREDENTIALS      (15U)
#define SPM_NETWORK_EVENT_ADD_IPV4_CONFIG           (16U)
#define SPM_NETWORK_EVENT_ADD_IPV6_CONFIG           (17U)
#define SPM_NETWORK_EVENT_NCM_CONFIG_APPLIED_OK     (18U)
#define SPM_NETWORK_EVENT_NCM_CONFIG_APPLIED_FAILED (19U)
#define SPM_NETWORK_EVENT_NCM_CONFIG_CLOSE          (20U)
#define SPM_NETWORK_EVENT_GET_TRANSPORT_STATUS      (21U)
#define SPM_NETWORK_EVENT_DONE_PHYSICAL_STATUS      (22U)
#define SPM_NETWORK_EVENT_GET_NEXT_TEST             (23U)
#define SPM_NETWORK_EVENT_REVERT_BRIDGE_CONFIG      (24U)
#define SPM_NETWORK_EVENT_NCM_GLOBAL_NET_SET_V4     (25U)
#define SPM_NETWORK_EVENT_NCM_GLOBAL_NET_SET_V6     (26U)
#define SPM_NETWORK_EVENT_NCM_GLOBAL_NET_SET_V4V6   (27U)
#define SPM_NETWORK_EVENT_TEST_START_CABLE_IP       (28U)
#define SPM_NETWORK_EVENT_TEST_START_IP             (29U)
#define SPM_NETWORK_EVENT_TEST_START_IPC            (30U)
#define SPM_NETWORK_EVENT_TESTS_FINISHED            (31U)
#define SPM_NETWORK_EVENT_TEST_MAIN_CONFIG          (32U)
#define SPM_NETWORK_EVENT_INIT_MONITOR_EVENTS       (33U)
#define SPM_NETWORK_EVENT_SEND_TEST_RESULT          (34U)
#define SPM_NETWORK_EVENT_TEST_START_IP_CONF        (35U)
#define SPM_NETWORK_EVENT_TEST_START_CABLEMODEM     (36U)
#define SPM_NETWORK_EVENT_TEST_START_WAN            (37U)
#define SPM_NETWORK_EVENT_TEST_START_CABLE          (38U)
#define SPM_NETWORK_EVENT_TEST_START_DNS            (39U)
#define SPM_NETWORK_EVENT_TEST_START_PROXY          (40U)
#define SPM_NETWORK_EVENT_TEST_START_HTTP           (41U)
#define SPM_NETWORK_EVENT_NCM_GLOBAL_NET_UNSET_V4   (42U)
#define SPM_NETWORK_EVENT_NCM_GLOBAL_NET_UNSET_V6   (43U)
#define SPM_NETWORK_EVENT_NCM_MOCA_NODE_JOINED      (44U)
#define SPM_NETWORK_EVENT_NCM_MOCA_NODE_DROPPED     (45U)
#define SPM_NETWORK_EVENT_START_TEST                (46U)
#define SPM_NETWORK_EVENT_WIFI_WPS_REGISTRATION_FAILED      (47U)
#define SPM_NETWORK_EVENT_WIFI_WPS_REGISTRATION_SUCCESSFUL  (48U)
#define SPM_NETWORK_EVENT_WIFI_WPS_REGISTRATION_ALARM_EXPIRED (49U)
#define SPM_NETWORK_EVENT_SET_WIFI_JOIN             (50U)
#define SPM_NETWORK_EVENT_DISABLE_INTERFACE         (51U)
#define SPM_NETWORK_EVENT_SET_GATEWAY_MOCA_CONFIG   (52U)
#define SPM_NETWORK_EVENT_SET_IPC_MOCA_CONFIG       (53U)
#define SPM_NETWORK_EVENT_DEL_MOCA_CONFIG           (54U)
#define SPM_NETWORK_EVENT_DEL_WIFI_CONFIG           (55U)
#define SPM_NETWORK_EVENT_DEL_ETH_CONFIG            (56U)
#define SPM_NETWORK_EVENT_IPC_ADD_CONFIG            (57U)
#define SPM_NETWORK_EVENT_IP_ADDRESS_ACQUIRE_FAILED (58U)
#define SPM_NETWORK_EVENT_START_WPS_CONFIG          (59U)
#define SPM_NETWORK_EVENT_MOCA_CONNECTION_ALARM_TIMEOUT     (60U)
#define SPM_NETWORK_EVENT_MPS_CONNECTION_ALARM_TIMEOUT      (61U)
#define SPM_NETWORK_EVENT_SET_WIFI_CANCEL_JOIN      (62U)
#define SPM_NETWORK_EVENT_NCM_WIFI_ENABLED          (63U)
#define SPM_NETWORK_EVENT_NCM_WIFI_DISABLED         (64U)
#define SPM_NETWORK_EVENT_SWITCH_TO_WIFI            (65U)
#define SPM_NETWORK_EVENT_SWITCH_TO_WIRED           (66U)
#define SPM_NETWORK_EVENT_CONFIG_DELETED            (67U)
#define SPM_NETWORK_EVENT_ETH_INTERFACE_ADDED       (68U)
#define SPM_NETWORK_EVENT_WIFI_INTERFACE_ADDED      (69U)
#define SPM_NETWORK_EVENT_MOCA_SUSPEND_STANDBY_STATE (70U)
#define SPM_NETWORK_EVENT_LAST                      (71U)




#define SPM_API_STATUS_OK 0
#define SPM_API_STATUS_ERROR 1
#define SPM_API_STATUS_INVALID_PARAM 2

#define SPM_NETWORK_EVENT_UNDEF                     (0U)

#define SPM_API_NETWORK_MAX_DNS_SERVERS     (3U) /* Max no of DNS servers supported by SPM */


#define SPM_NETWORK_NOT_VALID_IP_ADDRESS    0x0U
#define SPM_NETWORK_NOT_VALID_NETWORK_MASK  0x0U
#define SPM_API_NETWORK_MAX_DNS_SERVERS     (3U) /* Max no of DNS servers supported by SPM */
#define SPM_API_NETWORK_MAC_SIZE            (6U) /* Size of a MAC address */

#define SPM_API_NETWORK_MAX_DNS_SERVERS     (3U) /* Max no of DNS servers supported by SPM */


#define IF_NAMESIZE 16

typedef uint32_t SPM_HSM_EVENT_IDX;
typedef uint16_t sa_family_t;


typedef enum
{
    SPM_API_NETWORK_CONNECTIVITY_TYPE_UNDEF,

    SPM_API_NETWORK_CONNECTIVITY_TYPE_ETHERNET,
    SPM_API_NETWORK_CONNECTIVITY_TYPE_MOCA,
    SPM_API_NETWORK_CONNECTIVITY_TYPE_WIFI,
    SPM_API_NETWORK_CONNECTIVITY_TYPE_DEFAULT,    /* Use the latest stored connection type (Ethernet, MoCA, WiFi) */

    SPM_API_NETWORK_CONNECTIVITY_TYPE_LAST_VALUE,

} SPM_API_Network_ConnectivityType;


typedef enum {
    SPM_API_NETWORK_CONFIGV4_UNDEF,
    SPM_API_NETWORK_CONFIGV4_STATIC,
    SPM_API_NETWORK_CONFIGV4_DHCP,
    SPM_API_NETWORK_CONFIGV4_LAST_VALUE
} SPM_API_Network_ConfigV4;

typedef struct {
    bool    isEnabled;
    SPM_API_Network_ConfigV4    option;
    /* Network byte order as produced by inet_pton */
    struct  in_addr ip_address;  /* DHCP=true then ip_address ignored in Set function and returned in Get function */
    uint32_t  prefix_len;
    struct  in_addr gateway;
}  SPM_API_Network_V4;

typedef enum {
    SPM_API_NETWORK_CONFIGV6_UNDEF,
    SPM_API_NETWORK_CONFIGV6_STATELESS,
    SPM_API_NETWORK_CONFIGV6_STATIC,
    SPM_API_NETWORK_CONFIGV6_STATIC_PREFIX,
    SPM_API_NETWORK_CONFIGV6_STATEFUL,
    SPM_API_NETWORK_CONFIGV6_LAST_VALUE
} SPM_API_Network_ConfigV6;

typedef struct {
    bool    isEnabled; /* set to false to disable configuration of this interface */
    SPM_API_Network_ConfigV6 option;
    /* Network byte order as produced by inet_pton */
    struct in6_addr  ip_address;    /* Considering the option value:
                                    * SPM_API_NETWORK_CONFIG_STATIC ip_address valid for Set function (SPM_API_Network_SetNetworkMainConnConfV46)
                                    * and same value returned via Get function
                                    * SPM_API_NETWORK_CONFIG_STATIC_PREFIX ip_address the host part will be ignored
                                    * in the Set function but returned in the
                                    * get function.
                                    * SPM_API_NETWORK_CONFIGV6_STATELESS ip_address ignored in Set function but value returned in
                                    * Get function
                                    */
    uint32_t  prefix_len;           /* for SPM_API_NETWORK_CONFIG_STATIC_PREFIX */
    struct in6_addr  gateway;
} SPM_API_Network_V6;


typedef struct {
//    SPM_API_Network_V6 v6; /* Current V6 configuration */
    SPM_API_Network_V4 v4; /* Current V4 configuration */
    struct sockaddr_storage dns_servers[SPM_API_NETWORK_MAX_DNS_SERVERS];     /* V4/V6 DNS servers in the order primary,secondary,ternery  */
} SPM_NETWORK_CONF_V46;


static SYSTEM_STATUS SPM_AddConfV4(SPM_API_Network_ConnectivityType type, const SPM_API_Network_V4 *conf_ptr);
void SPM_SocketStorageV4(struct sockaddr_storage *ncm_if_address, struct in_addr ip_address);
bool SPM_didFailButAllowStatusExist(SYSTEM_STATUS ncm_status);
static SYSTEM_STATUS SPM_Network_SetDns(void);
struct sockaddr_storage *SPM_Network_GetDNSConf(void);
SYSTEM_STATUS SPM_IsValidSocketStorage(struct sockaddr_storage ip_sockaddr_storage);
SYSTEM_STATUS SPM_V4V6SocketStorage(struct sockaddr_storage ip_sockaddr_storage, sa_family_t* family,
                                  struct in_addr *ip_address_v4, struct in6_addr *ip_address_v6);
bool isAllZeros(const void *p,uint32_t size);
void SPM_COMMON_V6SocketStorage(struct in6_addr *ip_in6_addr, const struct sockaddr_storage* ip_sockaddr_storage);
void SPM_COMMON_V4SocketStorage(struct in_addr *ip_in_addr, const struct sockaddr_storage* ip_sockaddr_storage);

static void GetV4Config(SPM_API_Network_V4 *nw_v4_config);


