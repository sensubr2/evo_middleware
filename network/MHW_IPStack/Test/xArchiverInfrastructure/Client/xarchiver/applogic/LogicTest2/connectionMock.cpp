#include "stdafx.h"

#include <Messaging.h>
#include "MockSerialize.h"

using namespace xArchiver;


namespace std {

	static void hexdump(ostream& s, const char* buff, int len) {
		s << hex;
		for (int i=0; i<len; i++) {
			s << (int)buff[i] << " ";
		}
		s << dec;
	}

	ostream& operator<<(ostream& s, const ConnPoint& cp) {
		hexdump(s, (const char*)&cp, sizeof(cp));
		return s;
	}
};

//Connection(const ConnPoint& localPt, const ConnPoint& remotePt, MessageHandler* handler);
BMOCK_CONSTRUCTOR(Connection, 3, 
				  (IN(const ConnPoint&,localPt), 
				   IN(const ConnPoint&,remotePt), 
				   IN_PTR(MessageHandler*,handler)));

BMOCK_DESTRUCTOR(Connection);

BMOCK_FUNCTION(bool, Connection::sendMessage, 1, (IN(Message&, msg)));
BMOCK_FUNCTION(int, Connection::createUdpSocket, 0, ());
BMOCK_FUNCTION(int, Connection::createAsyncUdpSocket, 0, ());
