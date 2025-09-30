#include "stdafx.h"

#include "upRequestController.h"
#include "uploadModel.h"

using namespace xArchiver;

class ReadyState;
class SentState;

class ReadyState : public MessageState {
public:
	static ReadyState& getInstance() {
		static ReadyState instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	ReadyState() {}
	ReadyState(const ReadyState&) {}
};

class SentState : public MessageState {
public:
	static SentState& getInstance() {
		static SentState instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	SentState() {}
	SentState(const SentState&) {}
};


static void processTrigger(Message& msg, UploadModel& m) {
	const unsigned char* localFolder;
	msg.getStringProp(PROP_LOCAL_FOLDER, localFolder);
	m.setLocalFolder(localFolder);

	unsigned long catalogHandle;
	msg.getULongProp(PROP_CATALOG_HANDLE, catalogHandle);

	unsigned short programHandle;
	msg.getUShortProp(PROP_PROGRAM_HANDLE, programHandle);

	m.setActiveEntry(catalogHandle, programHandle);
}

void ReadyState::handle(Message& msg, MessageSM& sm) {
	//TODO: error handling
	UploadRequestController& upSM = (UploadRequestController&)sm;
	switch (msg.getOpCode()) {
		case MSG_UPLOAD_TRIGGER:
			processTrigger(msg, upSM.getModel());
			upSM.getModel().setOperation(OP_UPLOAD);
			msg.setSessionID(upSM.getModel().getClientID());
			upSM.getView().sendUploadRequest(msg);
			setState(sm, SentState::getInstance());
			break;
		case MSG_DOWNLOAD_TRIGGER:
			processTrigger(msg, upSM.getModel());
			upSM.getModel().setOperation(OP_DOWNLOAD);
			msg.setSessionID(upSM.getModel().getClientID());
			upSM.getView().sendDownloadRequest(msg);
			setState(sm, SentState::getInstance());
			break;

	}
}

void SentState::handle(Message& msg, MessageSM& sm) {
	UploadRequestController& upSM = (UploadRequestController&)sm;
	switch (msg.getOpCode()) {
		case MSG_SESSION_START:
			upSM.getModel().setSessionID(msg.getSessionID());
			upSM.getView().sendSessionStartAck();
			setState(sm, ReadyState::getInstance());
			break;
	}
}

UploadRequestController::UploadRequestController(UploadModel& model, UploadView& view) : 
XarchiverController(ReadyState::getInstance(), model, view)
{	
}
