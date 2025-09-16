#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#include "TransferAdapter.hpp"

using namespace NDS_NS;

TransferAdapter::TransferAdapter() : listener_(0) {}
TransferAdapter::TransferAdapter(const TransferAdapter&) {}
TransferAdapter& TransferAdapter::operator= (const TransferAdapter&) {
	return *this;
}

TransferAdapter* TransferAdapter::getInstance() {
	static TransferAdapter i;
	return &i;
}

void TransferAdapter::registry(char* url, TransferListener* listener) {
	listener_ = listener;
}

void TransferAdapter::unregistry(char* url) {
	listener_ = 0;
}

void TransferAdapter::progress(char* url, CT_size_t byteCount) {
	if (listener_) listener_->progress(byteCount);
}

void TransferAdapter::complete(char* url, CT_size_t byteCount) {
	if (listener_) listener_->complete(byteCount);
}

void TransferAdapter::failure(char* url, CT_size_t byteCount, int reason) {
	if (listener_) listener_->failure(byteCount, reason);
}
