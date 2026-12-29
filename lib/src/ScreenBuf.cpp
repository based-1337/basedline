#include "Basedline/ScreenBuf.hpp"

namespace Basedline {

void ScreenBuf::push (std::string_view val, Stream targetStream) {
	if (stream != targetStream) [[unlikely]] {
		flush();
		stream = targetStream;
	}

	buf.append (val);
}

void ScreenBuf::flush () {
	if (buf.empty()) [[likely]] return;

	std::fwrite (buf.data(), 1, buf.size(), stream);
	std::fflush (stream);

	buf.clear();
	if (buf.capacity() > maxSize) {
		std::string tmp;
		tmp.reserve (defaultSize);
		buf.swap (tmp);
	}
}

ScreenBuf::ScreenBuf () {
	buf.reserve (defaultSize);
}

}
