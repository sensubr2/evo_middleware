#include "socketprog.hpp"
#include <iostream>
#include <fstream>
#include <stdio.h>

using namespace std;
#define SOCKET_READ_MAX_SIZE 132036*2

#define FILE_READ_SIZE 263952

#define SIM_PREFIX "-VERTICAL_SIM- "
#define SIM_PREFIX_CMD "-VERTICAL_SIM_CMD- "

#define CONNECTION_TYPE "MS_Prefix.connection_type"
#define PROTOCOL_VER "MS_Prefix.protocol_version"

static int g_read_file_offset = 0;
static int connection_type=0; /* @hack !!!!!!!!!!!!!!!!!!!!!!!!
				 there is currently an issue with recv from the socket so the simulator can't know if it's the data or command channel
				 so to workaround this the connection type is global, and we know that the first connection is data, 
				 and then inc this value so the next connection will be considered as command channel
				 */


void *VERTICAL_SERVER_HttpRequestCallback(void* p_arg)
{
    int socket_fd = (int) p_arg;
    char str[FILE_READ_SIZE] = {0};
    char http_response_ok_with_protocol[] = "HTTP/1.1 200 OK\r\n"PROTOCOL_VER": 3\r\n\r\n"; 
    int file_size;
    int cmd_file_offset=0;
    int file_read_size = FILE_READ_SIZE; 
    /*    int connection_type; /* @hack !!!!!!!!!!!!!!!!!!!!!!!!*/ 
    const char *header_str;
    FILE *p_cmd_file;
    FILE *p_file = 0;
    char *p_del_begin_data, *p_del_end_data;
    int file_offset_adv;
    int command_data_len;
    int command_packet_offset;
    char file_name[] = "/users/akatz/tm_streams/1/33.ts";
    char command_file_name[] = "/users/akatz/tm_streams/1/command.txt";

    /* 
       !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
       !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
       AKATZ - recv doesn't work and it block the system
       need to figure our what is problematic with this code
       can try to replace recvFromNet with ReadBuffer and check if it helps.

    




    */
/*     SocketAPI::recvFromNet(socket_fd, str, FILE_READ_SIZE); */
    /* AKATZ need to parse the str and decide if it data or command channel */
    
/*     connection_type = atoi(header_str); */
/*     connection_type = 0; */

    printf(SIM_PREFIX "http request arrived with socket fd=%d, and connection type %d\n",
	   socket_fd, connection_type);
    
    if (connection_type == 0 )
    {
	connection_type++;
	p_file = fopen(file_name, "r+");
	printf(SIM_PREFIX "file_fd to read from NFS is %d\n", p_file);
	if(p_file == NULL)
	{
	    printf(SIM_PREFIX "failed to open the file\n");
	}
	/* find file size */
	fseek (p_file, 0, SEEK_END);
	file_size=ftell(p_file);
	rewind(p_file);
	printf(SIM_PREFIX "Size of %s: %ld bytes.\n",file_name, file_size);
	
	SocketAPI::sendOverTheNet(socket_fd , http_response_ok_with_protocol,
				  strlen(http_response_ok_with_protocol) );
	
	while(g_read_file_offset < file_size)
	{
	    if(file_size - g_read_file_offset < FILE_READ_SIZE)
	    {
		file_read_size = file_size - g_read_file_offset;
	    }
	  /*   printf(SIM_PREFIX "going to read from the file %d bytes\n",file_read_size); */
	    /* AKATZ need to keep out param - how much read... */
	    fread(str, file_read_size,1, p_file);
	    /* send it to the socket */
	    SocketAPI::sendOverTheNet(socket_fd, str, file_read_size);
	    
	    g_read_file_offset+= file_read_size; 
	}/* end of while */

	printf(SIM_PREFIX "finished to send entire data file, close it\n");
	fclose(p_file);
    }
    
    else if (connection_type == 1 )
    {
	p_cmd_file = fopen(command_file_name, "r+");
	printf(SIM_PREFIX_CMD "file_fd to read command is %d\n", p_cmd_file);
	if(p_cmd_file == NULL)
	{
	    printf(SIM_PREFIX_CMD "failed to open command file\n");
	}

	/* find file size */
	fseek (p_cmd_file, 0, SEEK_END);
	file_size=ftell(p_cmd_file);
	rewind(p_cmd_file);
	printf(SIM_PREFIX_CMD "command size of %s: %ld bytes.\n",command_file_name, file_size);
	
	while(cmd_file_offset < file_size)
	{
	    /* not calling first to read, as the http server simulator read the http get before he called the cb */
	    memset(str, 0, FILE_READ_SIZE);
	    if(file_size - cmd_file_offset < FILE_READ_SIZE)
	    {
		file_read_size = file_size - cmd_file_offset;
	    }
	    printf(SIM_PREFIX_CMD "going to read from the command file %d bytes\n",file_read_size);
	    /* AKATZ need to keep out param - how much read... */
	    fread(str, file_read_size,1, p_cmd_file);
	    
	    p_del_begin_data = strchr(str,'#'); /* */
	    if (p_del_begin_data == NULL)
	    {
		printf(SIM_PREFIX_CMD "p_del_begin_data is null\n");
		break;
	    }
	    p_del_begin_data++; /* increase it point on the first after the #*/
	    command_packet_offset = atoi(str);
	    p_del_end_data = strchr(p_del_begin_data,'#');
	    if (p_del_end_data == NULL)
	    {
		printf(SIM_PREFIX_CMD "p_del_end_data is null\n");
		break;
	    }

	    command_data_len = p_del_end_data - p_del_begin_data;
	    printf(SIM_PREFIX_CMD "str=%x, p_del_begin_data=%x, p_del_end_data=%x\n", str, p_del_begin_data, p_del_end_data);
	    printf(SIM_PREFIX_CMD "command_packet_offset = %d, command data len = %d, data file offset =%d\n",
			    command_packet_offset, command_data_len, g_read_file_offset);
	    p_del_end_data[0] = '\0';

	    while (command_packet_offset > g_read_file_offset)
	    {
		printf(SIM_PREFIX_CMD "command_packet_offset = %d, g_read_file_offset=%d - go to sleep\n", 
		       command_packet_offset, g_read_file_offset);
		sleep(2);
	    }
	    
	    printf(SIM_PREFIX_CMD "going to send command: %s <end>\n", p_del_begin_data);
	    /* send it to the socket */
	    SocketAPI::sendOverTheNet(socket_fd, p_del_begin_data, command_data_len);
	
	    file_offset_adv = p_del_end_data +1 - str;
	    
	    /* increase in 1 so it point on the first after the #*/
	    cmd_file_offset+= file_offset_adv;
	    printf(SIM_PREFIX_CMD "seek the file to %d, has adv by %d\n", cmd_file_offset, file_offset_adv);
	    fseek (p_cmd_file, cmd_file_offset, SEEK_SET);

	    memset(str, 0, FILE_READ_SIZE);
	    /*    SocketAPI::recvFromNet(socket_fd, str, FILE_READ_SIZE); */

	}/* end of while */

	printf(SIM_PREFIX_CMD "finished to send entire command file, close it\n");
	fclose(p_cmd_file);
    }
    
}



int main()
{

    SocketAPI socketObj(VERTICAL_SERVER_HttpRequestCallback);

    return 0;
}
