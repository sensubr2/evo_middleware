#pragma once
#include <message.h>

namespace xArchiver {

	class MessagePrinter {
	public:
		static void printMessage(char* buff, int buffLen, Message& m);
	private:
		MessagePrinter() {}
		MessagePrinter(const MessagePrinter&) {}
	};

}
