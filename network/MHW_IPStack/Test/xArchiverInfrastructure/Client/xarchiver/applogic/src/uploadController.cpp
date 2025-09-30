#include "stdafx.h"

#include "uploadController.h"
#include "uploadModel.h"

namespace xArchiver {

class Ready4UploadState;
class UploadingState;
class UploadCompleteState;

class Ready4UploadState : public MessageState {
public:
	static Ready4UploadState& getInstance() {
		static Ready4UploadState instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	Ready4UploadState() {}
	Ready4UploadState(const Ready4UploadState&) {}
};


class UploadingChunkState : public MessageState {
public:
	static UploadingChunkState& getInstance() {
		static UploadingChunkState instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	UploadingChunkState() {}
	UploadingChunkState(const UploadingChunkState&) {}
};

class UploadingMetadataState : public MessageState {
public:
	static UploadingMetadataState& getInstance() {
		static UploadingMetadataState instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	UploadingMetadataState() {}
	UploadingMetadataState(const UploadingMetadataState&) {}
};

class MetadataUploadCompleteState : public MessageState {
public:
	static MetadataUploadCompleteState& getInstance() {
		static MetadataUploadCompleteState instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	MetadataUploadCompleteState() {}
	MetadataUploadCompleteState(const MetadataUploadCompleteState&) {}
};


void Ready4UploadState::handle(Message& msg, MessageSM& sm) {
	UploadController& upSM = (UploadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_UPLOAD_CHUNK: 
			upSM.getView().sendChunkUploadAck();
			upSM.getModel().startChunkUpload(msg);
			setState(sm, UploadingChunkState::getInstance());
			break;
		case MSG_UPLOAD_METADATA:
			upSM.getView().sendMetadataUploadAck();
			upSM.getModel().startMetadataUpload(msg);
			setState(sm, UploadingMetadataState::getInstance());
			break;
	}
}


void UploadingChunkState::handle(Message& msg, MessageSM& sm) {
	UploadController& upSM = (UploadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_ACK:
			upSM.getView().sendChunkUploadCompleteAck();
			setState(sm, Ready4UploadState::getInstance());
			break;
	}
}


void UploadingMetadataState::handle(Message& msg, MessageSM& sm) {
	UploadController& upSM = (UploadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_ACK:
			upSM.getView().sendMetadataUploadCompleteAck();
			setState(sm, MetadataUploadCompleteState::getInstance());
			break;
	}
}

void MetadataUploadCompleteState::handle(Message& msg, MessageSM& sm) {
	UploadController& upSM = (UploadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_SESSION_COMPLETE:
			upSM.getView().sendSessionCompleteAck();
			upSM.getModel().setSessionID(0xFFFF);
			upSM.getModel().setPSCStatus(E_ARCH_LOCAL);
			setState(sm, Ready4UploadState::getInstance());
			break;
	}
}


UploadController::UploadController(UploadModel& model, UploadView& view) : 
XarchiverController(Ready4UploadState::getInstance(), model, view) {	
}

}