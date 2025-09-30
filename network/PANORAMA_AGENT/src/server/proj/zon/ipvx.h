/*
 *     Copyright (c) NDS Limited 2005-2011
 *
 *     P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *     The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *     NDS Limited and may not be used except in accordance with the terms
 *     of the licence that you have entered into with NDS Limited.
 *     Use of this material without an express licence from NDS Limited
 *     shall be an infringement of copyright and any other intellectual
 *     property rights that may be incorporated with this material.
 */

#ifndef _IPVX_H_
#define _IPVX_H_


#include <netinet/in.h>

/**
 * @defgroup IPVX IPVX
 * @{
 *
 * @brief IPv4/IPv6 abstraction toolbox
 *
 * This module provides tools for handling IPv4 and IPv6 addresses transparently. It defines types
 * to represent IP addresses themselves (ipvx_addr_t) and socket addresses (ipvx_sockaddr_t), as
 * well as wrappers for functions that manipulate them (aton, ntoa, connect, bind, sendto, recvfrom,
 * etc.), and macros for IP-related values.
 */

/**
 * @addtogroup IPVX_ADDRESS Address manipulation
 * @{
 *
 * @brief IP address type and address manipulation functions
 *
 * This section provides an abstraction layer for IPv4/IPv6 addresses. Where the libC provides
 * @c struct @c in_addr and @c in6_addr types, we define a single structure that contains address
 * bytes in the libC format, and the address family to determine the IP version. The @c AF_INET and
 * @c AF_INET6 macros (defined in linux/socket.h) are used for the address family.
 *
 * Along with the IP address type, several functions allow easy manipulation :
 * - initialization (ipvx_addr_init, ipvx_addr_init_any, ipvx_addr_init_loopback) :
 * - address <-> string conversion (ipvx_addr_aton and ipvx_addr_ntoa),
 * - comparison (ipvx_addr_cmp)
 * - transformation (ipvx_addr_get_pfxlen, ipvx_addr_apply_mask)
 * - type detection (ipvx_addr_is_any, ipvx_addr_is_loopback, ipvx_addr_is_multicast, etc.)
 *
 * Whenever possible, these functions try to be IP version-agnostic. In most cases, an application
 * can manipulate an IP address and perform IP operations without being aware of the IP version.
 */

#define IPVX_V4_ALEN   4  /**< @brief Length of an IPv4 address, in bytes */
#define IPVX_V6_ALEN  16  /**< @brief Length of an IPv6 address, in bytes */


/**
 * @brief This structure represents an IPv4 or IPv6 address.
 *
 * The 2-byte @c _reserved field may be used later for IPv6-specific address information. Until
 * then, it is used to force 4-byte alignment of the structure fields.
 */
typedef struct
{
    sa_family_t family;     /**< @brief IP address family (@c AF_INET or @c AF_INET6) */
    short _reserved;        /**< @brief padding for alignment */
    union
    {
        struct in_addr  v4;
        struct in6_addr v6;
    } addr;                 /**< @brief IPv4 or IPv6 address bytes */
} ipvx_addr_t;


/**
 * @brief Initialize an IP address with family and address bytes
 *
 * @param[out]  ip      The structure to initialize
 * @param[in]   family  The IP address family (@c AF_INET or @c AF_INET6)
 * @param[in]   addr    Pointer to the address data. Size of pointed data must match given family.
 *
 * @retval 0            Successfully initialized address.
 * @retval -EAFNOSUPPORT  The given address family is not supported.
 *
 * Example:
 * @code
 * ipvx_addr_t ip_addr;
 * #if USING_INADDR
 * struct in_addr ipv4_addr = { 0x01020304 };
 * ipvx_addr_init(&ip_addr, AF_INET, &ipv4_addr);
 * #elif USING_BYTEARRAY
 * unsigned char ipv6_addr[] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
 *                               0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
 * ipvx_addr_init(&ip_addr, AF_INET6, ipv6_addr);
 * #endif
 * @endcode
 */
int ipvx_addr_init(ipvx_addr_t *ip, sa_family_t family, const void *addr);

/**
 * @brief Get the length of the address data depending on the family, in bytes
 *
 * @param[in]   family  The address family (@c AF_INET or @c AF_INET6)
 *
 * @retval IPVX_V4_ALEN   If @p family is @c AF_INET
 * @retval IPVX_V6_ALEN   If @p family is @c AF_INET6
 * @retval -EAFNOSUPPORT  @p family is not a supported address family.
 *
 * Example:
 * @code
 * ipvx_addr_t ip;
 * ipvx_addr_aton("1.2.3.4", &ip);
 * out("family %d -> length %d", ip.family, ipvx_addr_len(ip.family));
 * @endcode
 */
int ipvx_addr_len(sa_family_t family);

/**
 * @brief Get a string representation of the IP address family
 *
 * @param[in]   family  The address family (@c AF_INET or @c AF_INET6)
 *
 * @retval "IPv4"   If @p family is @c AF_INET
 * @retval "IPv6"   If @p family is @c AF_INET6
 * @retval "IPv?"   If @p family is not a supported address family.
 *
 * Example:
 * @code
 * ipvx_addr_t ip;
 * ipvx_addr_aton("1.2.3.4", &ip);
 * out("family %s", ipvx_family_name(ip.family));
 * @endcode
 */
char *ipvx_family_name(sa_family_t family);

/**
 * @brief Converts the IP address from standard string representation into numerical data
 *
 * The function automagically detects the address family from the string format
 *
 * NOTE: the name of the function is inspired by the well-known, though deprecated, libC function
 * @c inet_aton ; but don't let this name fool you : internally, the conversion is done using
 * @c inet_pton, which is safer.
 *
 * @param[in]   str  IPv4 address in "numbers-and-dots" notation, or IPv6 address in "numbers-and-
 *                   colons" notation
 * @param[out]  ip   Address structure containing numerical data
 *
 * @retval 0         Successfully converted address
 * @retval -EINVAL   Invalid address format for all supported address families
 *
 * Example:
 * @code
 * ipvx_addr_t ip_addr;
 * ipvx_addr_aton("1.2.3.4", &ip_addr);
 * @endcode
 */
int ipvx_addr_aton(const char *str, ipvx_addr_t *ip);

/**
 * @brief Converts the given address into its standard string representation
 *
 * The string format depends on the address family. This function is "thread-safe", since it uses a
 * buffer passed by the user to store the result string. There is no version of this function that
 * uses an internal static buffer.
 *
 * NOTE: the name of the function is inspired by the well-known, though deprecated, libC function
 * @c inet_ntoa ; but don't let this name fool you : internally, the conversion is done using
 * @c inet_ntop, which is safer.
 *
 * @param[in]   ip   Address containing numerical data
 * @param[out]  str  Buffer to store the converted address. It is the CALLER's responsibility to
 *                   pass a buffer big enough to store the result string, depending on the address
 *                   family. Macros @c *_ADDRSTRLEN below can be handy for this purpose.
 *
 * @retval str       Conversion successful
 * @retval NULL      Unsupported address family contained in ip
 *
 * Example:
 * @code
 * #if I_AM_SURE_I_HAVE_AN_IPV4_ADDRESS
 * char buf[IPVX_V4_ADDRSTRLEN]; // that's enough then
 * #else // I have an IPv6 address, or I just don't know
 * ipvx_addrstr_t buf; // big enough for all known families
 * #endif
 * out("my_addr: %s", ipvx_addr_ntoa(my_addr, buf));
 * @endcode
 */
const char *ipvx_addr_ntoa(const ipvx_addr_t *ip, char *str);

/**
 * @brief Compares the given IP addresses
 *
 * @param[in]   ip1  First address in comparison
 * @param[in]   ip2  Second address in comparison
 *
 * @retval -1        @c ip1 is less than @c ip2
 * @retval  0        Addresses are equal
 * @retval  1        @c ip1 is greater than @c ip2
 * @retval -EAFNOSUPPORT  Unsupported family for one or both addresses
 *
 * Example:
 * @code
 * ipvx_addr_t my_addr1, my_addr2; // ... initialize them
 * switch (ipvx_addr_cmp(&my_addr1, &my_addr2)) {
 *   case -1 : out("addr1 is less than addr2"); break;
 *   case  0 : out("addr1 is equal to addr2"); break;
 *   case  1 : out("addr1 is greater than addr2"); break;
 *   default : out("Unsupported address family"); break;
 * }
 * @endcode
 */
int ipvx_addr_cmp(const ipvx_addr_t *ip1, const ipvx_addr_t *ip2);

/**
 * @brief Applies the given mask to the network address
 *
 * If the network address given in @p nwaddr has some of its host bits set, this function is useful
 * to reset them to 0, thereby having a valid network address whose only set bits are in the
 * network part ; if this is already the case, @p nwaddr is not modified by this function.
 *
 * @param[in,out] nwaddr  Network address on which to apply the netmask
 * @param[in]     nmask   The network mask to apply
 *
 * @retval  0             Successfully applied netmask
 * @retval -EINVAL        @p nwaddr and @p nmask do not belong to the same address family
 * @retval -EAFNOSUPPORT  Unsupported address family in either address
 *
 * Example:
 * @code
 * ipvx_addr_t naddr, nmask;
 * ipvx_addrstr_t buf;
 * ipvx_addr_aton("1.2.3.4", &naddr);
 * ipvx_addr_aton("255.255.255.0", &nmask);
 * ipvx_addr_apply_mask(&naddr, &nmask);
 * out("%s", ipvx_addr_ntoa(&naddr, buf)); // => "1.2.3.0"
 * @endcode
 */
int ipvx_addr_apply_mask(ipvx_addr_t *nwaddr, const ipvx_addr_t *nmask);

/**
 * @brief Indicates whether the given address is the "any" address for its family
 * (IPv4: "0.0.0.0", IPv6: "::")
 *
 * @param[in]   ip  The address to test
 *
 * @retval  (>0)    This is an "any" address
 * @retval  0       This is NOT an "any" address
 * @retval -EAFNOSUPPORT  Unsupported family, cannot test
 */
int ipvx_addr_is_any(const ipvx_addr_t *ip);

/**
 * @brief Indicates whether the given address is the loopback address for its family
 * (IPv4: "127.0.0.1", IPv6: "::1")
 *
 * @param[in]   ip  The address to test
 *
 * @retval  (>0)    This is the loopback address
 * @retval  0       This is NOT the loopback address
 * @retval -EAFNOSUPPORT  Unsupported family, cannot test
 */
int ipvx_addr_is_loopback(const ipvx_addr_t *ip);

/**
 * @brief Indicates whether the given address is the broadcast address for its family
 * (IPv4: "255.255.255.255", IPv6: "ff02::1")
 *
 * NOTE: in IPv6, there are no broadcast addresses. Where something like a broadcast is needed,
 * multicasts are used instead. Link-scope all-hosts multicast address ff02::1 corresponds to the
 * IPv4 subnet-local broadcast address 255.255.255.255.
 *
 * @param[in]   ip  The address to test
 *
 * @retval  (>0)    This is the broadcast address
 * @retval  0       This is NOT the broadcast address
 * @retval -EAFNOSUPPORT  Unsupported family, cannot test
 */
int ipvx_addr_is_broadcast(const ipvx_addr_t *ip);

/**
 * @brief Indicates whether the given address is in the multicast range for its family
 * (IPv4: "224.0.0.0/4", IPv6: "ff00::/8")
 *
 * @param[in]   ip  The address to test
 *
 * @retval  (>0)    This is a multicast address
 * @retval  0       This is NOT a multicast address
 * @retval -EAFNOSUPPORT  Unsupported family, cannot test
 */
int ipvx_addr_is_multicast(const ipvx_addr_t *ip);

/**
 * @brief Indicates whether the given address is in the link-local range for its family
 * (IPv4: "169.254.0.0/16", IPv6: "fe80::/64")
 *
 * @param[in]   ip  The address to test
 *
 * @retval  (>0)    This is a multicast address
 * @retval  0       This is NOT a multicast address
 * @retval -EAFNOSUPPORT  Unsupported family, cannot test
 */
int ipvx_addr_is_link_local(const ipvx_addr_t *ip);

/**
 * @brief Initialize an "any" address for the given family (IPv4: "0.0.0.0", IPv6: "::")
 *
 * @param[in]   ip      The address to initialize
 * @param[in]   family  The desired address family (@c AF_INET, @c AF_INET6)
 *
 * @retval 0            Successfully initialized address
 * @retval -EAFNOSUPPORT  The given address family is not supported
 *
 * Example:
 * @code
 * ipvx_addr_t ip_addr;
 * ipvx_addr_init_any(&ip_addr, AF_INET);
 * @endcode
 */
int ipvx_addr_init_any(ipvx_addr_t *ip, sa_family_t family);

/**
 * @brief Initialize a loopback address for the given family (IPv4: "127.0.0.1", IPv6: "::1")
 *
 * @param[in]   ip      The address to initialize
 * @param[in]   family  The desired address family (@c AF_INET, @c AF_INET6)
 *
 * @retval 0            Successfully initialized address
 * @retval -EAFNOSUPPORT  The given address family is not supported
 *
 * Example:
 * @code
 * ipvx_addr_t ip_addr;
 * ipvx_addr_init_loopback(&ip_addr, AF_INET);
 * @endcode
 */
int ipvx_addr_init_loopback(ipvx_addr_t *ip, sa_family_t family);

/**
 * @brief Initialize a broadcast address from base address and netmask
 *
 * @param[out]  bcast   The broadcast address to initialize
 * @param[in]   ip      The base network address
 * @param[in]   nmask   The network mask to apply
 *
 * @retval 0              Successfully initialized broadcast address
 * @retval -EAFNOSUPPORT  The address family in @p ip or @p nmask is not supported
 * @retval -EINVAL        The address families in @p ip and @p nmask are different
 *
 * Example:
 * @code
 * ipvx_addr_t ip, nmask, bcast;
 * ipvx_addrstr_t buf;
 * ipvx_addr_aton("192.168.1.0", &ip);
 * ipvx_addr_aton("255.255.255.0", &nmask);
 * ipvx_addr_init_broadcast(&bcast, &ip, &nmask);
 * out("%s", ipvx_addr_ntoa(&bcast, buf)); // => "192.168.1.255"
 * @endcode
 */
int ipvx_addr_init_broadcast(ipvx_addr_t *bcast, const ipvx_addr_t *ip, const ipvx_addr_t *nmask);

/**
 * @brief Converts a prefix length into an IP address used as netmask
 *
 * The "prefix length" is the number of bits used as network part of the address
 *
 * @param[in]   ip      The address used as network mask
 * @param[in]   family  Address family to initialize the address
 * @param[in]   pfxlen  Prefix length to convert, in bits
 *
 * @retval  0   Address successfully initialized to represent the prefix length
 * @retval -EAFNOSUPPORT  Unsupported address family in @c family
 * @retval -EINVAL        Invalid prefix length (either negative, or greater than the address
 *                        family's maximum length, in bits)
 *
 * Example:
 * @code
 * ipvx_addr_t ip;
 * ipvx_addr_init_from_pfxlen(24, &ip, AF_INET); // IPv4: 255.255.255.0
 * @endcode
 */
int ipvx_addr_init_from_pfxlen(ipvx_addr_t *ip, sa_family_t family, int pfxlen);

/**
 * @brief Converts an IP address used as netmask into a prefix length
 *
 * The "prefix length" is the number of bits used as network part of the address
 *
 * @param[in]   ip  The address used as network mask
 *
 * @retval  (>0)    Successful conversion, returns the prefix length
 * @retval -EAFNOSUPPORT  Unsupported address family in @c ip
 *
 * Example:
 * @code
 * int pfxlen;
 * struct in_addr ipv4_mask = { 0xffffff00 }; // 255.255.255.0
 * ipvx_addr_t mask;
 * ipvx_addr_init(&mask, AF_INET, &ipv4_mask);
 * pfxlen = ipvx_addr_get_pfxlen(&mask); // 24
 * @endcode
 */
int ipvx_addr_get_pfxlen(const ipvx_addr_t *ip);

/**
 * @brief Indicates whether a prefix length value is valid for the given address family
 *
 * The "prefix length" is the number of bits used as network part of the address. Therefore, it
 * must be a positive value, less than or equal to the length of the address, in bits. For IPv4,
 * addresses are 4 bytes long, so the prefix length must be in the range [0..32] ; for IPv6, the
 * range is [0..128].
 *
 * @param[in]   pfxlen  Prefix length to check, in bits
 * @param[in]   family  Address family for this prefix length (@c AF_INET or @c AF_INET6)
 *
 * @retval  1   Prefix length is valid
 * @retval  0   Prefix length is invalid (negative or too big)
 * @retval -EAFNOSUPPORT  Unsupported address family in @c family
 *
 * Example:
 * @code
 * if (ipvx_pfxlen_is_valid(24, AF_INET) <= 0)
 *   // invalid pfxlen or family
 * @endcode
 */
int ipvx_pfxlen_is_valid(int pfxlen, sa_family_t family);


/**
 * @brief Max length of any IP address string
 *
 * @note Use @c INET_ADDRSTRLEN and @c INET6_ADDRSTRLEN for max length of IPv4 and IPv6 strings,
 * respectively (see netinet/in.h).
 */
#define IPVX_ADDRSTRLEN  INET6_ADDRSTRLEN

/**
 * @brief A buffer big enough to hold the string representation of IPv4/IPv6 addresses
 */
typedef char ipvx_addrstr_t[IPVX_ADDRSTRLEN+1];

/** @} */ /* IPVX_ADDRESS */


/**
 * @addtogroup IPVX_SOCKADDR Socket address manipulation
 * @{
 *
 * @brief Socket addresses and network operations
 *
 * Socket addresses are used for network operations, such as connecting to a remote host and
 * exchanging information with it. They contain the IP address of the host, the communication port,
 * and some additional information in the case of IPv6. The @c ipvx_sockaddr_t type provides a
 * version-independent replacement for the libC @c sockaddr_in and @c sockaddr_in6 types, but
 * remains "castable" in any of the standard @c sockaddr (@c sockaddr_in/in6/storage) types if
 * needed.
 */

/**
 * @brief This structure represents an IPv4 or IPv6 socket address.
 */
typedef struct
{
    sa_family_t family;             /**< @brief IP address family (@c AF_INET or @c AF_INET6) */
    in_port_t port;                 /**< @brief Communication port for TCP/UDP */
    union
    {
        struct
        {
            struct in_addr addr;
        } v4;
        struct
        {
            unsigned int flowinfo;
            struct in6_addr addr;
            unsigned int scope_id;
        } v6;
    } skaddr;                       /**< @brief IP version-specific data (address, IPv6 info) */
} ipvx_sockaddr_t;

/**
 * @brief Initialize a socket address with the IP address and communication port
 *
 * @param[out]  sa      The socket address to initialize
 * @param[in]   ip      The IP address data
 * @param[in]   port    The communication port, in host byte order, will be converted to network
 *                      byte order before setting the socket address port field
 *
 * @retval 0            Successfully initialized socket address
 * @retval -EAFNOSUPPORT  The address family in @c ip is not supported
 *
 * Example:
 * @code
 * ipvx_addr_t ip_addr;
 * ipvx_sockaddr_t saddr;
 * ipvx_addr_aton("1.2.3.4", &ip_addr);
 * ipvx_sockaddr_init(&saddr, &ip_addr, 53);
 * @endcode
 */
int ipvx_sockaddr_init(ipvx_sockaddr_t *sa, const ipvx_addr_t *ip, in_port_t port);

#if 0 /* Don't use for now */
int ipvx_sockaddr_set_flowinfo(ipvx_sockaddr_t *sa, unsigned int label, unsigned int prio);
int ipvx_sockaddr_set_scopeid(ipvx_sockaddr_t *sa, unsigned int scope_id);
#endif

/**
 * @brief Retrieve the address from a socket address
 *
 * If the application needs to retrieve the IP address from within a socket address structure, this
 * function saves the pain of checking the address family, and copying the right address bytes to a
 * @c ipvx_addr_t structure.
 *
 * @param[in]   sa      The socket address that contains the address
 * @param[out]  ip      The IP address data
 *
 * @retval 0            Successfully initialized socket address
 * @retval -EAFNOSUPPORT  The address family in @c ip is not supported
 *
 * Example:
 * @code
 * ipvx_sockaddr_t sa_from;
 * ipvx_addr_t ip_from;
 * ipvx_addrstr_t str_from;
 * ipvx_recvfrom(sk, buf, len, flags, &sa_from);
 * ipvx_sockaddr_get_addr(&sa_from, &ip_from);
 * out("Received message from %s", ipvx_addr_ntoa(&ip_from, str_from));
 * @endcode
 */
int ipvx_sockaddr_get_addr(const ipvx_sockaddr_t *sa, ipvx_addr_t *ip);

/**
 * @brief Retrieve the port number from a socket address and convert it to host byte order
 *
 * The port number is stored in network byte order within a socket address structure (the conver-
 * sion is done automatically if created using ipvx_sockaddr_init). This functions returns the va-
 * lue in host byte order. The value is given as a 4-byte integer but the port is an @c in_port_t
 * value. No errors are returned.
 *
 * @param[out]  sa      The socket address that contains the port number
 *
 * @retval <port>       The port number in host byte order
 *
 * Example:
 * @code
 * ipvx_sockaddr_t sa;
 * ipvx_recvfrom(sk, buf, len, flags, &sa);
 * out("Port %hu (network byte order %hu)", ipvx_sockaddr_get_port(&sa), sa.port);
 * @endcode
 */
int ipvx_sockaddr_get_port(const ipvx_sockaddr_t *sa);

/**
 * @brief Returns the length of the structure for the address family of this sockaddr, in bytes
 *
 * This may be useful when using libC functions taking a @c struct @c sockaddr* as an argument, and
 * the length of the structure as another argument. A @c ipvx_sockaddr_t can be cast into a
 * @c struct @c sockaddr for the first argument, and @c ipvx_sockaddr_len can be used to determine
 * the second argument. This is done internally for some of the libC function wrappers below; it
 * may be used to extend this mechanism to other functions.
 *
 * @param[in]   sa      The socket address for which to extract the sockaddr length
 *
 * @retval  (>0)            The inner struct sockaddr length (@c sizeof(struct @c sockaddr_in) if
 *                          @c sa->family @c == @c AF_INET, @c sizeof(struct @c sockaddr_in6) if
 *                          @c sa->family @c == @c AF_INET6)
 * @retval -EAFNOSUPPORT    The address family in @c sa is not supported
 *
 * Example:
 * @code
 * int my_connect_wrapper(int sk, ipvx_sockaddr_t *sa)
 * {
 *   connect(sk, (struct sockaddr*)sa, ipvx_sockaddr_len(sa));
 * }
 * @endcode
 */
int ipvx_sockaddr_len(const ipvx_sockaddr_t *sa);

/**
 * @brief Connect to a remote host using the given address
 *
 * @param[in]   sk      The local socket to connect (must be a valid open file descriptor)
 * @param[in]   sa      The target host address and port
 *
 * Return values include errors reported by the internal call to @c connect() (see the connect(2)
 * manpage for more information).
 * @retval 0                Connection established successfully
 * @retval -EAFNOSUPPORT    The address family in @c sa is not supported, or doesn't match the
 *                          socket family
 * @retval -EADDRINUSE      Local address is already in use.
 * @retval -EALREADY        The socket is non-blocking and a previous connection attempt has not
 *                          yet been completed.
 * @retval -EINPROGRESS     The socket is non-blocking and the connection cannot be completed
 *                          immediately.
 * @retval -EISCONN         The socket is already connected.
 * @retval -EBADF           The file descriptor is not a valid index in the descriptor table.
 * @retval -ENOTSOCK        The file descriptor is not associated with a socket.
 * @retval -ECONNREFUSED    No one listening on the remote address.
 * @retval -ENETUNREACH     Network is unreachable.
 * @retval -ETIMEDOUT       Timeout while attempting connection.
 * @retval -EINTR           The system call was interrupted by a signal that was caught.
 * @retval -EFAULT          The socket structure address is outside the user's address space.
 *
 * Example:
 * @code
 * ipvx_addr_t ip;
 * ipvx_addrstr_t ipbuf;
 * ipvx_sockaddr_t sa;
 * int sk = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
 * ipvx_addr_init_loopback(&ip, AF_INET);
 * ipvx_sockaddr_init(&sa, &ip, 80);
 * out("Connecting to %s:%d...", ipvx_addr_ntoa(&ip, ipbuf), ipvx_sockaddr_get_port(&sa));
 * ipvx_connect(sk, &sa);
 * close(sk);
 * @endcode
 */
int ipvx_connect(int sk, const ipvx_sockaddr_t *sa);

/**
 * @brief Bind the socket @c sk to the local address @c sa
 *
 * @param[in]   sk      The local socket to bind (must be a valid open file descriptor)
 * @param[in]   sa      The local address to bind with
 *
 * Return values include errors reported by the internal call to @c bind() (see the bind(2) manpage
 * for more information).
 * @retval 0                Successfully bound to address.
 * @retval -EAFNOSUPPORT    The address family in @c sa is not supported.
 * @retval -EACCES          The address is protected, and the user is not the superuser.
 * @retval -EADDRINUSE      The given address is already in use.
 * @retval -EINVAL          The socket is already bound to an address.
 * @retval -EBADF           @c sk is not a valid descriptor.
 * @retval -ENOTSOCK        @c sk is a descriptor for a file, not a socket.
 *
 * Example:
 * @code
 * ipvx_addr_t ip_addr;
 * ipvx_sockaddr_t saddr;
 * int sk;
 * ipvx_addr_init_any(&ip_addr, AF_INET); // bind to any IP address
 * ipvx_sockaddr_init(&saddr, &ip_addr, 53); // DNS port
 * sk = socket(AF_INET, SOCK_DGRAM, 0);
 * ipvx_bind(sk, &saddr);
 * @endcode
 */
int ipvx_bind(int sk, const ipvx_sockaddr_t *sa);

/**
 * @brief Accept incoming connections through socket @c sk
 *
 * Used with connection-based socket types (@c SOCK_STREAM, @c SOCK_SEQPACKET). It extracts the
 * first connection request on the queue of pending connections, creates a new connected socket,
 * and returns a new file descriptor referring to that socket. The newly created socket is not in
 * the listening state. The original socket @c sk is unaffected by this call.
 *
 * @param[in]   sk          Server socket listening for incoming connections. Must have been
 *                          created with @c socket(), bound to a local address with
 *                          @c ipvx_bind(), and must be listening for connections after a
 *                          @c listen().
 * @param[out]  sa          Pointer to a @c ipvx_sockaddr_t structure that will be filled in with
 *                          the address of the peer socket, as known to the communications layer.
 *
 * Return values include errors reported by the internal call to @c accept() (see the accept(2)
 * manpage for more information).
 * @retval (>0)             Descriptor for the accepted socket
 * @retval -EWOULDBLOCK     @c sk is marked non-blocking and no connections present to be accepted.
 * @retval -EAGAIN          (same as @c -EWOULDBLOCK)
 * @retval -EINVAL          @c sk is not listening for connections.
 * @retval -EBADF           @c sk is not a valid descriptor.
 * @retval -ENOTSOCK        @c sk is a descriptor for a file, not a socket.
 * @retval -EOPNOTSUPP      @c sk is not of type SOCK_STREAM.
 * @retval -ECONNABORTED    A connection has been aborted.
 * @retval -EINTR           The system call was interrupted by a signal that was caught before a
 *                          valid connection arrived.
 * @retval -EMFILE          The per-process limit of open file descriptors has been reached.
 * @retval -ENFILE          The system limit on the total number of open files has been reached.
 * @retval -EFAULT          @c sa is not in a writable part of the user address space.
 * @retval -ENOMEM          Not enough free memory. This often means that the memory allocation is
 *                          limited by the socket buffer limits, not by the system memory.
 * @retval -ENOBUFS         (same as @c -ENOMEM)
 * @retval -EPROTO          Protocol error.
 * @retval -EPERM           Firewall rules forbid connection.
 *
 * Example:
 * @code
 * ipvx_addr_t ip;
 * ipvx_addrstr_t ipbuf;
 * ipvx_sockaddr_t sa, conn_sa;
 * int conn_sk, sk = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
 * ipvx_addr_init_any(&ip, AF_INET);
 * ipvx_sockaddr_init(&sa, &ip, 80);
 * ipvx_bind(sk, &sa);
 * listen(sk, 10);
 * out("Start accepting connections on %s:%d...",
 *   ipvx_addr_ntoa(&ip, ipbuf), ipvx_sockaddr_get_port(&sa));
 * conn_sk = ipvx_accept(sk, &conn_sa);
 * ipvx_sockaddr_get_addr(&conn_sa, &ip);
 * out("Incoming connection from %s:%d",
 *   ipvx_addr_ntoa(&ip, ipbuf), ipvx_sockaddr_get_port(&conn_sa));
 * close(conn_sk);
 * close(sk);
 * @endcode
 */
int ipvx_accept(int sk, ipvx_sockaddr_t *sa);

/**
 * @brief Retrieve the current address for the specified socket
 *
 * 'getsockname': in socket terminology, 'name' is equivalent to 'address'.
 *
 * @param[in]   sk          Socket for which to retrieve the associated address
 * @param[out]  sa          Socket address to be filled in with the retrieved data
 *
 * Return values include errors reported by the internal call to @c getsockname() (see the
 * getsockname(2) manpage for more information).
 * @retval 0                Successfully retrieved socket address.
 * @retval -EBADF           @c sk is not a valid descriptor.
 * @retval -ENOTSOCK        @c sk is a descriptor for a file, not a socket.
 * @retval -EFAULT          @c sa points outside the process valid address space.
 * @retval -ENOBUFS         Insufficient resources available in the system to perform operation.
 *
 * Example:
 * @code
 * @endcode
 */
int ipvx_getsockname(int sk, ipvx_sockaddr_t *sa);

/**
 * @brief Get address of the peer connected to the given socket
 *
 * @param[in]   sk          Local socket for which to retrieve the connected peer's address
 * @param[out]  sa          Socket address to be filled in with the retrieved data
 *
 * Return values include errors reported by the internal call to @c getpeername() (see the
 * getpeername(2) manpage for more information).
 * @retval 0                Successfully retrieved peer socket address
 * @retval -ENOTCONN        The socket @c sk is not connected.
 * @retval -EBADF           @c sk is not a valid descriptor.
 * @retval -ENOTSOCK        @c sk is a descriptor for a file, not a socket.
 * @retval -EFAULT          @c sa points outside the process valid address space.
 * @retval -ENOBUFS         Insufficient resources available in the system to perform operation.
 *
 * Example:
 * @code
 * @endcode
 */
int ipvx_getpeername(int sk, ipvx_sockaddr_t *sa);

/**
 * @brief Send a message to the specified recipient
 *
 * @param[in]   sk      The socket on which to write the message
 * @param[in]   buf     A pointer to the message data to be written
 * @param[in]   len     Length of the data, in bytes
 * @param[in]   flags   Bitwise OR of zero or more of the @c MSG_CONFIRM, @c MSG_DONTROUTE,
 *                      @c MSG_DONTWAIT, @c MSG_EOR, @c MSG_MORE, @c MSG_NOSIGNAL, @c MSG_OOB flags
 *                      (see sendto(2) manpage for more information)
 * @param[in]   to      The target address. If the socket is in connected mode, the target address
 *                      is ignored and MUST be set to @c NULL
 *
 * Return values include errors reported by the internal call to @c sendto() (see the sendto(2)
 * manpage for more information).
 * @retval (>0)             On success, returns the number of bytes sent.
 * @retval -EAFNOSUPPORT    The address family in @c sa is not supported.
 * @retval -EAGAIN          Socket is marked non-blocking and requested operation would block.
 * @retval -EWOULDBLOCK     Same as @c -EAGAIN.
 * @retval -EBADF           An invalid descriptor was specified.
 * @retval -ENOTSOCK        The argument @c sk is not a socket.
 * @retval -ECONNRESET      Connection reset by peer.
 * @retval -EPIPE           The local end has been shut down on a connection oriented socket.
 * @retval -EINTR           A signal occurred before any data was transmitted.
 * @retval -EINVAL          Invalid argument passed.
 * @retval -EISCONN         Specified a recipient, while socket is connected.
 * @retval -ENOTCONN        The socket is not connected, and no recipient has been given.
 * @retval -EMSGSIZE        Message is too big to be sent atomically, while this is requested by
 *                          socket type.
 * @retval -ENOBUFS         The output queue for a network interface was full.
 * @retval -ENOMEM          No memory available.
 * @retval -EOPNOTSUPP      Some bit in the flags argument is inappropriate for the socket type.
 * @retval -EFAULT          An invalid user space address was specified for a parameter.
 *
 * Example:
 * @code
 * ipvx_sockaddr_t saddr;
 * int sk;
 * ipvx_sockaddr_init(&saddr, &my_ip, my_port);
 * #if CONNECTED
 * sk = socket(my_ip.family, SOCK_STREAM, 0);
 * ipvx_connect(sk, &saddr);
 * ipvx_sendto(sk, my_msg, my_msg_len, my_flags, NULL);
 * #else // NOT CONNECTED
 * sk = socket(my_ip.family, SOCK_DGRAM, 0);
 * ipvx_sendto(sk, my_msg, my_msg_len, my_flags, &saddr);
 * #endif
 * @endcode
 */
int ipvx_sendto(int sk, void *buf, size_t len, int flags, const ipvx_sockaddr_t *to);

/**
 * @brief Receive a message and get sender address
 *
 * @param[in]   sk      The socket used to read the message
 * @param[in]   buf     A buffer to store the data read on the socket
 * @param[in]   len     Size of reception buffer
 * @param[in]   flags   Bitwise OR of zero or more of the @c MSG_DONTWAIT, @c MSG_ERRQUEUE,
 *                      @c MSG_OOB, @c MSG_PEEK, @c MSG_TRUNC, @c MSG_WAITALL flags (see
 *                      recvfrom(2) manpage for more information)
 * @param[out]  from    If from is not @c NULL, and the underlying protocol provides the source
 *                      address, this source address is filled in.
 *
 * Return values include errors reported by the internal call to @c recvfrom() (see the recvfrom(2)
 * manpage for more information).
 * @retval (>0)             On success, returns the number of bytes received.
 * @retval -EAGAIN          The socket is marked non-blocking and the receive operation would
 *                          block, or a receive timeout had been set and the timeout expired before
 *                          data was received.
 * @retval -EBADF           The file descriptor is not a valid index in the descriptor table.
 * @retval -ENOTSOCK        The file descriptor is not associated with a socket.
 * @retval -ENOTCONN        The socket is associated with a connection-oriented protocol and has
 *                          not been connected (see connect(2) and accept(2) manpages).
 * @retval -ECONNREFUSED    A remote host refused to allow the network connection.
 * @retval -EINTR           A signal occurred before any data was available for reading.
 * @retval -EINVAL          Invalid argument passed.
 * @retval -ENOMEM          Could not allocate memory for @c recvmsg().
 * @retval -EFAULT          The receive buffer pointer points outside the process's address space.
 *
 * Example:
 * @code
 * unsigned char buf[256];
 * int len;
 * ipvx_sockaddr_t sa_from;
 * ipvx_addr_t ip_from;
 * ipvx_addrstr_t str_from;
 * len = ipvx_recvfrom(sk, buf, sizeof(buf), 0, &sa_from);
 * ipvx_sockaddr_get_addr(&sa_from, &ip_from);
 * out("Received %d bytes from %s", len, ipvx_addr_ntoa(&ip_from, str_from));
 * @endcode
 */
int ipvx_recvfrom(int sk, void *buf, size_t len, int flags, ipvx_sockaddr_t *from);

/** @} */ /* IPVX_SOCKADDR */


/**
 * @addtogroup IPVX_MULTICAST IP multicasting
 * @{
 *
 * @brief Multicast-related functions
 *
 */

/**
 * @brief Join or leave a multicast group
 *
 * This function tells the system to receive packets on the network whose destination is the
 * multicast group address given in @c srv, if @c join is true, or to stop receiving them, if
 * @c join is false.
 *
 * Internally, it performs a @c setsockopt on the socket given in @c sock, with option
 * @c IP_ADD_MEMBERSHIP or @c IP_DROP_MEMBERSHIP is @c srv if an IPv4 address, or
 * @c IPV6_ADD_MEMBERSHIP or @c IPV6_DROP_MEMBERSHIP if @c srv is an IPv6 address.
 *
 * @param[in]   sock    Socket on which to receive the multicast packets
 * @param[in]   srv     Address of the multicast group to join or leave
 * @param[in]   join    Set to true to join the group, false to leave it
 *
 * @retval 0                Successfully joined or left the multicast group
 * @retval -EAFNOSUPPORT    Unsupported address family in @c srv
 * @retval -EBADF           @c sock is not a valid descriptor
 * @retval -ENOTSOCK        @c sock is a file, not a socket
 *
 * Example:
 * @code
 * ipvx_sockaddr_t *skaddr; // initialized before
 * ipvx_addr_t ip;
 * int sock, reuse_addr = 1;
 *
 * ipvx_sockaddr_get_addr(skaddr, &ip);
 * sock = socket(ip.family, SOCK_DGRAM, 0);
 * setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse_addr, sizeof(int));
 * ipvx_bind(sock, skaddr);
 * if (ipvx_addr_is_multicast(&ip))
 *   ipvx_register_multicast(sock, &ip, 1);
 * @endcode
 */
int ipvx_register_multicast(int sock, const ipvx_addr_t *srv, int join);

/** @} */ /* IPVX_MULTICAST */


/**
 * @addtogroup IPVX_ADDRSET Address sets
 * @{
 *
 * @brief Types to bring together information about an IP address, usable to configure a network interface.
 */

/**
 * @brief Type of address: matches the way the address was acquired.
 */
typedef enum
{
    IPVX_TYPE_STATIC,    /*!< @brief Address set manually. */
    IPVX_TYPE_DHCP,      /*!< @brief Address acquired by DHCP. */
    IPVX_TYPE_AUTOIP,    /*!< @brief Address acquired by AUTOIP. */
    IPVX_TYPE_STATELESS  /*!< @brief Address acquired by Stateless AutoConfiguration (IPv6). */
} ipvx_type_t;

/**
 * @brief Scope of the address: determines the visibility of the address.
 */
typedef enum
{
    IPVX_SCOPE_GLOBAL,       /*!< @brief Address reachable from anywhere. */
    IPVX_SCOPE_SITE = 200,   /*!< @brief Address reachable only from the same organization (IPv6). */
    IPVX_SCOPE_LINK = 253,   /*!< @brief Address reachable only from the LAN. */
    IPVX_SCOPE_HOST = 254    /*!< @brief Address reachable only from the same host (loopback). */
} ipvx_scope_t;

/**
 * @brief Set usable to configure an interface.
 */
typedef struct
{
    ipvx_addr_t  addr;     /*!< @brief IP address. */
    ipvx_addr_t  bcast;    /*!< @brief Broadcast address. */
    int          pfxlen;   /*!< @brief Length of the network prefix of the address. */
    ipvx_type_t  type;     /*!< @brief Type of address. */
    ipvx_scope_t scope;    /*!< @brief Scope of the address. */
} ipvx_addrset_t;

/**
 * @brief Compares the given IP address sets
 *
 * Returns true if the sets are different, that is, if at least one of its fields is different.
 * In practice, only the following fields are compared: @c addr, @c pfxlen and @c scope. If the
 * @p test_type parameter is set to 1, the @c type is considered too.
 *
 * @param[in]  set1       First address set in comparison
 * @param[in]  set2       Second address set in comparison
 * @param[in]  test_type  Set to 1 to consider @c type field in comparison, 0 otherwise
 *
 * @retval  0             Address sets are equal
 * @retval  1             At least one of the compared address set fields is different
 * @retval -EAFNOSUPPORT  Unsupported address family in one of the @c addr fields
 *
 * Example:
 * @code
 * ipvx_addrset_t set1, set2; // ... initialize them
 * switch (ipvx_addrset_cmp(&set1, &set2)) {
 *   case  0 : out("Address sets are equal"); break;
 *   case  1 : out("Address sets are different"); break;
 *   default : out("Unsupported address family"); break;
 * }
 * @endcode
 */
int ipvx_addrset_cmp(const ipvx_addrset_t *set1, const ipvx_addrset_t *set2, int test_type);

/** @} */ /* IPVX_ADDRSET */

/** @} */ /* IPVX */


#endif /* _IPVX_H_ */
