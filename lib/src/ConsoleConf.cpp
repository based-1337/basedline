#include "Basedline/ConsoleConf.hpp"

#include <cstdio>

#ifndef __WIN32
#include <atomic>
#include <unistd.h>
#endif

#include "Error.hpp"

namespace Basedline {

#ifdef __WIN32
InputConf::InputConf (Stream displayStream) {
	handle = GetStdHandle (STD_INPUT_HANDLE);
	if (!handle || handle == INVALID_HANDLE_VALUE)
		throw bl_error ("GetStdHandle for input failed");

	type = GetFileType (handle);
	switch (type) {
		case FILE_TYPE_DISK:
		case FILE_TYPE_PIPE: return;
		case FILE_TYPE_CHAR: break;
		default: throw bl_error ("GetFileType for input failed");
	}

	if (!GetConsoleMode (handle, &modeSave)) {
		const DWORD err = GetLastError();
		if (err == ERROR_INVALID_HANDLE) return; // Character device without console support (e.g. NUL)
		throw bl_error (err, "GetConsoleMode for input failed");
	}

	if (!displayStream) return;
	DWORD mode = ENABLE_WINDOW_INPUT | ENABLE_VIRTUAL_TERMINAL_INPUT;
	if (!SetConsoleMode (handle, mode))
		throw bl_error ("SetConsoleMode for input failed");

	this->displayStream = displayStream;
}

InputConf::~InputConf () {
	if (!interactive()) return;
	if (!SetConsoleMode (handle, modeSave))
		std::fputs ("SetConsoleMode for input restore failed\n", stderr);
}

OutputConf::OutputConf (Stream stream) : stream (stream) {
	handle = GetStdHandle (stream == stdout ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
	if (!handle || handle == INVALID_HANDLE_VALUE)
		throw bl_error ("GetStdHandle for output failed");

	DWORD type = GetFileType (handle);
	switch (type) {
		case FILE_TYPE_DISK:
		case FILE_TYPE_PIPE: return;
		case FILE_TYPE_CHAR: break;
		default: throw bl_error ("GetFileType for output failed");
	}

	if (!GetConsoleMode (handle, &modeSave)) {
		const DWORD err = GetLastError();
		if (err == ERROR_INVALID_HANDLE) return; // Character device without console support (e.g. NUL)
		throw bl_error (err, "GetConsoleMode for output failed");
	}
	tty = true;

	DWORD mode = ENABLE_PROCESSED_OUTPUT | ENABLE_WRAP_AT_EOL_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	if (!SetConsoleMode (handle, mode))
		throw bl_error ("SetConsoleMode for output failed");
}

OutputConf::~OutputConf () {
	if (!tty) return;
	if (!SetConsoleMode (handle, modeSave))
		std::fputs ("SetConsoleMode for output restore failed\n", stderr);
}

#else

static std::atomic_flag widthActual;

static void handle_winch (int) noexcept {
	widthActual.clear (std::memory_order::relaxed);
}

InputConf::InputConf (Stream displayStream) {
	const bool tty = isatty (STDIN_FILENO);
	if (!tty && errno != ENOTTY)
		throw bl_error ("isatty");
	if (!tty || !displayStream)
		return;
	this->displayStream = displayStream;

	if (tcgetattr (STDIN_FILENO, &termiosSave) != 0)
		throw bl_error ("tcgetattr");
	termiosSaved = true;

	termios cfg = termiosSave;
	cfg.c_lflag &= ~(ICANON | ISIG | ECHO);
	cfg.c_iflag &= ~(IXON);
	cfg.c_cc[VMIN] = 0;
	cfg.c_cc[VTIME] = 0;

	if (tcsetattr (STDIN_FILENO, TCSAFLUSH, &cfg) != 0)
		throw bl_error ("tcsetattr");

	struct sigaction sa {};
	sa.sa_handler = handle_winch;
	sa.sa_flags = SA_RESTART;
	sigemptyset (&sa.sa_mask);

	if (sigaction (SIGWINCH, &sa, &winchSave) != 0) {
		const int err = errno;
		tcsetattr (STDIN_FILENO, TCSANOW, &termiosSave);
		throw bl_error (err, "sigaction");
	}
	winchSaved = true;
}

bool InputConf::consume_resize () noexcept {
	return !widthActual.test_and_set (std::memory_order::relaxed);
}

InputConf::~InputConf () {
	if (termiosSaved) {
		if (tcsetattr (STDIN_FILENO, TCSANOW, &termiosSave) != 0)
			std::perror ("tcsetattr");
	}
	
	if (winchSaved) {
		if (sigaction (SIGWINCH, &winchSave, nullptr) != 0)
			std::perror ("sigaction");
	}
}

OutputConf::OutputConf (Stream stream) : stream (stream) {
	tty = isatty (fileno (stream));
	if (!tty && errno != ENOTTY)
		throw bl_error ("isatty");
}

#endif

#ifdef __WIN32
ConsoleConf::~ConsoleConf () {
	if (!cpSave) return;
	if (!SetConsoleOutputCP (cpSave))
		std::fputs ("SetConsoleOutputCP restore failed\n", stderr);
}
#endif

ConsoleConf::ConsoleConf (const Config& config) {
	// Select the input display stream
	if (config.input) {
		const Stream inputDisplayStream = 
			stdoutConf.tty ? stdout :
			stderrConf.tty ? stderr :
							nullptr;
		stdinConf.emplace (inputDisplayStream);

		for (OutputConf* outputConf : {&stdoutConf, &stderrConf})
			outputConf->affectsInputDisplay = interactive() && outputConf->tty;
	}

#ifdef __WIN32
	// Set codepage to UTF8
	if (stdoutConf.tty || stderrConf.tty) {
		if (!(cpSave = GetConsoleOutputCP()))
			throw bl_error ("GetConsoleOutputCP failed");
		if (!SetConsoleOutputCP (CP_UTF8))
			throw bl_error ("SetConsoleOutputCP failed");
	}
#endif
}

}
