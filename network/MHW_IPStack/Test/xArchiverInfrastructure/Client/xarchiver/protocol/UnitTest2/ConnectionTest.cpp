#include <stdafx.h>

#include "messaging.h"
#include "msgformat.h"

using namespace xArchiver;
using namespace bmock;

struct connection_tester {
	connection_tester() {
		FD_ZERO(&readfds);
		FD_SET(socketFD2, &readfds);
		FD_ZERO(&emptyfds);
	}

	static const char remoteIP[];
	static const unsigned long remoteIPNet = 0x4030201;
	static const unsigned short remotePort = 0x506;
	static const unsigned short remotePortNet = 0x605;

	static const unsigned short localPort = 0x708;
	static const unsigned short localPortNet = 0x807;
	
	static const char ackData[];
	static const unsigned int socketFD = 1;
	static const unsigned int socketFD2 = 2;
	static const unsigned int maxFD = 2;
	static const sockaddr_in EXPECTED_SA;
	static const sockaddr_in EXPECTED_LOCAL_SA;

	static const tSessionID SESSION_ID = 0x1020304;
	static const tSessionID SESSION_ID_NET = 0x4030201;

	static const char sessionStartData[];

	static fd_set readfds;
	static fd_set emptyfds;
	static struct timeval tv;

	static unsigned long blockMode;
};

const char connection_tester::remoteIP[] = "1.2.3.4";
const char connection_tester::ackData[]= { 0x0, 0x1, 0x2, 0x3, 0x4, 0x0, 0x0, 0x0, 0x0 };
const char connection_tester::sessionStartData[] = { 0x2, 0x12, 0x34, 0x56, 0x78, 0xEE, 0xFF };

const sockaddr_in connection_tester::EXPECTED_SA = { 
	AF_INET, 
	remotePortNet, 
	{1, 2, 3, 4}, 
	{ 0, 0, 0, 0, 0, 0, 0, 0 }
};

const sockaddr_in connection_tester::EXPECTED_LOCAL_SA = { 
	AF_INET, 
	localPortNet, 
	{0, 0, 0, 0}, 
	{ 0, 0, 0, 0, 0, 0, 0, 0 }
};

fd_set connection_tester::readfds;
fd_set connection_tester::emptyfds;

timeval connection_tester::tv = {0, 100000};

unsigned long connection_tester::blockMode = 1;

BMOCK_TEST(connection_tester, testConnection_Send_Ok) {
	BMOCK_EXPECT_RETURN(socketFD, socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP));
	BMOCK_EXPECT_RETURN(remotePortNet, htons(remotePort));
	BMOCK_EXPECT_RETURN(remoteIPNet, inet_addr(remoteIP));
	BMOCK_EXPECT_RETURN(0, connect(socketFD, (const sockaddr*)&EXPECTED_SA, sizeof(struct sockaddr)));

	//BMOCK_EXPECT_RETURN(socketFD2, socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP));
	//BMOCK_EXPECT_RETURN(0, ioctlsocket(socketFD2, FIONBIO, &blockMode));
	//BMOCK_EXPECT_RETURN((unsigned short)0, htons(0));
	//BMOCK_EXPECT_RETURN(0, bind(socketFD2, (const sockaddr*)&EXPECTED_LOCAL_SA, sizeof(struct sockaddr)));

	BMOCK_EXPECT_RETURN(SESSION_ID_NET,htonl(SESSION_ID));
	BMOCK_EXPECT_RETURN((unsigned short)0,htons(0));
	BMOCK_EXPECT_RETURN((unsigned short)0,htons(0));
	BMOCK_EXPECT_RETURN((int)sizeof(ackData), send(socketFD, ackData, sizeof(ackData), 0));
	//BMOCK_EXPECT_RETURN(0,closesocket(socketFD2));
	BMOCK_EXPECT_RETURN(0,closesocket(socketFD));

	BMOCK_REPLAY;
	ConnPoint localPt(NULL, 0);
	ConnPoint remotePt(remoteIP, remotePort);
	Connection* pCon;
	BOOST_CHECK_NO_THROW(pCon = new Connection(localPt, remotePt, NULL));

	Message msgAck(SESSION_ID, MSG_ACK);
	bool sendStatus;
	BOOST_CHECK_NO_THROW(sendStatus = pCon->sendMessage(msgAck));
	BOOST_CHECK(sendStatus);

	BOOST_CHECK_NO_THROW(delete pCon);
	BMOCK_VERIFY;
}


BMOCK_TEST(connection_tester, testConnection_Send_NoSocket) {
	BMOCK_EXPECT_RETURN((unsigned int)-1, socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP));
	BMOCK_EXPECT_RETURN((unsigned int)-1, socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP));

	BMOCK_REPLAY;
	ConnPoint localPt(NULL, localPort);
	ConnPoint remotePt(remoteIP, remotePort);
	Connection* pCon;
	BOOST_CHECK_NO_THROW(pCon = new Connection(localPt, remotePt, NULL));

	Message msgAck(SESSION_ID, MSG_ACK);
	bool sendStatus;
	BOOST_CHECK_NO_THROW(sendStatus = pCon->sendMessage(msgAck));
	BOOST_CHECK(!sendStatus);

	BOOST_CHECK_NO_THROW(delete pCon);
	BMOCK_VERIFY;
}

BMOCK_TEST(connection_tester, testConnection_Send_NoConnect) {
	BMOCK_EXPECT_RETURN(socketFD, socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP));	
	BMOCK_EXPECT_RETURN(remotePortNet, htons(remotePort));
	BMOCK_EXPECT_RETURN(remoteIPNet, inet_addr(remoteIP));
	BMOCK_EXPECT_RETURN(1, connect(socketFD, (const sockaddr*)&EXPECTED_SA, sizeof(struct sockaddr)));

	BMOCK_EXPECT_RETURN(0,closesocket(socketFD));

	BMOCK_REPLAY;
	ConnPoint localPt(NULL, 0);
	ConnPoint remotePt(remoteIP, remotePort);
	Connection* pCon;
	BOOST_CHECK_NO_THROW(pCon = new Connection(localPt, remotePt, NULL));

	Message msgAck(SESSION_ID, MSG_ACK);
	bool sendStatus;
	BOOST_CHECK_NO_THROW(sendStatus = pCon->sendMessage(msgAck));
	BOOST_CHECK(!sendStatus);

	BOOST_CHECK_NO_THROW(delete pCon);
	BMOCK_VERIFY;
}


class TestListener: public MessageHandler {
public:
	TestListener(Messaging& m) : m_(m) {}
	virtual void handle(Message& msg) {
		m_.stop();
	}
private:
	Messaging& m_;
};

BMOCK_TEST(connection_tester, testMessaging_run_OK) {
	timeval t;

	BMOCK_EXPECT_RETURN(socketFD2, socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP));
	BMOCK_EXPECT_RETURN(0, ioctlsocket(socketFD2, FIONBIO, &blockMode));
	BMOCK_EXPECT_RETURN((unsigned short)localPortNet, htons(localPort));
	BMOCK_EXPECT_RETURN(1, bind(socketFD2, (const sockaddr*)&EXPECTED_LOCAL_SA, sizeof(struct sockaddr)));

	BMOCK_EXPECT_RETURN((int)-1, recv(socketFD2, bmock::out_raw_mem(sessionStartData, sizeof(sessionStartData)), MAX_MESSAGE_SIZE, 0));
	BMOCK_EXPECT_RETURN((int)WSAEWOULDBLOCK, WSAGetLastError());
	BMOCK_EXPECT_RETURN((int)sizeof(sessionStartData), recv(socketFD2, bmock::out_raw_mem(sessionStartData, sizeof(sessionStartData)), MAX_MESSAGE_SIZE, 0));
	BMOCK_EXPECT_RETURN((unsigned long)0x12345678,ntohl(0x78563412));
	BMOCK_EXPECT_RETURN((unsigned short)0xEEFF,ntohs(0xFFEE));
	BMOCK_EXPECT_RETURN(0,closesocket(socketFD2));

	BMOCK_REPLAY;

	Messaging* pMessaging;
	BOOST_CHECK_NO_THROW(pMessaging = new Messaging());

	ConnPoint localPt(NULL, localPort);
	ConnPoint remotePt(NULL, 0);
	TestListener listener(*pMessaging);

	Connection* pCon = new Connection(localPt, remotePt, &listener);
	bool status;
	BOOST_CHECK_NO_THROW(status = pMessaging->add(*pCon));
	BOOST_CHECK(status);

	BOOST_CHECK_NO_THROW(status = pMessaging->run());
	BOOST_CHECK(status);

	BOOST_CHECK_NO_THROW(delete pMessaging);
	BOOST_CHECK_NO_THROW(delete pCon);

	BMOCK_VERIFY;
}



