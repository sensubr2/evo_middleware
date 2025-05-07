/*
 * loggingFI.h
 *
 * Fluent Interface that attempts to capture the details presented here:
 * http://wikicentral.cisco.com/display/VIDEOSCAPE/Logging+Guidelines+and+Format
 * https://wiki.cisco.com/display/SPVSSPE/Logging%20Guidelines%20and%20Format
 * https://wiki.cisco.com/display/SPVSSPE/IH+Logging+Standards
 *
 *  Created on: Jun 15, 2015
 *      Author: gianelc
 */

#ifndef LOGGINGFI_H_
#define LOGGINGFI_H_

#include <map>
#include <string>
#include <exception>
#include <syslog.h>
#include <climits>

using namespace std;


const std::string empty = std::string();

class LoggingException: public exception
{
public:
	LoggingException(const string & err):errMsg(err){}
	~LoggingException() throw() {}

	virtual const char* what() const throw()
	{
		return errMsg.c_str();
	}

private:
	string errMsg;
};

class LoggingInterface
{
public:
	LoggingInterface();
	LoggingInterface(const string &compName, const string &eName);
	~LoggingInterface();
	void setComponentName(const string &compName);
	void setEventName(const string &eName);

	//--Need APIs for FCID and session ID. What are their formats?
	void setFlowControlID(const string &flowControlID);
	void setStatus(const string &msg, long int statusCode = LONG_MIN);
	void addKeyValue(string key, string value);
	void log(int level, const string &msg = empty) throw(LoggingException *);
private:
	string componentName;
	string eventName;
	string fcid;
	string statusMsg;
	map<string, string> keyValues;
};


class FluentLogger : public LoggingInterface
{
public:
	FluentLogger();
	FluentLogger(const string &compName, const string &eName);
	~FluentLogger();

	FluentLogger &componentName(const string &compName);
	FluentLogger &eventName(const string &eventName);

	//--Need wrappers for FCID and session ID

	FluentLogger &flowControlID(const string &flowControlID);
	FluentLogger &statusCode(const string &msg, long int status_code = LONG_MIN);
	FluentLogger &keyValue(string key, string value);
	FluentLogger &keyValue(string key, int value);
	FluentLogger &keyValue(string key, unsigned int value);
	FluentLogger &keyValue(string key, long int value);

	FluentLogger &genLog(int level, const string &msg = empty) throw(LoggingException *);
	FluentLogger &genMilestone(const string &msg = empty) throw (LoggingException *);
	FluentLogger &genAlert(const string &msg = empty) throw (LoggingException *);
};



#endif /* LOGGINGFI_H_ */
