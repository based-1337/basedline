#pragma once

#include <string>
#include <string_view>

#include "Basedlib/Class.hpp"

#include "Basedline/Console.hpp"
#include "Basedline/Defs.hpp"
#include "Basedline/Input.hpp"

namespace Basedline {

class InputDisplay {
	Console& con;
	const Input& in;
	void write (std::string_view str) const { con.write_input (str); }

	CursorLineLayout lo = {.rows = 1};
	tsize_t displayedBufSize = 0; // for incremental redraw
	bool refresh_layout ();

	std::u8string prompt;
	CursorLineLayout promptLayout = {0};
	bool refresh_prompt_layout ();

	void move_cursor (int dy, tsize_t col) const;
	void restore_cursor () const;
	void wrap_if_pending () const;

public:
	void hide (bool hideCursor = true) const;
	void show ();
	void update (Input::EditType editType);
	void resize (bool needUpdate);

	void set_prompt (std::string_view prompt, bool needUpdate);
	std::string_view get_prompt () const noexcept { return {reinterpret_cast<const char*> (prompt.data()), prompt.size()}; }

	InputDisplay (Console& con, const Input& in);

	BASED_CLASS_NO_COPY_MOVE (InputDisplay);
};

}
