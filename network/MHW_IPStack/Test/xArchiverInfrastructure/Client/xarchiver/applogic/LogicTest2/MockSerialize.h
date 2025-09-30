#pragma once

#include <message.h>

namespace std {
	ostream& operator<<(ostream& s, const xArchiver::Message& msg);
}
