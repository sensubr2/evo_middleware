#include "stdafx.h"

#include "MockSerialize.h"


using namespace xArchiver;

static char printBuff[1024];

namespace std {
	ostream& operator<<(ostream& s, const Message& msg) {		
		Message& m = const_cast<Message&>(msg);
		MessagePrinter::printMessage(printBuff, 1024, m);
		return s << printBuff;
	}
}