#pragma once

#include "Basedlib/Class.hpp"

#include "Basedline/Console.hpp"
#include "Basedline/Defs.hpp"
#include "Basedline/Input.hpp"

namespace Basedline {

class InputDisplay {
	Console& con;
	const Input& in;

	CursorLineLayout lo = {.rows = 1, .cursorPos = {0}, .pendingWrap = false};

	void save_cursor ();
	void restore_cursor ();

public:
	void hide ();
	void show ();

	InputDisplay (Console& con, const Input& in);

	BASED_CLASS_NO_COPY_MOVE (InputDisplay);
};

}
