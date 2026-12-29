#pragma once

#include <cstdio>
#include <optional>

#ifdef __WIN32
#include "Basedline/Winwrap.hpp"
#else
#include <signal.h>
#include <termios.h>
#endif

#include "Basedlib/Class.hpp"

#include "Basedline/Config.hpp"

namespace Basedline {

#ifdef __WIN32
struct InputConf {
	FILE* const displayStream = stdout;
	HANDLE hIn;
	DWORD modeSave;

	constexpr bool interactive() const noexcept { return true; };

	bool saved = false, ok = false;
	InputConf (HANDLE hIn);
	~InputConf ();

	BASED_CLASS_NO_COPY_MOVE (InputConf);
};

struct OutputConf {
	HANDLE hOut;
	DWORD modeSave;
	UINT cpSave;

	bool saved = false, ok = false;
	OutputConf (HANDLE hOut);
	~OutputConf ();

	BASED_CLASS_NO_COPY_MOVE (OutputConf);
};
#else
struct InputConf {
	FILE* displayStream = nullptr;
	struct termios termiosSave;
	struct sigaction winchSave {};

	bool termiosSaved = false, winchSaved = false;
	bool ok = false;

	bool interactive() const noexcept { return displayStream != nullptr; };
	bool consume_resize () noexcept;

	InputConf (FILE* displayStream);
	~InputConf ();

	BASED_CLASS_NO_COPY_MOVE (InputConf);
};

struct OutputConf {
	FILE* stream;

	bool tty = false;
	bool ok = false;

	OutputConf (FILE* stream);
	BASED_CLASS_NO_COPY_MOVE (OutputConf);
};
#endif

struct ConsoleConf {
	std::optional<InputConf> stdinConf;
	OutputConf stdoutConf {stdout};
#ifndef __WIN32
	OutputConf stderrConf {stderr};
#endif

	bool ok () const noexcept { return stdoutConf.ok &&
#ifndef __WIN32
		stderrConf.ok &&
#endif
		(!stdinConf || stdinConf->ok);
	}

	bool interactive () const noexcept { return stdinConf && stdinConf->interactive(); }

	bool displayed (FILE* stream) const noexcept {
#ifdef __WIN32
		return true;
#else
		return (stream == stdout) ? stdoutConf.tty : stderrConf.tty;
#endif
	}

	bool affects_input_display (FILE* stream) const noexcept { return interactive() && displayed (stream); }

	ConsoleConf (const Config& config);
	BASED_CLASS_NO_COPY_MOVE (ConsoleConf);
};

}
