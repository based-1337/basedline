#pragma once

#include <cstdio>
#include <string>
#include <string_view>

namespace Basedline {

class ScreenBuf {
	const std::size_t defaultSize = 1024;
	const std::size_t maxSize = 16 * defaultSize;
	std::string buf;

	FILE* stream = stdout;

public:
	void push (std::string_view val, FILE* targetStream);
	void flush ();
	ScreenBuf ();
};

}
