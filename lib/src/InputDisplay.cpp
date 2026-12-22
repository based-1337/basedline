#include "Basedline/InputDisplay.hpp"

#include "Basedline/Input.hpp"
#include "Basedline/Console.hpp"

#include "Debug.hpp"
#include "VtCommand.hpp"
#include "Width.hpp"

#define PENDING_WRAP " \r"

namespace Basedline {

bool InputDisplay::refresh_layout () {
	CursorLineLayout next = layout (in.editor().u8buf(), con.width(), in.editor().pos(),
		{promptLayout.cursorPos, promptLayout.pendingWrap});
	if (!next.rows) [[unlikely]] return false;
	lo = next;
	return true;
}

bool InputDisplay::refresh_prompt_layout () {
	CursorLineLayout next = layout (prompt, con.width(), prompt.size());
	if (!next.rows) [[unlikely]] return false;
	promptLayout = next;
	return true;
}

void InputDisplay::move_cursor (int dy, tsize_t col) const {
	if (dy > 0)
		con.write (VtCommand::cursor_up (dy));
	else if (dy < 0)
		con.write (VtCommand::cursor_down (-dy));
	con.write (VtCommand::cursor_to_col (col));
}

void InputDisplay::restore_cursor () const {
	move_cursor (lo.rows - lo.cursorPos.y - 1, lo.cursorPos.x);
	con.write (VtCommand::cursor_show());
}

void InputDisplay::wrap_if_pending () const {
	if (lo.pendingWrap) con.write (PENDING_WRAP);
}

void InputDisplay::hide (bool hideCursor) const {
	if (hideCursor)
		con.write (VtCommand::cursor_hide());
	con.write (VtCommand::cr());
	con.write (VtCommand::cursor_up (lo.cursorPos.y));
	con.write (VtCommand::clear_from_cursor());
}

void InputDisplay::show () {
	if (!refresh_layout()) [[unlikely]] {
		con.write (VtCommand::cursor_show());
		return;
	}

	con.write ({reinterpret_cast<char*> (prompt.data()), prompt.size()});
	displayedBufSize = in.editor().size();
	con.write (in.editor().buf());
	wrap_if_pending();

	restore_cursor();
}

void InputDisplay::update (Input::EditType editType) {
	switch (editType) {
		[[likely]]
		case Input::EditType::Append: {
			if (!refresh_layout()) return;
			con.write (in.editor().buf().substr (displayedBufSize));
			wrap_if_pending();
			displayedBufSize = in.editor().size();
			break;
		}
		case Input::EditType::Cursor: {
			const tsize_t cursorYOld = lo.cursorPos.y;
			if (!refresh_layout()) return;
			move_cursor (cursorYOld - lo.cursorPos.y, lo.cursorPos.x);
			break;
		}
		case Input::EditType::Modify: { // full redraw
			hide();
			show();
			break;
		}
		default: break;
	}
}

void InputDisplay::resize (bool needUpdate) {
	refresh_prompt_layout();
	if (needUpdate) {
		refresh_layout();
		update (Input::EditType::Modify);
	}
}

void InputDisplay::set_prompt (std::string_view prompt, bool needUpdate) {
	this->prompt.assign_range (prompt);
	refresh_prompt_layout();
	if (needUpdate)
		update (Input::EditType::Modify);
}

InputDisplay::InputDisplay (Console& con, const Input& in) : con (con), in (in) { }

}
