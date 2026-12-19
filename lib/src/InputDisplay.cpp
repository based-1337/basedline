#include "Basedline/InputDisplay.hpp"

#include "Basedline/Input.hpp"
#include "Basedline/Console.hpp"

#include "Debug.hpp"
#include "VtCommand.hpp"
#include "Width.hpp"

#define PENDING_WRAP " \r"

namespace Basedline {

void InputDisplay::restore_cursor () {
	con.write (VtCommand::cursor_up (lo.rows - lo.cursorPos.y - 1));
	con.write (VtCommand::cursor_to_col (lo.cursorPos.x));
	con.write (VtCommand::cursor_show());
}

void InputDisplay::hide () {
	con.write (VtCommand::cursor_hide());
	con.write (VtCommand::cr());
	con.write (VtCommand::cursor_up (lo.cursorPos.y));
	con.write (VtCommand::clear_from_cursor());
}

void InputDisplay::show () {
	const Editor& ed = in.editor();

	lo = layout (ed.u8buf(), con.width(), ed.pos());
	con.write (ed.buf());
	if (lo.pendingWrap)
		con.write (PENDING_WRAP);

	restore_cursor();
}

InputDisplay::InputDisplay (Console& con, const Input& in) : con (con), in (in) { }

}
