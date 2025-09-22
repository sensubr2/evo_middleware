#include "xtvlite.h"

#define STREAM_CONFIG_SIZE (32)

/* Sends a messge to the PC. May be called from any task */
XSTATUS SendMsg2PC(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data);

/* Converts a buffer of length (up to 4) to long */
unsigned long ctol(char *arg, int length);

/* Converts a buffer of length (up to 4) to long */
unsigned long cutol(XUCHAR *arg, int length);

/* Converts a long to a buffer */
void ltoc(unsigned long in, unsigned char *out);

/* Converts a short to a buffer */
void stoc(unsigned short in, unsigned char *out);
/* Converts Endean format of long numbers */
XULONG Invert_Endean_Long(XULONG Long_Val);

/* Parsing function, which takes data from host and returns stream 
   configuration structure					*/
XSTATUS GetStreamData	(XUCHAR *data,
						 XL_STREAM_CONFIG		*streamConfig);

/* Parses the XL_STREAM_CONFIG structure from *data */
XSTATUS UtilGetStreamData(XUCHAR            *data,
                          XL_STREAM_CONFIG  *streamConfig);

XSTATUS UtilSetStreamData(XUCHAR            *data, 
						  XL_STREAM_CONFIG  *streamConfig, 
						  XULONG            buffer_size);

XSTATUS DSSX_SecondaryScramblingKey (XULONG x_connection,
                                        XUCHAR operation,
                                        XUCHAR* key_ptr);
