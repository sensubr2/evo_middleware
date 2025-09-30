#pragma once

#include "message.h"
#include "encoding.h"

namespace xArchiver {

    static const unsigned int MAX_MESSAGE_SIZE = 512;

    class MessageWriter {
    public:
        static bool writeMessage(Message& msg, BuffWriter& writer);
    private:
        MessageWriter() {};
        MessageWriter(const MessageWriter&) {};
        static bool writeHeader(Message& msg, BuffWriter& writer);
        static bool writeAck(Message& msg, BuffWriter& writer);
        static bool writeUploadRequest(Message& msg, BuffWriter& writer);
        static bool writeUploadTrigger(Message& msg, BuffWriter& writer);
		static bool writeDownloadRequest(Message& msg, BuffWriter& writer);
		static bool writeDownloadTrigger(Message& msg, BuffWriter& writer);
    };


    class MessageReader {
    public:
        static bool readMessage(Message& msg, BuffReader& reader);
    private:
        MessageReader() {};
        MessageReader(const MessageReader& r) {};
        static bool readHeader(Message& msg, BuffReader& reader);
        static bool readSessionStart(Message& msg, BuffReader& reader);
        static bool readUploadTrigger(Message& msg, BuffReader& reader);
		static bool readDownloadTrigger(Message& msg, BuffReader& reader);
		static bool readUploadChunk(Message& msg, BuffReader& reader);
		static bool readUploadMetadata(Message& msg, BuffReader& reader);
		static bool readDownloadMetadata(Message& msg, BuffReader& reader);
		static bool readDownloadChunk(Message& msg, BuffReader& reader);
        static bool readSessionComplete(Message& msg, BuffReader& reader);
        static bool readAck(Message& msg, BuffReader& reader);
    };


};

