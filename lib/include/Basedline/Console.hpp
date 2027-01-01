#pragma once

#include <string_view>

#include "Basedlib/Class.hpp"

#ifdef __WIN32
#include "Basedline/Winwrap.hpp"
#endif

#include "Basedline/Config.hpp"
#include "Basedline/ConsoleConf.hpp"
#include "Basedline/Defs.hpp"
#include "Basedline/ScreenBuf.hpp"

#include "Defs.hpp"

namespace Basedline {

class Console {
	ConsoleConf conConf;
	ScreenBuf screenBuf;

	tsize_t _width = 0;
	bool resizePending = false;

	bool eof = false;

#ifdef __WIN32
	PReadConsoleInputExW ReadConsoleInputExW;
	ByteSpan read_console (ByteSpan dst);
	ByteSpan read_stream (ByteSpan dst);
#else
	bool poll_input (); // Return true if stdin is ready for read(), including EOF
#endif

public:
	void write (std::string_view str, Stream stream);
	// All VT commands must go to the same tty as the input display, regardless of the output message's stream.
	void write_tty (std::string_view str) { write (str, conConf.stdinConf->displayStream); }
	void flush ();

	ByteSpan read (ByteSpan dst);
	bool interactive () const noexcept { return conConf.interactive(); }
	bool affects_input_display (Stream stream) const noexcept { return conConf.affects_input_display (stream); }
	bool input_eof () const noexcept { return eof; }

	bool update_width ();
	tsize_t width () const noexcept { return _width; }
	bool resize_pending () const noexcept { return resizePending; }

	Console (const Config& config);

	BASED_CLASS_NO_COPY_MOVE (Console);
};

}
