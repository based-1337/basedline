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

struct InputConf {
	Stream displayStream = nullptr;
	bool interactive() const noexcept { return displayStream != nullptr; };

#ifdef __WIN32
	DWORD type = FILE_TYPE_UNKNOWN;
	HANDLE handle;
	DWORD modeSave;
#else
	struct termios termiosSave;
	struct sigaction winchSave {};
	bool termiosSaved = false, winchSaved = false;
	bool consume_resize () noexcept;
#endif

	InputConf (Stream displayStream);
	~InputConf ();

	BASED_CLASS_NO_COPY_MOVE (InputConf);
};

struct OutputConf {
	Stream stream;

	bool tty = false;
	bool affectsInputDisplay = false;

#ifdef __WIN32
	HANDLE handle;
	DWORD modeSave;
	~OutputConf ();
#endif

	OutputConf (Stream stream);

	BASED_CLASS_NO_COPY_MOVE (OutputConf);
};

struct ConsoleConf {
	std::optional<InputConf> stdinConf;
	OutputConf stdoutConf {stdout};
	OutputConf stderrConf {stderr};
	auto& output_conf (this auto& self, Stream stream) noexcept {
		return (stream == stdout) ? self.stdoutConf : self.stderrConf;
	}

#ifdef __WIN32
	UINT cpSave = 0;
	~ConsoleConf ();
#endif

	bool interactive () const noexcept { return stdinConf && stdinConf->interactive(); }
	bool affects_input_display (Stream stream) const noexcept { return output_conf (stream).affectsInputDisplay; }

	ConsoleConf (const Config& config);
	BASED_CLASS_NO_COPY_MOVE (ConsoleConf);
};

}
