#include "Basedline/Basedline.hpp"

#include "Debug.hpp"

namespace Basedline {

void Basedline::do_print (std::string str, Stream stream) {
	out.push ({.str = std::move (str), .stream = stream});
}

void Basedline::echo_inputs (const Inputs& inputs) {
	for (const std::string& input : inputs) {
		Output::Message msg = {
			.str = std::format ("{}{}\n", inputDisplay.get_prompt(), input),
			.stream = stdout,
			.forceStartNewline = true
		};
		out.push (msg);
		if (con.affects_input_display (stdout)) continue;
		// Duplicate input echo if stdout is a file
		msg.stream = stderr;
		out.push (msg);
	}
}

void Basedline::set_prompt (std::string_view prompt) {
	if (con.interactive())
		inputDisplay.set_prompt (prompt, inputActive);
}

void Basedline::hide_input () {
	if (!inputActive || !con.interactive()) return;
	inputDisplay.hide (false);
	inputActive = false;
}

void Basedline::show_input () {
	if (!config.input || inputActive || !con.interactive()) return;
	out.finish_line();
	inputDisplay.show ();
	inputActive = true;
}

Inputs Basedline::loop () {
	Inputs inputs = {};

	if (config.input) {
		uint8_t inputBuf[Input::rawBufSize];
		ByteSpan inputBufView = con.read (inputBuf);

		if (con.interactive()) {
			if (con.update_width()) {
				inputDisplay.resize (inputActive);
				out.resize();
			}
			if (inputActive) {
				inputs = in.process (inputBufView);
				if (config.echo) echo_inputs (inputs);
			}
		} else {
			inputs = in.process_stream (inputBufView, con.input_eof());
		}
	}

	flush();
	return inputs;
}

void Basedline::flush () {
	Input::EditType et = in.consume_edit_type();

	if (!con.interactive() || !inputActive) {
		// If no input, just write whatever we have
		out.write();
	} else if (out.pending()) {
		// If there is something to output, the input need to be fully redrawn
		inputDisplay.hide();
		out.write();
		out.finish_line();
		inputDisplay.show();
	} else {
		// Otherwise, do incremental input redraw
		inputDisplay.update (et);
	}

	con.flush();
}

Basedline::Basedline (Config cfg) :
	config (cfg),
	inputActive (cfg.input),
	con (config),
	inputDisplay (con, in),
	out (con)
{ }

}
