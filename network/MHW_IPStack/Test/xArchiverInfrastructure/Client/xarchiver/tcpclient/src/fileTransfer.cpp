#include "stdafx.h"
#include "fileTransfer.h"
#include "TcpFileTransfer.h"

using namespace xArchiver;

void testTransferFile()
{
	TcpFileTransfer fileTransfer;

	int res2 = fileTransfer.recieveFile("test2.zip","test3.zip","10.63.14.35",1500 );
	o_printf("recieve file result is : %d\n", res2);

	int res1 = fileTransfer.sendFile("test3.zip","test4.zip","10.63.14.35",1500 );
	o_printf("send file result is : %d\n", res1);

}
