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
	hIn = GetStdHandle (STD_INPUT_HANDLE);
	if (!hIn || hIn == INVALID_HANDLE_VALUE)
		throw bl_error ("GetStdHandle for hIn failed");

	type = GetFileType (hIn);
	switch (type) {
		case FILE_TYPE_DISK:
		case FILE_TYPE_PIPE: return;
		case FILE_TYPE_CHAR: break;
		default: throw bl_error ("GetFileType for hIn failed");
	}

	if (!GetConsoleMode (hIn, &modeSave)) {
		const DWORD err = GetLastError();
		if (err == ERROR_INVALID_HANDLE) return; // Character device without console support (e.g. NUL)
		throw bl_error (static_cast<int> (err), "GetConsoleMode for hIn failed");
	}

	if (!displayStream) return;
	DWORD mode = ENABLE_WINDOW_INPUT | ENABLE_VIRTUAL_TERMINAL_INPUT;
	if (!SetConsoleMode (hIn, mode))
		throw bl_error ("SetConsoleMode for hIn failed");

	this->displayStream = displayStream;
}

InputConf::~InputConf () {
	if (!interactive()) return;
	if (!SetConsoleMode (hIn, modeSave))
		std::fputs ("SetConsoleMode for hIn restore failed\n", stderr);
}

OutputConf::OutputConf (Stream stream) : stream (stream) {
	hOut = GetStdHandle (stream == stdout ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
	if (!hOut || hOut == INVALID_HANDLE_VALUE)
		throw bl_error ("GetStdHandle for hOut failed");

	DWORD type = GetFileType (hOut);
	switch (type) {
		case FILE_TYPE_DISK:
		case FILE_TYPE_PIPE: return;
		case FILE_TYPE_CHAR: break;
		default: throw bl_error ("GetFileType for hOut failed");
	}

	if (!GetConsoleMode (hOut, &modeSave)) {
		const DWORD err = GetLastError();
		if (err == ERROR_INVALID_HANDLE) return; // Character device without console support (e.g. NUL)
		throw bl_error (static_cast<int> (err), "GetConsoleMode for hOut failed");
	}
	tty = true;

	DWORD mode = ENABLE_PROCESSED_OUTPUT | ENABLE_WRAP_AT_EOL_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	if (!SetConsoleMode (hOut, mode))
		throw bl_error ("SetConsoleMode for hOut failed");
}

OutputConf::~OutputConf () {
	if (!tty) return;
	if (!SetConsoleMode (hOut, modeSave))
		std::fputs ("SetConsoleMode for hOut restore failed\n", stderr);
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
