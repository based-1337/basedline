#include "Basedline/Output.hpp"

#include <cstdio>

#include "VtCommand.hpp"
#include "Width.hpp"

namespace Basedline {

void Output::update_column (std::string_view str) {
	if (!con.width()) return;

	// Find the substring that begins after the last \n
	const std::size_t newline = str.rfind ('\n');
	if (newline != std::string_view::npos) {
		str.remove_prefix (newline + 1);
		column = 0;
		pendingWrap = false;
	}
	if (str.empty()) return;

	const CursorLineLayout lo = layout (
		{reinterpret_cast <const char8_t*> (str.data()), str.size()},
		con.width(),
		str.size(),
		{.pos = {column, 0}, .pendingWrap = pendingWrap}
	);
	if (!lo.rows) [[unlikely]] return;

	column = lo.cursorPos.x;
	pendingWrap = lo.pendingWrap;
}

std::string_view Output::resume_line (std::string_view str) {
	if (!forcedNewline || str.empty()) return str;

	if (str.front() == '\n') {
		str.remove_prefix (1);
		column = 0;
	} else if (column > 0) {
		con.write_tty (VtCommand::cursor_up (1));
		con.write_tty (VtCommand::cursor_to_col (column));
	}

	pendingWrap = false;
	forcedNewline = false;
	return str;
}

void Output::push (Message msg) {
	printQueue.push (std::move (msg));
}

void Output::write_redirected_stream (const Message& msg) {
	if (msg.str.empty()) return;

	if (msg.stream == stdout) {
		if (msg.forceStartNewline && stdoutLineOpen)
			con.write ("\n", stdout);
		stdoutLineOpen = !msg.str.ends_with ('\n');
	}

	con.write (msg.str, msg.stream);
}

void Output::write () {
	while (!printQueue.empty()) {
		Message msg = std::move (printQueue.pop().value());

		if (!con.affects_input_display (msg.stream)) {
			write_redirected_stream (msg);
			continue;
		}

		if (msg.forceStartNewline) {
			finish_line();
			reset_output_cursor();
		}

		std::string_view view = resume_line (msg.str);
		if (view.empty()) continue;

		update_column (view);
		con.write (view, msg.stream);
	}
}

void Output::finish_line () {
	if (forcedNewline) return;

	if (pendingWrap) con.write_tty (BL_PENDING_WRAP);
	else if (column > 0) con.write_tty (BL_FORCE_NEWLINE);
	else return;

	forcedNewline = true;
}

void Output::reset_output_cursor () noexcept {
	column = 0;
	pendingWrap = false;
	forcedNewline = false;
}

void Output::resize () {
	if (!forcedNewline && (column > 0 || pendingWrap))
		con.write_tty (BL_FORCE_NEWLINE);
	reset_output_cursor();
}

Output::Output (Console& con) : con (con) { }

}
