#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE



#include <string.h>
#include "ndsos.hpp"
#include "config.h"

#include "Queue.hpp"
#include "MsgProcessor.hpp"
#include "Task.hpp"
#include "Event.hpp"


using namespace NDS_NS;


/*===========================================================================*/
//TODO: take propBag implementation
MsgProcessor::MsgProcessor() : nextFreeEntry_(0) {
    for (int i = 0; i < MAX_MSG_NUM; i++) {
        opcodeMap_[i].opcode_ = 0;
    }
}

/*===========================================================================*/
bool MsgProcessor::processMsg(char* msg) {
    OpcodeType opcode = msg[0];
	int index = getIndexOf(opcode);
	if (index < 0) return false; //opcode not found
    opcodeMap_[index].event_->call(msg);
    return true;
}

/*===========================================================================*/
bool MsgProcessor::registerEvent(OpcodeType opcode, Event* event) {
    if (nextFreeEntry_ == MAX_MSG_NUM) return false;
    int index = getIndexOf(opcode);
    if (index >= 0) return false; //already exist
    opcodeMap_[nextFreeEntry_].opcode_ = opcode;
    opcodeMap_[nextFreeEntry_++].event_ = event;
    return true;
}

/*===========================================================================*/
int MsgProcessor::getIndexOf(OpcodeType opcode) {
    for (OpcodeType i = 0; i < nextFreeEntry_; i++) {
        if (opcode == opcodeMap_[i].opcode_) {
            return i;
        }
    }
    return -1;
}

