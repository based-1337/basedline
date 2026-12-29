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
#include "Basedline/Defs.hpp"

namespace Basedline {

#ifdef __WIN32

struct InputConf {
	Stream const displayStream = stdout;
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
	Stream displayStream = nullptr;
	struct termios termiosSave;
	struct sigaction winchSave {};

	bool termiosSaved = false, winchSaved = false;
	bool ok = false;

	bool interactive() const noexcept { return displayStream != nullptr; };
	bool consume_resize () noexcept;

	InputConf (Stream displayStream);
	~InputConf ();

	BASED_CLASS_NO_COPY_MOVE (InputConf);
};

struct OutputConf {
	Stream stream;

	bool tty = false;
	bool ok = false;
	bool affectsInputDisplay = false;

	OutputConf (Stream stream);
	BASED_CLASS_NO_COPY_MOVE (OutputConf);
};

#endif

struct ConsoleConf {
	std::optional<InputConf> stdinConf;
	OutputConf stdoutConf {stdout};
#ifndef __WIN32
	OutputConf stderrConf {stderr};
	auto& output_conf (this auto& self, Stream stream) noexcept {
		return (stream == stdout) ? self.stdoutConf : self.stderrConf;
	}
#endif

	bool ok () const noexcept { return stdoutConf.ok &&
#ifndef __WIN32
		stderrConf.ok &&
#endif
		(!stdinConf || stdinConf->ok);
	}

	bool interactive () const noexcept { return stdinConf && stdinConf->interactive(); }

	bool affects_input_display (Stream stream) const noexcept {
#ifdef __WIN32
		return interactive();
#else
		return output_conf (stream).affectsInputDisplay;
#endif
	}

	ConsoleConf (const Config& config);
	BASED_CLASS_NO_COPY_MOVE (ConsoleConf);
};

}
