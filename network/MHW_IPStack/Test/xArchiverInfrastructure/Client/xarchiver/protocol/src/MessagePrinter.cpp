#include "stdafx.h"

using namespace xArchiver;


template<class Key, class Value, int Size>
static void printPropertyBag(char*& buff, PropertyBag<Key, Value, Size>& propBag) {
	PropertyBag<Key, Value, Size>::Iterator it(propBag);
	Key k;
	Value v;
	while(it.nextProperty(k,v)) {
		int c = sprintf(buff, "\t(%d, %d)\n", k, v);
		buff += c;
	}
}

template<class Key, int Size>
static void printPropertyBag(char*& buff, PropertyBag<Key, const unsigned char*, Size>& propBag) {
	PropertyBag<Key, const unsigned char*, Size>::Iterator it(propBag);
	Key k;
	const unsigned char* v;
	while(it.nextProperty(k,v)) {
		int c = sprintf(buff, "\t(%d, %s)\n", k, v);
		buff += c;
	}
}


void MessagePrinter::printMessage(char* buff, int buffLen, Message& m) {
	int c = sprintf(buff, "{ opcode=%d, session=%d\n", m.opCode_, m.session_);
	buff += c;
	printPropertyBag(buff, m.shortPBag_);
	printPropertyBag(buff, m.longPBag_);
	printPropertyBag(buff, m.strPBag_);
	sprintf(buff, "}");
}
