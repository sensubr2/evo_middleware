/***************************************************************************
 * Module Description: This file was obtained from NDS.
 * 
 * Revision History:
 *
 *
 ***************************************************************************/

#ifdef __LINUX__
#include <sys/socket.h>
#include <sys/types.h>
/* #include <linux/in.h> */
#include <asm/ioctls.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define SOCKET int /*struct socket */

#endif
