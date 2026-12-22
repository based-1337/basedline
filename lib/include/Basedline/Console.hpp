#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "Basedlib/Class.hpp"

#ifdef __WIN32
#include "Basedline/Winwrap.hpp"
#endif

#include "Basedline/ConsoleConf.hpp"
#include "Basedline/ScreenBuf.hpp"

#include "Defs.hpp"

namespace Basedline {

class Console {
	ConsoleConf conf;
	ScreenBuf screenBuf;

	tsize_t _width = 0;
	bool resizePending = false;

#ifdef __WIN32
	PReadConsoleInputExW ReadConsoleInputExW;
#endif

public:
	void write (std::string_view str);
	void flush ();

	ByteSpan read (ByteSpan dst);

	bool update_width ();
	tsize_t width () const noexcept { return _width; }
	bool resize_pending () const noexcept { return resizePending; }

	Console ();

	BASED_CLASS_NO_COPY_MOVE (Console);
};

}
