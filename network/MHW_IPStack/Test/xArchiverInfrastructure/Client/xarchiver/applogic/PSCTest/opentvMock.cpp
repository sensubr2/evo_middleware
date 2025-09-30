#include "stdafx.h"

namespace std {
	
	ostream& operator<<(ostream& o, const optv_message& msg) {
		o << msg.oclass << " " << msg.type << " " << (int)msg.info.c[0];
		return o;
	}
}


BMOCK_FUNCTION(int, app_post_message, 1, (IN(const optv_message*, msg )));



