#include "Basedline/Console.hpp"

#include <stdexcept>

#ifdef __WIN32
#include <io.h>
#else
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

std::span<uint8_t> Console::read (std::span<uint8_t> dst) {
#ifdef __WIN32
	const int readSize = dst.size() / 4;
	INPUT_RECORD inputRec[readSize];
	WCHAR inputUTF16[readSize];
	DWORD inputCount;

	if (!ReadConsoleInputExW (ttyConf.inputConf.hIn, inputRec, readSize, &inputCount, CONSOLE_READ_NOWAIT) || inputCount == 0)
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

			case WINDOW_BUFFER_SIZE_EVENT: break; //TODO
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

Console::Console () {
#ifdef __WIN32
	ReadConsoleInputExW = GetPReadConsoleInputExW();
	if (!ReadConsoleInputExW)
		throw std::runtime_error ("ReadConsoleInputExW not supported");
#endif
}

}
