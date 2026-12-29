#pragma once

#include <cstdio>
#include <string>
#include <string_view>

#include "Basedlib/Class.hpp"

#include "Basedline/Config.hpp"
#include "Basedline/Console.hpp"
#include "Basedline/Defs.hpp"
#include "Basedline/Input.hpp"
#include "Basedline/InputDisplay.hpp"
#include "Basedline/Output.hpp"

namespace Basedline {

class Basedline {
	const Config config;
	Console con;
	Input in;
	InputDisplay inputDisplay;
	Output out;

	bool inputActive = con.interactive(); // Toggled by hide_input() / show_input()

	void do_print (std::string str, Stream stream);
	void echo_inputs (const Inputs& inputs);

public:
	void set_prompt (std::string_view prompt);
	void hide_input ();
	void show_input ();
	bool input_active () const noexcept { return inputActive; }

	Inputs loop ();

	void print (std::string str) { do_print (std::move (str), stdout); }
	void print_err (std::string str) { do_print (std::move (str), stderr); }
	void flush ();

	explicit Basedline (Config cfg = {});

	BASED_CLASS_NO_COPY_MOVE (Basedline);
};

}
