#include "Basedline/Console.hpp"

#include <cstdio>

#ifdef __WIN32
#include <span>
#include <io.h>
#else
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

#include "Debug.hpp"
#include "Error.hpp"
#include "VtCommand.hpp"

namespace Basedline {

void Console::write (std::string_view str, Stream stream) {
	screenBuf.push (str, stream);
}

void Console::flush () {
	screenBuf.flush();
}

#ifdef __WIN32

ByteSpan Console::read_console (ByteSpan dst) {
	const DWORD readSize = dst.size() / 4;
	INPUT_RECORD inputRec[readSize];
	WCHAR inputUTF16[readSize];
	DWORD inputCount;

	if (!ReadConsoleInputExW (conConf.stdinConf->handle, inputRec, readSize, &inputCount, CONSOLE_READ_NOWAIT))
		throw bl_error ("ReadConsoleInputExW failed");
	if (inputCount == 0) return {};
	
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
}

ByteSpan Console::read_stream (ByteSpan dst) {
	const InputConf& input = conConf.stdinConf.value();
	DWORD readSize = dst.size();

	if (input.type == FILE_TYPE_CHAR) [[unlikely]] {
		// Non-interactive console (NUL or both output streams redirected)
		eof = true;
		return {};
	}

	if (input.type == FILE_TYPE_PIPE) {
		DWORD availableSize = 0;
		if (!PeekNamedPipe (input.handle, nullptr, 0, nullptr, &availableSize, nullptr)) {
			const DWORD err = GetLastError();
			if (err == ERROR_BROKEN_PIPE) {
				eof = true;
				return {};
			}
			throw bl_error (err, "PeekNamedPipe failed");
		}
		if (!availableSize) return {};
		readSize = std::min (availableSize, readSize);
	}

	DWORD n = 0;
	if (!ReadFile (input.handle, dst.data(), readSize, &n, nullptr)) {
		const DWORD err = GetLastError();
		if (err == ERROR_BROKEN_PIPE) {
			eof = true;
			return {};
		}
		throw bl_error (err, "ReadFile failed");
	}

	if (!n && input.type != FILE_TYPE_PIPE)
		eof = true;

	return dst.first (n);
}

#else

bool Console::poll_input () {
	struct pollfd pfd = { .fd = STDIN_FILENO, .events = POLLIN, .revents = 0 };
	const int rc = poll (&pfd, 1, 0);
	if (rc == 0) return false;

	if (rc < 0) [[unlikely]] {
		if (errno == EINTR) return false;
		throw bl_error ("poll() failed for stdin");
	}
	
	if (pfd.revents & POLLERR) [[unlikely]]
		throw bl_error (EIO, "Received POLLERR for stdin");

	if (pfd.revents & POLLNVAL) [[unlikely]]
		throw bl_error (EBADF, "Invalid stdin");
	
	return (pfd.revents & (POLLIN | POLLHUP));
}

#endif

ByteSpan Console::read (ByteSpan dst) {
	if (!conConf.stdinConf || eof || dst.empty()) [[unlikely]] return {};

#ifdef __WIN32
	if (interactive()) return read_console (dst);
	return read_stream (dst);
#else
	if (!interactive() && !poll_input()) return {};

	const ssize_t n = ::read (STDIN_FILENO, dst.data(), dst.size());
	if (n < 0) [[unlikely]] {
		if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) return {};
		throw bl_error ("read() failed for stdin");
	}
	if (!interactive() && n == 0) eof = true;

	return dst.first (static_cast<std::size_t> (n));
#endif
}

bool Console::update_width () {
	if (!interactive()) [[unlikely]] return false;

#ifndef __WIN32
	resizePending |= conConf.stdinConf->consume_resize();
#endif

	if (!resizePending) [[likely]] return false;
	resizePending = false;
	tsize_t widthOld = _width;

#ifdef __WIN32
	HANDLE hDisplayIn = conConf.output_conf (conConf.stdinConf->displayStream).handle;
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	if (!GetConsoleScreenBufferInfo (hDisplayIn, &csbi)) [[unlikely]]
		throw bl_error ("Can't get CSBI");
	_width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
#else
	winsize ws;
	if (ioctl (fileno (conConf.stdinConf->displayStream), TIOCGWINSZ, &ws) == -1)
		throw bl_error ("Can't get TIOCGWINSZ");
	_width = ws.ws_col;
#endif

	return _width != widthOld;
}

Console::Console (const Config& config) : conConf (config) {
	if (!interactive()) return;

#ifdef __WIN32
	ReadConsoleInputExW = GetPReadConsoleInputExW();
	if (!ReadConsoleInputExW)
		throw bl_error ("ReadConsoleInputExW not supported");
#endif

	resizePending = true;
	update_width();
}

}
