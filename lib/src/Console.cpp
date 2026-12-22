#include "Basedline/Console.hpp"

#include <stdexcept>

#ifdef __WIN32
#include <io.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

#include "Debug.hpp"
#include "VtCommand.hpp"

namespace Basedline {

void Console::write (std::string_view str) {
	screenBuf.push (str);
}

void Console::flush () {
	screenBuf.flush();
}

ByteSpan Console::read (ByteSpan dst) {
	if (!conConf.input) [[unlikely]] return {};

#ifdef __WIN32
	const int readSize = dst.size() / 4;
	INPUT_RECORD inputRec[readSize];
	WCHAR inputUTF16[readSize];
	DWORD inputCount;

	if (!ReadConsoleInputExW (conConf.input->hIn, inputRec, readSize, &inputCount, CONSOLE_READ_NOWAIT) || inputCount == 0)
		return {};
	
	int used = 0;
	for (const INPUT_RECORD& rec : std::span (inputRec, inputCount)) {
		switch (rec.EventType) {
			[[likely]]
			case KEY_EVENT: {
				const KEY_EVENT_RECORD& key = rec.Event.KeyEvent;
				const WCHAR& ch = key.uChar.UnicodeChar;

				if (!key.bKeyDown || !ch) break;

				inputUTF16[used++] = ch;
				break;
			}

			case WINDOW_BUFFER_SIZE_EVENT:
				resizePending = true;
				break;

			default: break;
		}
	}
	if (used == 0) return {};

	int len = WideCharToMultiByte (CP_UTF8, 0, inputUTF16, used, reinterpret_cast<LPSTR> (dst.data()), static_cast<int> (dst.size()), nullptr, nullptr);
	return dst.first (len);
#else
	int read = ::read (STDIN_FILENO, dst.data(), dst.size());
	return dst.first (read > 0 ? read : 0);
#endif
}

bool Console::update_width () {
#ifndef __WIN32
	resizePending |= conConf.output.consume_resize();
#endif

	if (!resizePending) [[likely]] return false;
	resizePending = false;
	tsize_t widthOld = _width;

#ifdef __WIN32
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	if (!GetConsoleScreenBufferInfo (conConf.output.hOut, &csbi)) [[unlikely]]
		throw std::runtime_error ("Can't get CSBI");
	_width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
#else
	winsize ws;
	if (ioctl (STDOUT_FILENO, TIOCGWINSZ, &ws) == -1)
		throw std::runtime_error ("Can't get TIOCGWINSZ");
	_width = ws.ws_col;
#endif

	return _width != widthOld;
}

Console::Console (const Config& config) : conConf (config) {
#ifdef __WIN32
	if (config.input) {
		ReadConsoleInputExW = GetPReadConsoleInputExW();
		if (!ReadConsoleInputExW)
			throw std::runtime_error ("ReadConsoleInputExW not supported");
	}
#endif

	if (!conConf.ok()) [[unlikely]]
		throw std::runtime_error ("Console configuration failed");

	if (config.input) {
		resizePending = true;
		update_width();
	}
}

}
