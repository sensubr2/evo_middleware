#include "stdafx.h"


using namespace xArchiver;


UploadView::UploadView(UploadModel* model, Connection* pCon): 
model_(model), pCon_(pCon) {
}

UploadView::~UploadView() {
}

inline bool copyShortProp(Message& dest, Message& src, tPropID prop) {
	unsigned short v;
	bool status = src.getUShortProp(prop, v);
	if (!status) return false;
	return dest.setUShortProp(prop, v);
}

inline bool copyLongProp(Message& dest, Message& src, tPropID prop) {
	unsigned long v;
	bool status = src.getULongProp(prop, v);
	if (!status) return false;
	return dest.setULongProp(prop, v);
}

inline bool copyStringProp(Message& dest, Message& src, tPropID prop) {
	const unsigned char* v;
	bool status = src.getStringProp(prop, v);
	if (!status) return false;
	return dest.setStringProp(prop, Message::strDuplicate(v));
}

void UploadView::setRequestProperties(Message& reqMsg, Message& triggerMsg) {
	copyShortProp(reqMsg, triggerMsg, PROP_CLIENT_REQ); //TODO: generate client req. in model
	copyLongProp(reqMsg, triggerMsg, PROP_NOMINAL_TIME);
	copyShortProp(reqMsg, triggerMsg, PROP_SERVICE_KEY);
	copyShortProp(reqMsg, triggerMsg, PROP_START_GUARD_TIME);
	copyShortProp(reqMsg, triggerMsg, PROP_END_GUARD_TIME);
	copyStringProp(reqMsg, triggerMsg, PROP_REC_TITLE);

	copyShortProp(reqMsg, triggerMsg, PROP_CHUNK_NUM);
	copyShortProp(reqMsg, triggerMsg, PROP_CHUNK_ID);
	copyShortProp(reqMsg, triggerMsg, PROP_CHUNK_COMPLETE);

	unsigned long nominalTime;
	reqMsg.getULongProp(PROP_NOMINAL_TIME, nominalTime);
	unsigned short srvKey;
	reqMsg.getUShortProp(PROP_SERVICE_KEY, srvKey);
	unsigned char contentID[UploadModel::MAX_CONTENT_ID_LENGTH];
	model_->getContentID(srvKey, nominalTime, contentID);
	reqMsg.setStringProp(PROP_CONTENT_ID, Message::strDuplicate(contentID));
}

void UploadView::sendUploadRequest(Message& msg) {
	Message msgUpReq(msg.getSessionID(), MSG_UPLOAD_REQUEST);
	setRequestProperties(msgUpReq, msg);
	msgUpReq.setUShortProp(PROP_CHUNK_NUM, 1);
	msgUpReq.setUShortProp(PROP_CHUNK_ID, 1);
	msgUpReq.setUShortProp(PROP_CHUNK_COMPLETE, 1);
	pCon_->sendMessage(msgUpReq);
}

void UploadView::sendDownloadRequest(Message& msg) {
	Message msgDlReq(msg.getSessionID(), MSG_DOWNLOAD_REQUEST);
	setRequestProperties(msgDlReq, msg);
	pCon_->sendMessage(msgDlReq);
}

void UploadView::sendSessionStartAck() {
	Message msgAck(model_->getSessionID(), MSG_ACK);
	msgAck.setUShortProp(PROP_ACK_OPCODE, MSG_SESSION_START);
	pCon_->sendMessage(msgAck);
}

void UploadView::sendTransferAck(MessageOpCode opcode, unsigned short completionFlag) {
	Message msgAck(model_->getSessionID(), MSG_ACK);
	msgAck.setUShortProp(PROP_ACK_OPCODE, opcode);
	msgAck.setUShortProp(PROP_ACK_DETAILS, completionFlag); 
	pCon_->sendMessage(msgAck);
}

void UploadView::sendChunkUploadAck() {
	sendTransferAck(MSG_UPLOAD_CHUNK, 0);
}

void UploadView::sendChunkDownloadAck() {
	sendTransferAck(MSG_DOWNLOAD_CHUNK, 0);
}

void UploadView::sendMetadataUploadAck() {
	sendTransferAck(MSG_UPLOAD_METADATA, 0);
}

void UploadView::sendMetadataDownloadAck() {
	sendTransferAck(MSG_DOWNLOAD_METADATA, 0);
}


void UploadView::sendChunkUploadCompleteAck() {
	sendTransferAck(MSG_UPLOAD_CHUNK, 1);
}

void UploadView::sendChunkDownloadCompleteAck() {
	sendTransferAck(MSG_DOWNLOAD_CHUNK, 1);
}

void UploadView::sendMetadataUploadCompleteAck() {
	sendTransferAck(MSG_UPLOAD_METADATA, 1);
}

void UploadView::sendMetadataDownloadCompleteAck() {
	sendTransferAck(MSG_DOWNLOAD_METADATA, 1);
}


void UploadView::sendSessionCompleteAck() {
	Message msgAck(model_->getSessionID(), MSG_ACK);
	msgAck.setUShortProp(PROP_ACK_OPCODE, MSG_SESSION_COMPLETE);
	pCon_->sendMessage(msgAck);
}

TransferCompletionListener::TransferCompletionListener(unsigned short targetPort) {
	cpLocal_ = new ConnPoint(NULL, 0);
	cpRemote_ = new ConnPoint("127.0.0.1", targetPort);
	conInt_ = new Connection(*cpLocal_, *cpRemote_, NULL);
}

TransferCompletionListener::~TransferCompletionListener() {
	delete conInt_;
	delete cpRemote_;
	delete cpLocal_;
}

void TransferCompletionListener::notify(UploadModel* source) {
	Message msgUploadAck(source->getSessionID(), MSG_ACK);
	conInt_->sendMessage(msgUploadAck);
}
