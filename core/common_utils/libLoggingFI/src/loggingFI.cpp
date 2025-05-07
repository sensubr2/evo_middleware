/*
 * LoggingFI.cpp
 *
 *  Created on: Jun 15, 2015
 *      Author: gianelc
 */

#include "loggingFI.h"
#include <iostream>
#include <sstream>

LoggingInterface::LoggingInterface():
componentName(empty),
eventName(empty),
fcid(empty),
statusMsg(empty)
{

}

LoggingInterface::LoggingInterface(const string &compName, const string &eName):
componentName(compName),
eventName(eName),
fcid(empty),
statusMsg(empty)
{

}

LoggingInterface::~LoggingInterface()
{

}

void LoggingInterface::setComponentName(const string & compName)
{
	componentName = compName;
}

void LoggingInterface::setEventName(const string & eName)
{
	eventName = eName;
}

void LoggingInterface::setFlowControlID(const string &flowControlID)
{
	fcid = flowControlID;
}

void LoggingInterface::setStatus(const string &msg, long int status_code)
{
	string temp;
	if (status_code != LONG_MIN)
	{//--If status code is not the default value, then append it to the message
		temp.
			append(msg).
			append(" (").
			append(static_cast<ostringstream*>( &(ostringstream() << status_code) )->str()).
			append(")");
	}
	else temp.append(msg);

	if (temp.find_first_of("\t\n ") != std::string::npos)
		statusMsg.append("\"").append(temp).append("\"");
	else
		statusMsg = temp;
}

void LoggingInterface::addKeyValue(string key, string value)
{
	if (value.find_first_of("\t\n ") != std::string::npos)
	{
		string temp;
		temp.append("\"").append(value).append("\"");
		keyValues.insert(std::pair<string, string>(key,temp));
	}
	else keyValues.insert(std::pair<string, string>(key,value));
}

void LoggingInterface::log(int logLevel, const string &msg) throw(LoggingException *)
{
	if (!componentName.empty() && !eventName.empty() && !statusMsg.empty())
	{
		string logMsg("");
		logMsg.
			append(componentName).append(",").
			append(eventName).append(",");

		if (!fcid.empty())
		{
			logMsg.append("FCID=").append(fcid).append(",");
		}

		logMsg.
			append("Status=").
			append(statusMsg);

		//--TODO SessionID should be added to the log here

		if (keyValues.size() > 0)
		{
			string keyValuePairs("");
			for (map<string,string>::iterator it=keyValues.begin(); it!=keyValues.end(); ++it)
			{
				string pair(",");
				pair.append(it->first).append("=").append(it->second);
				keyValuePairs.append(pair);
			}

			logMsg.append(keyValuePairs);

			//--Need to clean out the map for reuse
			keyValues.clear();
		}

		if (!msg.empty())
		{
			//--If whitespace in message, then wrap with ""
			if (msg.find_first_of("\t\n ") != std::string::npos)
				logMsg.append(",").append("msg=\"").append(msg).append("\"");
			else
				logMsg.append(",").append("msg=").append(msg);
		}

		syslog(logLevel,"%s",logMsg.c_str());
	}
	else //Missing componentName or eventName
	{
		throw new LoggingException("Missing componentName or eventName or Status");
	}
}


FluentLogger::FluentLogger():
LoggingInterface()
{

}

FluentLogger::FluentLogger(const string &compName, const string &eName):
LoggingInterface(compName,eName)
{

}

FluentLogger::~FluentLogger()
{

}

FluentLogger & FluentLogger::componentName(const string & compName)
{
	setComponentName(compName);
	return *this;
}

FluentLogger & FluentLogger::eventName(const string & eventName)
{
	setEventName(eventName);
	return *this;
}

FluentLogger & FluentLogger::flowControlID(const string &flowControlID)
{
	setFlowControlID(flowControlID);
	return *this;
}

FluentLogger & FluentLogger::statusCode(const string &msg, long int statusCode)
{
	setStatus(msg,statusCode);
	return *this;
}

FluentLogger & FluentLogger::keyValue(string key, string value)
{
	addKeyValue(key,value);
	return *this;
}

FluentLogger &FluentLogger::keyValue(string key, int value)
{
    addKeyValue(key,static_cast<ostringstream*>( &(ostringstream() << value) )->str());
    return *this;
}

FluentLogger &FluentLogger::keyValue(string key, unsigned int value)
{
    addKeyValue(key,static_cast<ostringstream*>( &(ostringstream() << value) )->str());
    return *this;
}

FluentLogger &FluentLogger::keyValue(string key, long int value)
{
    addKeyValue(key,static_cast<ostringstream*>( &(ostringstream() << value) )->str());
    return *this;
}

FluentLogger & FluentLogger::genLog(int logLevel, const string &msg) throw(LoggingException *)
{
	log(logLevel,msg);
	return *this;
}

FluentLogger &FluentLogger::genMilestone(const string &msg) throw (LoggingException *)
{
	log(LOG_NOTICE,msg);
	return *this;
}

FluentLogger &FluentLogger::genAlert(const string &msg) throw (LoggingException *)
{
	log(LOG_WARNING,msg);
	return *this;
}

