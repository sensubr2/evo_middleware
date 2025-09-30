#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#ifdef TEST_NATIVE_LINUX
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <ifaddrs.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#endif
#include "test_utils.h"

unsigned PAN_TEST_UTILS_fnv_hash(void *key, int len)
{
    unsigned char *p = key;
    unsigned h = 2166136261U;
    int i;
  
    for ( i = 0; i < len; i++ )
      h = ( h * 16777619 ) ^ p[i];
  
   return h;
}

/* Small function to get the local ip from the interface name, for testing only */

int PAN_TEST_UTILS_get_ip(int ip_type, char *ifname, char *addr_ip)
{
	int rv = 0;
	struct in_addr addr_ip_struct;
	rv = PAN_TEST_UTILS_get_ip_struct(ip_type, ifname, &addr_ip_struct);
	if (rv == 0)
	{
		strcpy(addr_ip,(char *)inet_ntoa(addr_ip_struct));
	}
    return rv;
}

/* Small function to get the local ip from the interface name, for testing only */
int PAN_TEST_UTILS_get_ip_uint32(int ip_type, char *ifname, uint32_t *addr_ip)
{
	int rv = 0;
	char addr_ip_str [15];
	rv = PAN_TEST_UTILS_get_ip(ip_type, ifname, addr_ip_str);
	if (rv == 0)
	{
		*addr_ip = (uint32_t) inet_addr(addr_ip_str);
		*addr_ip = ntohl(*addr_ip);
	}
    return rv;
}

int PAN_TEST_UTILS_get_ip_struct(int ip_type, char *ifname, struct in_addr *addr_ip)
{
#ifndef _DARWIN_C_SOURCE
    struct sockaddr_in *addrp = NULL;
    int rv = -1;

	
#ifdef TEST_NATIVE_LINUX
	struct ifaddrs *ifaddr, *ifa;
#else
    struct ifreq ifr;
    int sockfd;
#endif
    if(ip_type != SIOCGIFADDR && ip_type != SIOCGIFBRDADDR && ip_type != SIOCGIFNETMASK){
        fprintf(stderr,"ERR : %s:%i : invalid address type\n",__FILE__,__LINE__);
        return -1;
    }

#ifdef TEST_NATIVE_LINUX
	if (getifaddrs(&ifaddr) == -1) {
        printf("getifaddrs failed, errno = %d (%s)\n", errno, strerror(errno));
		return -1;
	}
	/* Walk through linked list, maintaining head pointer so we
	   can free list later */
	for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
		if (ifa->ifa_addr == NULL || !(ifa->ifa_flags & (IFF_RUNNING)) || (ifa->ifa_flags & ( IFF_LOOPBACK ) ) || ( AF_INET != ifa->ifa_addr->sa_family ) )
			continue;

        addrp = (struct sockaddr_in *)(ifa->ifa_addr);
        printf("DBG : %s:%i : %s address : %s\n",__FILE__,__LINE__,ifa->ifa_name,inet_ntoa(addrp->sin_addr));
        *addr_ip = addrp->sin_addr;
		rv=0;
		break;
	}

	freeifaddrs(ifaddr);
#else
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        printf("cannot open socket, errno = %d (%s)\n", errno, strerror(errno));
        return -1;
    }
    memset( &ifr, 0, sizeof( struct ifreq ) );
    strncpy(ifr.ifr_name,ifname,IFNAMSIZ);
    if( ioctl( sockfd, ip_type, &ifr ) == -1 ) {
        fprintf( stderr, "ERR : can get the %s IP\n",ifname);
		rv=-1;
    }
    else{
        addrp = (struct sockaddr_in *)&(ifr.ifr_addr);
        printf("DBG : %s:%i : %s address : %s\n",__FILE__,__LINE__,ifname,inet_ntoa(addrp->sin_addr));
        *addr_ip = addrp->sin_addr;
		rv=0;
    }
	close(sockfd);

#endif

    return rv;
#else
	return 0;
#endif
}

