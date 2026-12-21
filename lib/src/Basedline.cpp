#include "Basedline/Basedline.hpp"

namespace Basedline {

void Basedline::set_prompt (std::string_view prompt) {
	inputDisplay.set_prompt (prompt);
}

bool Basedline::read () {
	if (in.enabled) return false;
	in.enabled = true;
	return true;
}

Inputs Basedline::loop () {
	uint8_t inputBuf[Input::rawBufSize];
	ByteSpan inputBufView;
	if (in.enabled)
		inputBufView = con.read (inputBuf);

	if (con.update_width())
		inputDisplay.resize();

	Inputs inputs {};
	if (in.enabled)
		inputs = in.process (inputBufView);

	flush();
	return inputs;
}

void Basedline::print (std::string str) {
	out.push (std::move (str));
}

void Basedline::flush () {
	if (out.pending()) {
		// If there is something to output, the input need to be fully redrawn
		if (in.enabled)
			inputDisplay.hide();
		out.write();
		if (in.enabled)
			inputDisplay.show();
	} else if (in.enabled) {
		// Otherwise, do incremental input redraw
		inputDisplay.update (in.edit_type());
	}

	con.flush();
}

Basedline::Basedline () : inputDisplay (con, in), out (con) { }

}
