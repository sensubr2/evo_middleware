#include "http_Test_incs.h"

//#define HTTP_PrefTest
//#define TCP_TEST
//#define HTTP_BASICTest
//#define PRINT_OUT
//#define 


static bool TCP_ConnectionTest(void);
static bool HTTP_RecieveFileTest(void);
static bool HTTP_RangedRequestTest(void);
static bool HTTP_RecieveFilePreformaceTest(char *url);
static int HTTP_CheckIncomeBuffer(char* buff,int len);
static void LinkCallback(o_link_event event, short cond);
static bool OpenHttpLink(void);
static int Init_VFTable();


#define DATA_BUFFER_LEN 1024
#define MAX_HEADER_ATTR_LEN 255
static char dataBuffer[DATA_BUFFER_LEN];
static char buff[DATA_BUFFER_LEN];

static o_ebn_socket_ftable_t ebn;

static void *mutex_;
static int32 currentHttpEvent;
static int32 releaseSimaphoreEvent;
static int receivedBufferLen;
static bool httpCallbackVisited;
static int tpcDesc;
static char* checkString = "mishasashakashamashaaddjjjkla";
static int currentCheckIndex;

typedef enum HTTP_TestStatus {RES_OK,RES_ERROR} HTTP_TestStatus;

void HTTP_Test(void)
{
	o_printf("Starting http Test!\n");

	httpCallbackVisited = false;
	X_NDS_OS_CreateSemaphore(&mutex_, 0);

	Init_VFTable();

#ifdef TCP_TEST
	if(!TCP_ConnectionTest())
		o_printf("TCP Test failed!\n");
#endif

#ifdef HTTP_BASICTest
	if(!HTTP_RecieveFileTest())
		o_printf("HTTP Test failed!\n");
#endif

#ifdef HTTP_PrefTest
	if(!HTTP_RecieveFilePreformaceTest("http://10.63.24.90/BIGTest.html"))
		o_printf("HTTP preformance test failed!\n");
#endif

#ifdef RANGED_REQUEST_TEST
	if(!HTTP_RangedRequestTest())
		o_printf("HTTP request range test failed!\n");
	else
		o_printf("HTTP request range test succesfull!\n");
#endif

	o_printf("Finished executing http tests!\n");
	o_printf("Entering endless loop... byebye!!\n");

	while(true)
	{
		NDS_OS_Time_Delay(NDS_OS_Time_Tick_Per_Sec() * 10);
	}
}

static HTTP_TestStatus CheckForError(int result,char* successMsg,bool printMsg)
{
	if(result >=0)
	{
		if(successMsg!="" && printMsg==true)
			o_printf(successMsg);
		return RES_OK;
	}

	if(!printMsg)
		return RES_ERROR;

	switch(result)
	{
	case HTTP_ERR_INVALID_HANDLE:
		{
			o_printf("HTTP_ERR_INVALID_HANDLE");
			return RES_ERROR;
		}
	case HTTP_ERR_OUT_OF_MEMORY:
		{
			o_printf("HTTP_ERR_OUT_OF_MEMORY");
			return RES_ERROR;
		}

	case HTTP_ERR_INVALID_URL:
		{
			o_printf("HTTP_ERR_INVALID_URL");
			return RES_ERROR;
		}
	case HTTP_ERR_NO_MORE_CONNS:
		{
			o_printf("HTTP_ERR_NO_MORE_CONNS");
			return RES_ERROR;
		}
	case HTTP_ERR_GENERIC:
		{
			o_printf("HTTP_ERR_GENERIC");
			return RES_ERROR;
		}
	case HTTP_ERR_NO_DATA:
		{
			o_printf("HTTP_ERR_NO_DATA");
			return RES_ERROR;
		}
	default:
		{
			o_printf("UNKNOWN ERROR!");
			return RES_ERROR;
		}
	}

}

static bool HTTP_Callback(o_http_handle_t handle, int32 event, void *tag, int32 detail)
{
	httpCallbackVisited = true;
	currentHttpEvent = event;

#ifdef PRINT_OUT
	o_printf("Callback called with handle %d event : %d\n",handle,event);
#endif

	if(currentHttpEvent==HTTP_RECEIVED_HEADER)
	{
		o_printf("Received header! \n");
	}

	if(currentHttpEvent == HTTP_RECEIVED_DATA)
		receivedBufferLen = detail;
	else
		receivedBufferLen = 0;

	if(currentHttpEvent == releaseSimaphoreEvent || currentHttpEvent ==HTTP_CLOSING_REQUEST)
		X_NDS_OS_ReleaseSemaphore(mutex_);
}

static o_link_event linkEvent;
static bool linkVisited;

static void LinkCallback(o_link_event event, short cond)
{
	o_printf("Link callback received with result: ");
	switch(event)
	{
	case O_LINK_EVENT_LINKUP:
		{
			o_printf("O_LINK_EVENT_LINKUP");
			break;
		}
	case O_LINK_EVENT_LINKDOWN:
		{
			o_printf("O_LINK_EVENT_LINKDOWN");
			break;
		}

	}

	linkVisited = true;
	linkEvent = event;
}


void MY_socket_nfy_fct(o_sock_descriptor sd, o_sock_event event) {

}

static int Init_VFTable()
{
	int result = 0;
	result = o_ebn_socket_get_interface(&ebn);
	return result;
}//Init


static bool TCP_ConnectionTest(void)
{
	const char* host_ip = "10.63.24.90";
	const u_int16 port = 1500;

	//char* host_ip = "192.168.1.2";
	//short port = 1500;

	int socketDescriptor;
	int errorCode;

	//o_ip_addr_t address = {AF_INET, htons(port), inet_addr(host_ip)};

	const o_ip_addr_t address = {AF_INET, htons(port), inet_addr(host_ip)};
	//socketDescriptor = o_sock_create(AF_INET, SOCK_STREAM, 0, MY_socket_nfy_fct); //old

	socketDescriptor = ebn.ebn_socket_create(AF_INET, SOCK_STREAM, 0, &errorCode);

	if (socketDescriptor < 0) 
		return false;

	//if(o_socket_connect(socketDescriptor, (o_sockaddr*)&address, sizeof(o_ip_addr_t))<=0)
	//return false; old

	if(ebn.ebn_socket_connect(socketDescriptor, (o_sockaddr*)&address, sizeof(o_ip_addr_t),&errorCode)!=SUCCESS)
	{
		o_printf("Error in TCP Connect: error num %d\n",errorCode);
		return false;
	}

	o_printf("SUCCESS in tcp connect\n");

	o_printf("Disconnecting...\n");


	if(ebn.ebn_socket_close(socketDescriptor,&errorCode)!=SUCCESS)
	{
		o_printf("Error closing socket, error num: %d\n",errorCode);
		return false;
	}
	o_printf("SUCCESS in tcp disconnect\n");

	return true;
}

static bool ReadHeader(o_http_handle_t httpHadnle)
{
	http_hdr_t* header = o_http_req_read_header(httpHadnle);
	size_t firstAttrBuffSize= MAX_HEADER_ATTR_LEN;
	size_t firstValueBufferSize= MAX_HEADER_ATTR_LEN;
	if(o_http_hdr_reset_hdr_entry(header,&firstAttrBuffSize,&firstValueBufferSize)!=0)
		return false;

	char ATR_NAME[MAX_HEADER_ATTR_LEN];
	char ATR_VALUE[MAX_HEADER_ATTR_LEN];
	size_t retVal=0;

	o_printf("HEADER VALUES:\n");
	int i=0;
	size_t nextAttrNameLen=firstAttrBuffSize;
	size_t nextValueLen=firstValueBufferSize;

	while(retVal==0)
	{	
		retVal = o_http_hdr_get_next_hdr_entry(header,ATR_NAME,nextAttrNameLen,ATR_VALUE,nextValueLen,
			&nextAttrNameLen,&nextValueLen);
		o_printf("----Value %d----\n",++i);
		o_printf("Result = %d\n",retVal);
		o_printf("Entry name: %s\n",ATR_NAME);
		o_printf("Entry value: %s\n",ATR_VALUE);
		o_printf("----------------\n",i);
		i++;
	}

	return true;
}

static bool HTTP_RangedRequestTest(void)
{
	o_http_handle_t httpHandle;
	http_hdr_t* httpHeader;

	httpHeader = o_http_hdr_create();

	if(httpHeader ==NULL)
	{
		o_printf("Header creation failed!\n");
		return false;
	}

	if(o_http_hdr_add_hdr_entry(httpHeader,"Range","bytes=5-10")<0)
	{
		o_printf("Error adding content range attribute to header!\n");
		return false;
	}


	size_t len  =o_http_hdr_get_hdr_entry_value_len(httpHeader,"Range");
	char value[MAX_HEADER_ATTR_LEN];
	o_printf("Value len : %d\n",len);
	o_http_hdr_get_hdr_entry_value(httpHeader,"Range",value,len);
	o_printf("Header Entry Data value: %s\n",value );

	httpHandle=o_http_req_open(httpHeader,"http://10.63.24.90/RangedReq.txt",GET,0,(notify_t)HTTP_Callback,0,NULL,0);
	if(CheckForError(httpHandle,"Trunsuction opened succesfully\n",true)==RES_ERROR)
		return false;

	o_printf("Waiting for header...\n");
	releaseSimaphoreEvent = HTTP_RECEIVED_HEADER;
	X_NDS_OS_RequestSemaphore(mutex_);
	o_printf("Received header!\n");

	o_printf("Printing header\n");
	if(!ReadHeader(httpHandle))
		o_printf("ERROR READING HEADER!!!!\n");
	else
		o_printf("SUCCSEFULLY READ HEADER\n");

	http_hdr_t* h = o_http_req_read_header(httpHandle);
	size_t dataLen  =o_http_hdr_get_data_len(h);

	o_printf("Going to receive %d bytes from server:\n" ,dataLen);
	size_t recievedBytes=0;
	while(recievedBytes<dataLen)
	{
		if(CheckForError(o_http_req_read_data(httpHandle,0,buff,DATA_BUFFER_LEN),"",false)==RES_ERROR)
			break;

		releaseSimaphoreEvent = HTTP_RECEIVED_DATA;
		X_NDS_OS_RequestSemaphore(mutex_);
		recievedBytes+=receivedBufferLen;
		o_printf(buff);
	}

	o_printf("\n");
	o_printf("Finished performing request!\n");
}

static bool HTTP_RecieveFileTest(void)
{
	o_http_handle_t httpHandle;
	http_hdr_t* httpHeader;
	int32 fileSize;
	char headerEntry[100];
	httpHeader = o_http_hdr_create();

	if(httpHeader ==NULL)
		return false;

	o_printf("Opening http request...");

	httpHandle=o_http_req_open(httpHeader,"http://10.63.24.90/2/CONTENT.STR",GET,0,(notify_t)HTTP_Callback,0,NULL,0);
	if(CheckForError(httpHandle,"trunsuction opened succesfully\n",false)==RES_ERROR)
		return false;

	releaseSimaphoreEvent = HTTP_RECEIVED_HEADER;
	X_NDS_OS_RequestSemaphore(mutex_);

	if(!ReadHeader(httpHandle))
		o_printf("ERROR READING HEADER!!!!\n");
	else
		o_printf("SUCCSEFULLY READ HEADER\n");

	o_printf("------Prepering to recieve data file...--------\n");

	while(true)
	{
		if(CheckForError(o_http_req_read_data(httpHandle,0,buff,DATA_BUFFER_LEN),"",false)==RES_ERROR)
			break;

		releaseSimaphoreEvent = HTTP_RECEIVED_DATA;
		X_NDS_OS_RequestSemaphore(mutex_);

		o_printf(buff);

		if(currentHttpEvent==HTTP_CLOSING_REQUEST)
		{
			o_printf("Received HTTP_CLOSING_REQUEST\n");
			break;
		}
	}

	o_printf("\n-------------FINISHED-------------\n");

	return true;
}

static bool HTTP_RecieveFilePreformaceTest(char *url)
{
	o_http_handle_t httpHandle;
	http_hdr_t* httpHeader;
	unsigned long  startTime;
	unsigned long  endTime;
	int errors=0;
	int receivedBytes=0;
	currentCheckIndex = 0;



	httpHeader = o_http_hdr_create();

	if(httpHeader ==NULL)
		return false;

	httpHandle=o_http_req_open(httpHeader,url,GET,0,(notify_t)HTTP_Callback,0,NULL,0);

	if(CheckForError(httpHandle,"Trunsuction opened succesfully\n",true)==RES_ERROR)
		return false;	
	releaseSimaphoreEvent = HTTP_CONNECTED_TO_SERVER;
	X_NDS_OS_RequestSemaphore(mutex_);

	//while(currentHttpEvent!=HTTP_CONNECTED_TO_SERVER)
	//NDS_OS_Time_Delay(NDS_OS_Time_Tick_Per_Sec() * 2);

	startTime = NDS_OS_Get_Time_In_Ticks ();

	o_printf("-----------Download star time: %d------------\n",startTime);

	while(true)
	{
		if(CheckForError(o_http_req_read_data(httpHandle,0,buff,DATA_BUFFER_LEN),"",false)==RES_ERROR)
			break;
		releaseSimaphoreEvent = HTTP_RECEIVED_DATA;
		X_NDS_OS_RequestSemaphore(mutex_);
		//while(currentHttpEvent!=HTTP_RECEIVED_DATA)
		//NDS_OS_Time_Delay(NDS_OS_Time_Tick_Per_Sec() * 2);

		errors+=HTTP_CheckIncomeBuffer(buff,receivedBufferLen);
		receivedBytes+=receivedBufferLen;

		if(currentHttpEvent==HTTP_CLOSING_REQUEST)
		{
			break;
		}
	}
	endTime = NDS_OS_Get_Time_In_Ticks ();

	o_printf("-----------Download end time : %d------------\n",endTime);
	o_printf("\nTotalDownload time: %d in secs\n",(endTime - startTime) / NDS_OS_Time_Tick_Per_Sec());
	o_printf("Total size received: %d\n",receivedBytes);
	o_printf("Errors count : %d\n",errors);
	o_printf("---------------------------------------------\n");

}

static int HTTP_CheckIncomeBuffer(char* buff,int len)
{
	int i;
	int errors;
	errors=0;
	for(i=0;i<len;i++)
	{
		if(buff[i]!='\n' && buff[i]!=' ' && buff[i]!='\r')
		{
			if(currentCheckIndex>=29)
				currentCheckIndex=0;
			if(buff[i]!=checkString[currentCheckIndex])
				errors++;

			currentCheckIndex++;
		}
	}

	return errors;
}

static bool OpenHttpLink(void)
{
	o_link_error      link_error;
	o_link_type       linktype;
	unsigned int      i, num_links;
	char              link_name[O_LINK_MAX_LINK_SEC_MOD_NAME];
	unsigned long     timeout = 120000; 
	char link_options[20];
	linkVisited = false;

	num_links = o_link_get_num_links();
	if (num_links == 0)
		return false;

	o_printf("Printing current links (total: %d):\n",num_links);

	for(i=0;i<num_links;i++)
	{
		link_error = o_link_get_link(i, &linktype, link_name);

		o_printf("Link num %d\n",i);

		switch(linktype)
		{
		case O_LINK_TYPE_PPP_1:
			{
				o_printf("PPP link type\n");
				continue;
			}
		case O_LINK_TYPE_DVBRC_1:
			{
				o_printf("O_LINK_TYPE_DVBRC_1 link type\n");
				continue;
			}
		case O_LINK_TYPE_ETHERNET:
			{
				o_printf("O_LINK_TYPE_ETHERNET link type\n");
				break;
			}
		case O_LINK_TYPE_DOCSIS_SCM_1:
			{
				o_printf("O_LINK_TYPE_DOCSIS_SCM_1 link type\n");
				continue;
			}
		}

		if(linktype==O_LINK_TYPE_ETHERNET)
		{
			return true;

			o_printf("Configuring etherenet link...\n");

			//o_link_open(linktype, link_name,0, timeout, LinkCallback);
			o_printf("Trying to bring link up...\n");
			link_error = o_link_open(O_LINK_TYPE_ETHERNET, "eth0_link", "no_options", timeout, LinkCallback);

			if (link_error != O_LINK_ERR_NO_ERROR && link_error!=O_LINK_ERR_LINK_WRONG_STATE)
			{
				return false;
			}

			o_printf("Waiting for link callback...\n");
			while(linkVisited != true)
			{
				NDS_OS_Time_Delay(NDS_OS_Time_Tick_Per_Sec() * 5);
			}

			if(linkEvent == O_LINK_EVENT_LINKUP)
				return true;
			else
			{
				o_printf("Link bringing up failed\n");
				return false;
			}
		}
	}
}
