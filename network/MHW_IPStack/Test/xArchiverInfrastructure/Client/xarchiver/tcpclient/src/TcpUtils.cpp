#include "time.h"
#include "stdafx.h"

using namespace xArchiver;

//#ifndef _WIN32
	//extern unsigned long o_date_get(void); //For measuring time in STB
//#endif

bool TcpUtility::ReceiveCommand(char *buffer,int bufferSize,int socketDescriptor)
{
	int bytesReceived = 0;

	while(bytesReceived < bufferSize)
	{
		bytesReceived += recv(socketDescriptor,buffer,bufferSize - bytesReceived,0);
		if (bytesReceived < 0)
		{
			o_printf("Error while receiving\n");
			return false;
		}		
	}	
	return true;
}

void TcpUtility::SendCommand(const char * command,int socketDescriptor)
{
	char sendBuff[COMMAND_PACKET_SIZE];	

	InitCommand(command,strlen(command),sendBuff,COMMAND_PACKET_SIZE);
	Send(socketDescriptor, sendBuff,COMMAND_PACKET_SIZE);	
}
int TcpUtility::counter_ = 0;

bool TcpUtility::Send(int socketDescriptor, char* buffer,int bufferSize)
{	
	int bytesSent = 0;
	int bytesSentSum = 0;

	while(bytesSentSum < bufferSize)
	{
		bytesSent = send(socketDescriptor,buffer,bufferSize - bytesSentSum,0);		

		//o_printf("bytes sent:%d\n",bytesSent);
		//X_NDS_OS_Time_Delay (100);
		
		if (bytesSent < 0)
		{
			o_printf("Error while sending. bytes sent:%d\n");
			o_printf("socket:%d, num of bytes to send:%d\n",socketDescriptor,bufferSize-bytesSentSum);			

			counter_++;

			if(counter_ <= 5)
			{
				#ifndef _WIN32
					X_NDS_OS_Time_Delay (10000);
				#endif
				o_printf("Trying to send again...\n");
				Send(socketDescriptor, buffer, bufferSize);
			}
			else
			{
				return false;
			}
		}
		bytesSentSum += bytesSent;
	}	
	return true;
}

//Inits command packet.
void TcpUtility::InitCommand(const char * command,int cmdLen,char * commandBuff, int buffLen)
{
	/*memcpy(commandBuff,command,cmdLen);
	memcpy(commandBuff+cmdLen," ",buffLen-cmdLen);*/
	int i;
	for(i=0;i<cmdLen;i++)
		commandBuff[i]=command[i];
	for(;i<buffLen;i++)
		commandBuff[i]='\0';
}
/*
Params:
sendBuffer - the buffer to send
bufferLen - length of sendBuffer
socketDescriptor  - Connection socket
*/
int TcpUtility::SendDataHelper(char* sendBuffer,int bufferLen,int socketDescriptor)
{
	o_printf_debug("Preparing to send data packet...\n");
	o_printf_debug("Bytes to be sent: %d\n", bufferLen);
	//If bufferLen > 0 we still have something to send, if not - we reached end of file
	if(bufferLen>0)
	{
		char csize[COMMAND_PACKET_SIZE]; 
		char command[COMMAND_PACKET_SIZE]; //command buffer
	
		//Send packet size
		itoa(bufferLen,csize,10);
		InitCommand(csize,strlen(csize),command,COMMAND_PACKET_SIZE); 
		Send(socketDescriptor,command, COMMAND_PACKET_SIZE); 
		
		//Send data packet
		int result = Send(socketDescriptor,sendBuffer, bufferLen); 

		if(result>0) 
		{
			o_printf_debug("Sent data packet successfully\n");
			return true;
		}
		else
		{
			o_printf("Sent data packet failed\n");
			return false;
		}

	}
	else
	{
		//Send End Transmission packet to server to notify of eof.
		o_printf("Sending end transmition command\n");
		char command[COMMAND_PACKET_SIZE]; 

		InitCommand(END_TRANSMISSION_COMMAND,strlen(END_TRANSMISSION_COMMAND),command,COMMAND_PACKET_SIZE);		
		Send(socketDescriptor,command, COMMAND_PACKET_SIZE);
		return true;
	}
}


/*
ReceiveData 
*/
int TcpUtility::ReceiveData(const char * fileName ,int fileSize,int socketDescriptor)
{
	tFileHandle fh=-2;
	int totalBytesWrote = 0;
	static char cmd[COMMAND_PACKET_SIZE]; // define Command packet buffer
	static char buffer[READ_BUFFER_LENGTH]; //define Data packet buffer
	int counter = 0;
	int percent = 0;

	o_printf("Receiving data...\n");
	//Do while not eof.
	while (true)
	{
		if(!ReceiveCommand(cmd,COMMAND_PACKET_SIZE,socketDescriptor)) //Receive data packet length
			return false;
		//Check if not eof reached
		if(strcmp(cmd,END_TRANSMISSION_COMMAND)==0)
		{
			//close file
			FileUtility::WriteFile("","",0,fh);
			//check we wrote all the file to disk
			if(totalBytesWrote<fileSize)
			{
				o_printf("Error: Total bytes wrote does not match file size expected\n");
				return false;
			}
			o_printf("Finished receiving: %s\n" , fileName);
			return true;

		}
		
		int dataSizeBuffLen= atoi(cmd);

		//o_printf("Received data packet size : %d \n" ,dataSizeBuffLen );		

		//check file was fully received
		if(dataSizeBuffLen == 0 && totalBytesWrote<fileSize)
		{						
			o_printf("Error: Total bytes written does not match file size expected. Total bytes written:%d\n", totalBytesWrote);
			return false;			
		}

		//receive data packet
		if(!ReceiveCommand(buffer, dataSizeBuffLen, socketDescriptor))
			return false;

		//Every thing is ok, write file to disk.
		int bytesWrote = FileUtility::WriteFile(fileName,buffer,dataSizeBuffLen,fh);

		//o_printf("Received data packet (%d bytes)\n",bytesWrote);
		//o_printf("totalBytesWrote (%d bytes)\n",totalBytesWrote);

		//if we wrote to disk (somehow) less bytes then we needed exit (most defenetly error in write to 
		//disk function.
		if(bytesWrote<dataSizeBuffLen)
		{
			o_printf("Wrote less bytes then expected, bytes wrote : %d , bytes expected : %d\n",bytesWrote,dataSizeBuffLen);
			return false;
		}		

		//remember how much bytes we wrote
		totalBytesWrote+=bytesWrote;

		if (counter % 15 == 0)
		{
			percent = (totalBytesWrote *100 ) / fileSize;  

			o_printf("Completed : %d ( %d %%)\n", totalBytesWrote , percent);
		}
		counter++;
	}	
}

bool TcpUtility::SendData(const char* fileName, int fileSize, int socketFd)
{
	if(fileSize == 0)
	{
		o_printf("Error: file size is 0");
		return false;
	}

	//Time measuring
	long startTime = 0;	
	#ifdef _WIN32		
		_time32(&startTime);		
	//#else
	//	startTime = o_date_get();
	//#endif
	o_printf("Start time : %d \n",startTime);
	#endif

	int bytesRead = 0;
	char buff[READ_BUFFER_LENGTH];
	tFileHandle fileHandle = -2;
	int counter = 0;
	int bytesReadSum = 0;
	int percent = 0;
	
	do 
	{
		//Read file		
		bytesRead = FileUtility::ReadFile(fileName,buff,READ_BUFFER_LENGTH,fileHandle);		
		bytesReadSum += bytesRead;

		//o_printf("Sending %d bytes\n",bytesRead);
		if(bytesRead <= 0)
		{
			o_printf("Read %d bytes\n", bytesRead);
		}

		//Send data to server
		if(!SendDataHelper(buff,bytesRead,socketFd))
		{
			o_printf("Sending data function failed!\n");
			return false;
		}
		if (counter % 15 == 0)
		{
			percent = (bytesReadSum *100 ) / fileSize;  

			o_printf("Completed : %d ( %d %%)\n", bytesReadSum , percent);
		}
		counter++;

	} while(bytesRead>0); //Do while not eof*/

	//Time measuring
	long endTime = 0;
	#ifdef _WIN32
		_time32(&endTime);
	//#else
	//	endTime = o_date_get();				
	//#endif
	o_printf("End time : %d seconds\n",endTime);
	o_printf("Total send time : %d seconds\n",endTime - startTime);
	#endif

	o_printf("End of send operation\n");

	return true;
}