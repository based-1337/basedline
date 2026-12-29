#pragma once

#include <cstdio>
#include <string>
#include <string_view>

#include "Basedline/Defs.hpp"

namespace Basedline {

class ScreenBuf {
	const std::size_t defaultSize = 1024;
	const std::size_t maxSize = 16 * defaultSize;
	std::string buf;

	Stream stream = stdout;

public:
	void push (std::string_view val, Stream targetStream);
	void flush ();
	ScreenBuf ();
};

}
