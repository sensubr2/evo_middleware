#pragma once

namespace xArchiver {

    enum BufferStatus {
        BUFFER_OK,
        BUFFER_EOF
    };

    class BaseBuff {
    public:
        BaseBuff(unsigned char* buff, unsigned int length) :
            buff_(buff), currPos_(buff), endPos_(buff+length) {
        }

        unsigned char* getBuff() {
            return buff_;
        }

        unsigned int getBuffLength() {
            return endPos_ - buff_;
        }

        bool isEOF() {
            return currPos_ >= endPos_;
        }

        unsigned int bytesLeft() {
            return endPos_ - currPos_;
        }

        unsigned int currPos() {
            return currPos_ - buff_;
        }
    protected:
        unsigned char* const buff_;
        unsigned char* currPos_;
        unsigned char* const endPos_;
    };

    class InputBuff : public BaseBuff {
    public:
        InputBuff(unsigned char* buff, unsigned int length) :
            BaseBuff(buff, length) {
        }

        bool getByte(unsigned char& bt);

        bool canRead(unsigned int byteCount) {
            return byteCount <= bytesLeft();
        }
    };

    class OutputBuff : public BaseBuff {
    public:
        OutputBuff(unsigned char* buff, unsigned int length) :
            BaseBuff(buff, length) {
        }

        bool putByte(unsigned char bt);

        bool canWrite(unsigned int byteCount){
            return byteCount <= bytesLeft();
        }
    };

    class BuffReader {
    public:
        BuffReader(InputBuff& buff);
        BufferStatus readUByte(unsigned char &value);
        BufferStatus readUShort(unsigned short &value);
        BufferStatus readULong(unsigned long &value);
        BufferStatus readString(const unsigned char* &value);
        bool isEOF();
    private:
        InputBuff& buff_;
        bool readBytes(unsigned char* buff, unsigned int count);
    };

    class BuffWriter {
    public:
        BuffWriter(OutputBuff& buff);
        BufferStatus writeUByte(unsigned char value);
        BufferStatus writeUShort(unsigned short value);
        BufferStatus writeULong(unsigned long value);
        BufferStatus writeString(const unsigned char* value);
        bool isEOF();
    private:
        OutputBuff& buff_;
        bool writeBytes(const unsigned char* buff, unsigned int count);
    };

};

