#include "stdafx.h"
#include <assert.h>

#include "messaging.h"
#include "encoding.h"
#include "msgformat.h"


using namespace xArchiver;

#ifdef __ghs__
#pragma instantiate PropertyBag<int, Connection*, Messaging::MAX_CONNECTIONS>
#endif

Connection::Connection(const ConnPoint& localPt, 
					   const ConnPoint& remotePt, 
					   MessageHandler* handler):
local_(localPt), remote_(remotePt), 
handler_(handler), connected_(false), bound_(false),
outsockfd_(-1), insockfd_(-1) {
	sockaddr_in sa;

	if (remote_.getPort()) {
		outsockfd_ = createUdpSocket();
		if (outsockfd_ != -1) {
			remote_.writeSockAddr((void*)&sa);
			if (0 == connect(outsockfd_, (struct sockaddr *)&sa, sizeof(struct sockaddr)))
				connected_ = true;
		}
	}

	if (local_.getPort()) {
		insockfd_ = createAsyncUdpSocket();
		if (insockfd_ != -1) {
			local_.writeSockAddr((void*)&sa);
			if (0 == ::bind(insockfd_, (struct sockaddr *)&sa, sizeof(struct sockaddr)))
				bound_ = true;
		}	
	}
}

Connection::~Connection() {
	if (insockfd_ != -1) closesocket(insockfd_);
	if (outsockfd_ != -1) closesocket(outsockfd_);
}

static char printBuff[1024];

bool Connection::sendMessage(Message& msg) {
	if (!connected_) return false;

	MessagePrinter::printMessage(printBuff, 1024, msg);
	TRACE("\nSending message: ");
	TRACE(printBuff);

	unsigned char buff[MAX_MESSAGE_SIZE];
	
	OutputBuff oBuff(buff, MAX_MESSAGE_SIZE);
	BuffWriter writer(oBuff);

	if (!MessageWriter::writeMessage(msg, writer)) return false;

	int count = send(outsockfd_, (char*)buff, oBuff.currPos(), 0);

	return (oBuff.currPos() == count);
}

bool Connection::handleMessage(Message& msg) {

	MessagePrinter::printMessage(printBuff, 1024, msg);
	TRACE("\nMessage received: ");
	TRACE(printBuff);

	if (!handler_) return false;
	handler_->handle(msg);
	return true;
}

int Connection::getInSocket() {
	return insockfd_;
}

void Connection::setMessageHandler(MessageHandler* handler) {
	handler_ = handler;
}

int Connection::createUdpSocket() {
	return socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP );
}

int Connection::createAsyncUdpSocket() {
	int sock = createUdpSocket();
	if (sock >= 0) {
		unsigned long mode = 1;
		if (0 != ioctlsocket(sock, FIONBIO , &mode)) {
			closesocket(sock);
			sock = -1;
		}
	}
	return sock;
}


bool Messaging::add(Connection& conn) {
	return connBag_.setProperty(conn.getInSocket(), &conn);
}



bool Messaging::processMessage(unsigned char* buff, int buflen, Connection& conn) {
	InputBuff iBuff(buff, buflen);
	BuffReader reader(iBuff);
	Message msg(0, MSG_ERROR);
	if (!MessageReader::readMessage(msg, reader)) return false;
	return conn.handleMessage(msg);
}

bool Messaging::run() {
	char buff[MAX_MESSAGE_SIZE];

	for(running_ = true; running_ ; ) {
		Sleep(INTERVAL_MILLISEC);
		tConnectionBag::Iterator it(connBag_);
		int fd;
		Connection* pConn;
		while(it.nextProperty(fd, pConn)) {
			int length = recv(fd, buff, sizeof(buff), 0);
			if (length < 0) {
				if (isRecvError(length))
					return false;
				else 
					continue;
			} else if (length > 0) 
				if (!processMessage((unsigned char*)buff, length, *pConn)) 
					return false;
		}		
	}

	return true;
}

void Messaging::stop() {
	running_ = false;
}


