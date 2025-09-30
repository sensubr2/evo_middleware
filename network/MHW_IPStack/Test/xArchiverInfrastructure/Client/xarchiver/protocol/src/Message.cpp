#include <stdafx.h>
#include "message.h"

using namespace xArchiver;

#ifdef __ghs__

#pragma instantiate PropertyBag<tPropID, unsigned short, Message::MAX_PROP_COUNT>
#pragma instantiate PropertyBag<tPropID, unsigned long, Message::MAX_PROP_COUNT>
#pragma instantiate PropertyBag<tPropID, const unsigned char*, Message::MAX_PROP_COUNT>

#endif

Message::Message(tSessionID session, tOpCode opCode) :
session_(session), opCode_(opCode) {
}

Message::~Message() {
	freeStringProps();
}

tSessionID Message::getSessionID() {
	return session_;
}

void Message::setSessionID(tSessionID sid) {
	session_ = sid;
}

tOpCode Message::getOpCode() {
	return opCode_;
}

void Message::setOpCode(tOpCode oc) {
	opCode_ = oc;
}

bool Message::getUShortProp(tPropID prop, unsigned short& value) {
	return shortPBag_.getProperty(prop, value);
}

bool Message::setUShortProp(tPropID prop, unsigned short value) {
	return shortPBag_.setProperty(prop, value);
}

bool Message::getULongProp(tPropID prop, unsigned long& value) {
	return longPBag_.getProperty(prop, value);
}

bool Message::setULongProp(tPropID prop, unsigned long value) {
	return longPBag_.setProperty(prop, value);
}

bool Message::getStringProp(tPropID prop, const unsigned char*& value) {
	return strPBag_.getProperty(prop, value);
}

bool Message::setStringProp(tPropID prop, const unsigned char* value) {
	return strPBag_.setProperty(prop, value);
}

void Message::clear() {
	shortPBag_.clear();
	longPBag_.clear();
	freeStringProps();
	strPBag_.clear();
}

void Message::freeStringProps() {
	tStringPropBag::Iterator it(strPBag_);
	tPropID propID;
	const unsigned char* value;
		
	while(it.nextProperty(propID, value)) {
		delete[] value;
	}
}


unsigned char* Message::strDuplicate(const unsigned char* s) {
	unsigned char* res = new unsigned char[strlen((char*)s)+1];
	strcpy((char*)res, (char*)s);
	return res;
}


