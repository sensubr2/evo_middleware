#pragma once

#include "propbag.h"
#include "message.h"

namespace xArchiver {

	class Connection;

	class ConnPoint {
	public:
		ConnPoint();
		ConnPoint(const char* ipAddr, unsigned short port);
		void writeSockAddr(void* sockaddr);
		unsigned short getPort();
	private:
		void setAddr(const char* ipAddr, unsigned short port);
		char addr_[20];
		unsigned short port_;
	};

	 
	class Messaging {
	public:
		bool add(Connection& conn);
		bool run();
		void stop();
		static const int MAX_CONNECTIONS = 10;
		static const int INTERVAL_MILLISEC = 100;
	private:
		bool running_;
		typedef PropertyBag<int, Connection*, MAX_CONNECTIONS> tConnectionBag;
		tConnectionBag connBag_;
		static bool processMessage(unsigned char* buff, int buflen, Connection& conn);
	};


	class MessageHandler {
	public:
		virtual ~MessageHandler() {}
		virtual void handle(Message& msg) = 0;
	};

	class Connection {
	public:
		Connection(const ConnPoint& localPt, const ConnPoint& remotePt, MessageHandler* handler);
		~Connection();
		bool sendMessage(Message& msg);
		bool handleMessage(Message& msg);
		void setMessageHandler(MessageHandler* handler);
		int getInSocket();

		static int createUdpSocket();
		static int createAsyncUdpSocket();

	private:
		Connection(const Connection& other);
		Connection& operator=(const Connection& other);
		ConnPoint local_;
		ConnPoint remote_;
		MessageHandler* handler_;

		int insockfd_;
		int outsockfd_;
		bool connected_;
		bool bound_;
	};


};
