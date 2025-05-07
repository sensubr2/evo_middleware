class RF4CEDebugLogs
{
public:
    RF4CEDebugLogs();

    virtual void print(char * funName, uint32_t lineNo, char * debugMsg) = 0;
};


class MWPrintLogs : public RF4CEDebugLogs
{
public:
    MWPrintLogs();

    virtual void print(char * funName, uint32_t lineNo, char * debugMsg);
};

