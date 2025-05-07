
/* ANSI includes */
#include <string.h>

#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */



/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#include "coredbg.h"

/* Intramodule includes */
#include "ipevent.h"    /* IP/HTTPC event definitions */

#include "SocketClass.h"
#include "ip_stack_type.h"
#include "socket_selection.h"

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  For resolving linker errors removed inline at function definition.*/
#if (__GNUC__ >= 6)
#undef INLINE
#define INLINE 
#endif


IP_STACK_TYPE g_ip_stack_type;


INLINE SOCKET_TYPE GetSecureSocketType(ADDR_OBJECT *addr)
{
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
               "GetSecureSocketType",
               "addr->address_type[%d]",addr->address_type));

    if(addr->address_type == IP_V4)
        return SecureIPV4;
    else if(addr->address_type == IP_V6)
        return SecureIPV6; 
        
    return INVALID_SOCKET_TYPE;
}

INLINE SOCKET_TYPE GetTreckSocketType(ADDR_OBJECT *addr)
{
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
               "GetTreckSocketType",
               "addr->address_type[%d]",addr->address_type));

    if(addr->address_type == IP_V4)
        return TreckIPV4;
    else if(addr->address_type == IP_V6)
        return TreckIPV6;  
        
    return INVALID_SOCKET_TYPE;

}
INLINE SOCKET_TYPE GetLinuxSocketType(ADDR_OBJECT *addr)
{
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
               "GetLinuxSocketType",
               "addr->address_type[%d]",addr->address_type));

    if(addr->address_type == IP_V4)
        return LinuxIPV4;
    else if(addr->address_type == IP_V6)
        return LinuxIPV6;
        
    return INVALID_SOCKET_TYPE;


}
SOCKET_TYPE GetSocketType(ADDR_OBJECT *addr,BOOLEAN security_used)
{
    if(security_used)
        return GetSecureSocketType(addr);

    if(g_ip_stack_type == LinuxIPStack)
        return GetLinuxSocketType(addr);    

    if(g_ip_stack_type == TreckIPStack)
        return GetTreckSocketType(addr);

    return INVALID_SOCKET_TYPE;
}

