#ifndef _INCLUDE_XTVFSADAPTER_HPP_
#define _INCLUDE_XTVFSADAPTER_HPP_

namespace NDS_NS {

	class XTVFSAdapter {
	public:
		static bool readFileToBuffer(char* path, char* buff, unsigned int length);
		static bool deleteFile(char* path);
	};
}

#endif /* _INCLUDE_XTVFSADAPTER_HPP_ */
