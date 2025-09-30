/********************************************************************
	filename: 	thc.c
	file path:	X:\xArchiver\Client\xarchiver\TestHarness\src
	author:		Meir Gerenstadt
	created:	May 24, 2006
	purpose:	Test Harness Client source code
*********************************************************************/


#include "xtvser_common.h"
#include "port\types.h"
#include "mhwsys\socket.h"
#include "mhwsys\filio.h"
#include "port\mhwnettime.h"
#include "mhwcore\netinet\in.h"
#include "PSCSer_common.h"
#include "xgeneral.h"
#include "xtv1_037.h"
#include "x37_prop.h"
#include "dl_man.h"
#include <xtvfsapi.h>
#include <xporting.h>
#include "thc.h"

/*The main socket for the tftp sessions*/
int THC_socket;

#define MAX_FILES 12
static int file_counter = 0;
struct sockaddr_in TCH_sin;
struct sockaddr_in from_send;
int AddressLen = sizeof(struct sockaddr_in);
unsigned int fromlen;
char send_buf[256];
char rec_buf[100];
int sent_len;
#define INIT_STR "#XARC"
#define INIT_CAT_STR "#XCAT"

void send_fileInfo(XCATHANDLE pCat_handle,int index);
void Send_Catalog(XCATHANDLE pCat_handle);

/*Gathering all the files in a specific directory*/
static int THC_FileEnum(char *path,xtvfsStatusObject *pstat)
{
	XLONG phigh ;
	XULONG plow ;
	file_counter++ ;
	o_printf("getting a file(%d) at: %s\n", file_counter, path);
	
	XI64GetLong(&pstat->fsize, &phigh, &plow);
	o_printf ("The size of the file %i\n", plow);

	o_printf("Send_FileProperties, filename=%s, fsize=%d\n", pstat->filename,plow);
	o_sprintf(send_buf,"%s;%s;%d;",INIT_STR,pstat->filename,plow);
	sent_len = mhw_sendto(THC_socket, send_buf, o_strlen(send_buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
	o_printf("sending %d bytes...\n",sent_len);

	return 0;
}


	if (sendFilesProp) {
		/* Get Files information (name,size,count)*/
		status = XCATALOG_GetPropString(pCat_handle, pProg_handle, E_XCATALOG_PROP_FILE_NAME, contentdirname);
		o_printf ("The content dir name (status=%d) =  %s\n", status, (char*)contentdirname);

		XTVFS_Enumerate((char*)contentdirname, XTVFS_MATCH_FILES, "*.*",1,THC_FileEnum);

		o_sprintf(send_buf,"#####End Session: (%d)",file_counter);
		sent_len = mhw_sendto(THC_socket, send_buf, o_strlen(send_buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
		o_printf("sending %d bytes...\n",sent_len);
	}


XSTATUS THC_Upload_internal(XCATHANDLE pCat_handle, XPROGHANDLE pProg_handle, XBOOL include_str_file)
{
	XUCHAR contentdirname[30];
	XSTATUS status;	
	int n=0;
	unsigned long mode = 1;

	o_printf ("\n\n**** THC_Upload INIT ****\n");
	/* Upload to server using XArchiver API*/
	status = DLM_BackupPlannerEntry(pCat_handle, pProg_handle, include_str_file);
	o_printf ("DLM_BackupPlannerEntry, status=%d\n", status);

	o_sprintf(send_buf,"%d",status);
	sent_len = mhw_sendto(THC_socket, send_buf, o_strlen(send_buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
	o_printf("sending %d bytes...\n",sent_len);

	o_printf ("Waiting for server response...\n");
	while (0==n) {
		n = mhw_recvfrom (THC_socket, rec_buf, 100, 0, (struct sockaddr *)&from_send, &fromlen);			
		X_NDS_OS_Time_Delay(500);
	}
	o_printf("Receive buffer from server!!!: <%s>\n",rec_buf);	

	o_printf ("**** THC_Upload END ****\n\n");		
	return status;
}


void start_udp()
{
	unsigned long mode = 1;
	THC_socket = mhw_socket(AF_INET, SOCK_DGRAM, 0);
	o_printf ("THC open socket %i\n", THC_socket);

	o_memset((char *)&TCH_sin, 0, AddressLen);
	TCH_sin.sin_family = AF_INET;
	TCH_sin.sin_port = htons((unsigned short)5193);
	TCH_sin.sin_addr.s_addr = (unsigned long)inet_addr("10.63.14.23"); /*MeirG PC*/
	//TCH_sin.sin_addr.s_addr = (unsigned long)inet_addr("10.63.70.96"); /*Meir's Laptop 7th floor*/

	o_strcpy(send_buf,"***Start XArchiver test***");
	sent_len = mhw_sendto(THC_socket, send_buf, o_strlen(send_buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
	o_printf("sending %d bytes...\n",sent_len);
}



void THCTASK_main( void* temp)
{
	int n=0;
	XULONG pNumEntries;
	XCATHANDLE pCat_handle;
	XPROGHANDLE pProg_handle;
	int index;
	XSTATUS status;

	o_printf ("Before delay...\n");
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 10); //10 seconds
	o_printf ("After delay...\n");


	start_udp();

	/* Open a catalog */
	status = XCATALOG_Open(&pCat_handle, (XUCHAR *)"THC test");
	o_printf ("XCATALOG_Open, status=%d\n", status);

	while(1) {
		status = XCATALOG_GetNumItems( pCat_handle, &pNumEntries );
		o_printf ("XCATALOG_GetNumItems, status=%d, pNumEntries=%d\n", status, pNumEntries);

		o_printf ("Main loop, waiting for server...\n");
		n = mhw_recvfrom (THC_socket, rec_buf, 100, 0, (struct sockaddr *)&from_send, &fromlen);			
		o_printf("Receive buffer from server (main loop)!!!: <%s>\n",rec_buf);	

		if (0 == o_strncmp(rec_buf,"@@@",3)) {
			if ('1' == rec_buf[4]) {  //Upload
				index = rec_buf[5]-49;  //Catalog entry
				o_printf("upload, index=%d, rec_buf=%s",index,rec_buf);
				status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);
				THC_Upload_internal(pCat_handle,pProg_handle,XTRUE);
			}
			else if ('2' == rec_buf[4]) {  //Download
				index = rec_buf[5]-49;  //Catalog entry
				o_printf("download, index=%d, rec_buf=%s",index,rec_buf);
				status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);
				THC_Upload_internal(pCat_handle,pProg_handle,XFALSE);
			}
			else if ('3' == rec_buf[4]) {  //Delete Local
				index = rec_buf[5]-49;  //Catalog entry
				o_printf("download, index=%d, rec_buf=%s",index,rec_buf);
				status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);
				//status |= XCATALOG_SetPropNumber();
				THC_Upload_internal(pCat_handle,pProg_handle,XFALSE);
			}
			else if ('4' == rec_buf[4]) {  //Delete
				index = rec_buf[5]-49;  //Catalog entry
				o_printf("delete, index=%d, rec_buf=%s",index,rec_buf);
				status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);				
				status = XCATALOG_CommitDeleteItem(pCat_handle,pProg_handle);			
			}
			else if ('5' == rec_buf[4]) {  //Delete
				index = rec_buf[5]-49;  //Catalog entry
				o_printf("delete, index=%d, rec_buf=%s",index,rec_buf);
				send_fileInfo(pCat_handle,index);				
			}
		}
		
#if 0		
		if (0 == o_strcmp(rec_buf,"@@@GetCatalog")) {
			Send_Catalog(pCat_handle);			
		}
		else if (0 == o_strncmp(rec_buf,"@@@GetFileInfo:",15)) {
			index = rec_buf[15]-49;
			o_printf("GetFileInfo, index=%d, rec_buf=%s",index,rec_buf);
			send_fileInfo(pCat_handle,index);			
		}
		else if (0 == o_strncmp(rec_buf,"@@@Upload:",10)) {
			index = rec_buf[10]-49;
			o_printf("upload, index=%d, rec_buf=%s",index,rec_buf);
			status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);
			THC_Upload_internal(pCat_handle,pProg_handle,XTRUE,XFALSE);
		}
		else if (0 == o_strncmp(rec_buf,"@@@Download:",12)) {
			index = rec_buf[12]-49;
			o_printf("upload, index=%d, rec_buf=%s",index,rec_buf);
			status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);
			THC_Upload_internal(pCat_handle,pProg_handle,XFALSE,XFALSE);
		}
		else if (0 == o_strncmp(rec_buf,"@@@Delete:",10)) {
			index = rec_buf[10]-49;
			o_printf("Delete, index=%d, rec_buf=%s",index,rec_buf);
			status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);
			status = XCATALOG_CommitDeleteItem(pCat_handle,pProg_handle);			
		}
		else if (0 == o_strcmp(rec_buf,"Test1")) {
			/* Select randomly a Program handle*/
			/*index = TIME % pNumEntries;*/
			index = pNumEntries - 1;
			status = XCATALOG_GetItem( pCat_handle, &pProg_handle, index);
			o_printf ("XCATALOG_GetItem, status=%d, index=%d\n", status, index);
			THC_Upload_internal(pCat_handle,pProg_handle,XTRUE,XTRUE);
		}
		else if (0 == o_strcmp(rec_buf,"Test2")) {
			pProg_handle = XPROGHANDLE_ILLEGAL;
			THC_Upload_internal(pCat_handle,pProg_handle,XFALSE,XFALSE);
		}
		else if (0 == o_strcmp(rec_buf,"Test3")) {
			index = pNumEntries - 1;
			status = XCATALOG_GetItem( pCat_handle, &pProg_handle, index);
			o_printf ("XCATALOG_GetItem, status=%d, index=%d\n", status, index);
			status = XCATALOG_CommitDeleteItem(pCat_handle, pProg_handle);
			o_printf ("XCATALOG_CommitDeleteItem, status=%d\n", status);
			THC_Upload_internal(pCat_handle,pProg_handle,XFALSE,XFALSE);
		}
		else if (0 == o_strcmp(rec_buf,"Test4")) {
			/* Select randomly a Program handle*/
			/*index = TIME % pNumEntries;*/
			index = pNumEntries - 1;
			status = XCATALOG_GetItem( pCat_handle, &pProg_handle, index);
			o_printf ("XCATALOG_GetItem, status=%d, index=%d\n", status, index);
			THC_Upload_internal(pCat_handle,pProg_handle,XFALSE,XFALSE);
			status = XCATALOG_CommitDeleteItem(pCat_handle, pProg_handle);
			o_printf ("XCATALOG_CommitDeleteItem, status=%d\n", status);
		}
		else {
			/* Select randomly a Program handle*/
			/*index = TIME % pNumEntries;*/
			index = pNumEntries - 1;
			status = XCATALOG_GetItem( pCat_handle, &pProg_handle, index);
			o_printf ("XCATALOG_GetItem, status=%d, index=%d\n", status, index);
			THC_Upload_internal(pCat_handle,pProg_handle,XFALSE,XFALSE);			
			o_strcpy(send_buf,"$$$End");
			sent_len = mhw_sendto(THC_socket, send_buf, o_strlen(send_buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
			o_printf("sending %d bytes...\n",sent_len);
		}
#endif	
	}
}

void THC_start()
{
	XULONG  task_handle;
	int     task_state;

	task_state = X_NDS_OS_CreateProcess("THCTASK",
                                            THCTASK_main,
                                            X_NDS_OS_PRIORITY_80,
                                            1024,
                                            40,
                                            sizeof(XMSG),
                                            &(task_handle));
}


void Send_Catalog(XCATHANDLE pCat_handle)
{
	int i, status;
	XULONG pNum,start_time,duration,channel;
	XPROGHANDLE pProg_handle;
	XUCHAR ev_name[MW_MAX_EVENT_NAME];
	XUCHAR ch_name[MW_MAX_EVENT_NAME];
	char buf[200];

	status = XCATALOG_GetNumItems(pCat_handle,&pNum);
	o_printf("Send catalog, num items=%d\n",pNum);
	for (i=0; i<pNum; i++) {
		status = XCATALOG_GetItem(pCat_handle,&pProg_handle,i);
		status = XCATALOG_GetPropNumber(pCat_handle,pProg_handle,E_XCATALOG_PROP_START_TIME,&start_time);
		status = XCATALOG_GetPropNumber(pCat_handle,pProg_handle,E_XCATALOG_PROP_DURATION,&duration);
		status = XCATALOG_GetPropNumber(pCat_handle,pProg_handle,E_XCATALOG_PROP_LOGICAL_CHANNEL,&channel);
		status = XCATALOG_GetPropString(pCat_handle,pProg_handle,E_XCATALOG_PROP_EVENT_NAME,&ev_name);
		status = XCATALOG_GetPropString(pCat_handle,pProg_handle,E_XCATALOG_PROP_CHANNEL_NAME,&ch_name);
		o_printf("index:%d, start_time=%d, duration=%d, channel=%d, event name=%s, channel name=%s\n",i,start_time,duration,channel,ev_name,ch_name);
		sprintf(buf,"%s;%d;%d;%d;%s;%s;",INIT_CAT_STR,start_time,duration,channel,ev_name,ch_name);
		/*#XCAT123456;7890;22;Matrix the film;channel 22;*/
		sent_len = mhw_sendto(THC_socket, buf, o_strlen(buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
		o_printf("sending %d bytes...\n",sent_len);
	}
	o_sprintf(send_buf,"#####End Session: (%d)",file_counter);
	sent_len = mhw_sendto(THC_socket, send_buf, o_strlen(send_buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
	o_printf("sending %d bytes...\n",sent_len);
	o_printf("Done\n");
}

void send_fileInfo(XCATHANDLE pCat_handle,int index)
{
	XPROGHANDLE pProg_handle;
	int status;
	XUCHAR contentdirname[30];

	status = XCATALOG_GetItem(pCat_handle,&pProg_handle,index);

	/* Get Files information (name,size,count)*/
	status = XCATALOG_GetPropString(pCat_handle, pProg_handle, E_XCATALOG_PROP_FILE_NAME, contentdirname);
	o_printf ("The content dir name (status=%d) =  %s\n", status, (char*)contentdirname);

	XTVFS_Enumerate((char*)contentdirname, XTVFS_MATCH_FILES, "*.*",1,THC_FileEnum);

	o_sprintf(send_buf,"#####End Session: (%d)",file_counter);
	sent_len = mhw_sendto(THC_socket, send_buf, o_strlen(send_buf), 0, (struct sockaddr *)&TCH_sin, sizeof(TCH_sin));
	o_printf("sending %d bytes...\n",sent_len);

}
