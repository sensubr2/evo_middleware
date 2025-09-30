// ProtocolProxy.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"

using namespace xArchiver;
using namespace std;

static const char REMOTE_ADDR[]=SERVER_ADDR;
static const unsigned short REMOTE_PORT = SERVER_PORT;
static const unsigned short LOCAL_PORT = REMOTE_PORT;

static void error(const char* msg) {
	cerr << msg << endl << WSAGetLastError() << endl;
	WSACleanup();
	exit(1);
}

class Forwarder: public MessageHandler {
public:
	Forwarder(Connection& c) : con_(c) {
	}

	virtual void handle(Message& msg) {
		con_.sendMessage(msg);
	}

protected:
	Connection& con_;
};

int _tmain(int argc, _TCHAR* argv[])
{
	WSADATA wsaData;
	if (NO_ERROR  != WSAStartup( MAKEWORD(2,2), &wsaData ))
		error("WSAStartup(): error");

	{
		ConnPoint localCP1(NULL, LOCAL_PORT);
		ConnPoint remoteCP1(REMOTE_ADDR, REMOTE_PORT);
		Connection conn1(localCP1, remoteCP1, NULL);

		Forwarder fwd(conn1);

		conn1.setMessageHandler(&fwd);

		Messaging messaging;
		if (!messaging.add(conn1))
			error("error adding connection 1");		

		if (!messaging.run())
			error("run() error");
	}

	WSACleanup();
	return 0;
}

