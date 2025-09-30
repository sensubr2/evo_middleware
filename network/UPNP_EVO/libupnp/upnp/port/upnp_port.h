
#ifndef __INC_UPNP_PORT__
#define __INC_UPNP_PORT__

//#define malloc UPnP_PORT_malloc

//#define free UPnP_PORT_free

typedef void (*ALARM_CALLBACK_FN)(void *);

/**************Memory port **************/

void* UPnP_PORT_memcpy( void *dest_mem,
                       void *src_mem,
                       int num_of_bytes );


void* UPnP_PORT_memset( void *mem_addr,
                        int val,
                        int num_of_bytes );

void* UPnP_PORT_malloc(unsigned long num_of_bytes);

void UPnP_PORT_free(void *mem_addr);

void *UPnP_Port_SetAlarm(int timeTillRead, ALARM_CALLBACK_FN callback );

#endif
