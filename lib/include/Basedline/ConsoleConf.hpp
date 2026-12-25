#pragma once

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
	HANDLE hIn;
	DWORD modeSave;
	static constexpr bool interactive = true;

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
	termios save;
	bool interactive;

	bool saved = false, ok = false;
	InputConf ();
	~InputConf ();

	BASED_CLASS_NO_COPY_MOVE (InputConf);
};

struct OutputConf {
	struct sigaction winchSave {};

	bool consume_resize () noexcept;

	bool saved = false, ok = false;
	OutputConf (bool needSigwinch);
	~OutputConf ();

	BASED_CLASS_NO_COPY_MOVE (OutputConf);
};
#endif

struct ConsoleConf {
	std::optional<InputConf> input;
	OutputConf output;

	bool ok () const noexcept { return output.ok && (!input || input->ok); }

	ConsoleConf (const Config& config);
	BASED_CLASS_NO_COPY_MOVE (ConsoleConf);
};

}
