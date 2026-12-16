#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "Basedlib/Class.hpp"

#ifdef __WIN32
#include "Basedline/Winwrap.hpp"
#endif

#include "Basedline/ScreenBuf.hpp"
#include "Basedline/TTYConf.hpp"

#include "Defs.hpp"

namespace Basedline {

class Console {
	TTYConf ttyConf;
	ScreenBuf screenBuf;

	tsize_t _width = 0;

#ifdef __WIN32
	PReadConsoleInputExW ReadConsoleInputExW;
#endif

public:
	void write (std::string_view str);
	void flush ();

	std::span<uint8_t> read (std::span<uint8_t> dst);

	void update_width ();
	tsize_t width () const noexcept { return _width; }

	Console ();

	BASED_CLASS_NO_COPY_MOVE (Console);
};

}
