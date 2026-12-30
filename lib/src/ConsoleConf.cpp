#include "Basedline/ConsoleConf.hpp"

#include <cstdio>

#ifndef __WIN32
#include <atomic>
#include <unistd.h>
#endif

namespace Basedline {

#ifdef __WIN32
InputConf::InputConf (Stream displayStream) {
	hIn = GetStdHandle (STD_INPUT_HANDLE);
	if (!hIn || hIn == INVALID_HANDLE_VALUE) {
		std::fputs ("GetStdHandle for hIn failed\n", stderr);
		return;
	}

	if (!GetConsoleMode (hIn, &modeSave)) {
		std::fputs ("GetConsoleMode for hIn failed\n", stderr);
		return;
	}
	saved = true;

	DWORD mode = ENABLE_WINDOW_INPUT | ENABLE_VIRTUAL_TERMINAL_INPUT;
	if (!SetConsoleMode (hIn, mode)) {
		std::fputs ("SetConsoleMode for hIn failed\n", stderr);
		return;
	}

	ok = true;
}

InputConf::~InputConf () {
	if (!saved) return;
	if (!SetConsoleMode (hIn, modeSave))
		std::fputs ("SetConsoleMode for hIn restore failed\n", stderr);
}

OutputConf::OutputConf (Stream stream) : stream (stream) {
	hOut = GetStdHandle (stream == stdout ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
	if (!hOut || hOut == INVALID_HANDLE_VALUE) {
		std::fputs ("GetStdHandle for hOut failed\n", stderr);
		return;
	}

	DWORD type = GetFileType (hOut);
	switch (type) {
		case FILE_TYPE_DISK:
		case FILE_TYPE_PIPE:
			ok = true;
			return;
		case FILE_TYPE_CHAR: break;
		default:
			std::fputs ("GetFileType for hOut failed\n", stderr);
			return;
	}

	if (!GetConsoleMode (hOut, &modeSave)) {
		std::fputs ("GetConsoleMode for hOut failed\n", stderr);
		return;
	}
	tty = true;

	DWORD mode = ENABLE_PROCESSED_OUTPUT | ENABLE_WRAP_AT_EOL_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	if (!SetConsoleMode (hOut, mode)) {
		std::fputs ("SetConsoleMode for hOut failed\n", stderr);
		return;
	}
	ok = true;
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
	if (!tty && errno != ENOTTY) {
		std::perror ("isatty");
		return;
	}
	if (!tty || !displayStream) {
		ok = true;
		return;
	}
	this->displayStream = displayStream;

	if (tcgetattr (STDIN_FILENO, &termiosSave) != 0) {
		std::perror ("tcgetattr");
		return;
	}
	termiosSaved = true;

	termios cfg = termiosSave;
	cfg.c_lflag &= ~(ICANON | ISIG | ECHO);
	cfg.c_iflag &= ~(IXON);
	cfg.c_cc[VMIN] = 0;
	cfg.c_cc[VTIME] = 0;

	if (tcsetattr (STDIN_FILENO, TCSAFLUSH, &cfg) != 0) {
		std::perror ("tcsetattr");
		return;
	}

	struct sigaction sa {};
	sa.sa_handler = handle_winch;
	sa.sa_flags = SA_RESTART;
	sigemptyset (&sa.sa_mask);

	if (sigaction (SIGWINCH, &sa, &winchSave) != 0) {
		std::perror ("sigaction");
		return;
	}
	winchSaved = true;

	ok = true;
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
	if (!tty && errno != ENOTTY) {
		std::perror ("isatty");
		return;
	}
	ok = true;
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
	if (!config.input) return;

	const Stream inputDisplayStream = 
		stdoutConf.tty ? stdout :
		stderrConf.tty ? stderr :
		                 nullptr;
	stdinConf.emplace (inputDisplayStream);

	for (OutputConf* outputConf : {&stdoutConf, &stderrConf})
		outputConf->affectsInputDisplay = interactive() && outputConf->tty;

#ifdef __WIN32
	// Set codepage to UTF8
	if (stdoutConf.tty || stderrConf.tty) {
		if (!(cpSave = GetConsoleOutputCP())) {
			std::fputs ("GetConsoleOutputCP failed\n", stderr);
			return;
		}
		if (!SetConsoleOutputCP (CP_UTF8)) {
			std::fputs ("SetConsoleOutputCP failed\n", stderr);
			return;
		}
	}
#endif
}

}
