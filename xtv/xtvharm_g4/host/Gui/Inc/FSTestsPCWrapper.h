
#ifdef __cplusplus
extern "C"
{
#endif

#include "XTVFSAPI.h"

#define MSG_LEN 256


typedef struct _message_item{
	XULONG app_id;
	XULONG length;
	XULONG add1;
	XULONG add2;
	XULONG counter;
	XUCHAR data[MSG_LEN];
}message_item;

typedef enum
{
	XTVCOM_SUCCESS = 0,			/* success						*/
	XTVCOM_FAILURE			    /* general failure				*/
	/* Add more error return codes here, as needed.				*/
} XTVCOM_STATUS;

#define TASK_PRIORITY		    NDS_OS_PRIORITY_04

XSTATUS SendMessageToIRDWrapper(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data,char synchronize,XULONG timeOut);

XSTATUS Message2IRDDiskOnPCWrapper(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data,char synchronize,XULONG timeOut);

XSTATUS SendMsg2PC(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data);


#ifdef __cplusplus
}
#endif
