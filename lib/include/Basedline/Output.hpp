#pragma once

#include <string>
#include <string_view>

#include "Basedlib/Class.hpp"
#include "Basedlib/Container/ThreadSafeQueue.hpp"

#include "Basedline/Console.hpp"
#include "Basedline/Defs.hpp"

namespace Basedline {

class Output {
public:
	struct Message {
		std::string str;
		Stream stream;
		bool forceStartNewline = false;
	};
	using OptMessage = std::optional <Message>;

private:
	Console& con;

	Basedlib::ThreadSafeQueue<Message> printQueue;

	// Track the cursor position only for output affecting the input display.
	// Redirected output must not modify this state.
	tsize_t column = 0;
	bool pendingWrap = false;
	// True if we moved the cursor to new line to display input when the last output did not end with \n
	bool forcedNewline = false;

	// True if the last write to redirected stdout did not end with '\n'. Used to start input echo on a new line.
	bool stdoutLineOpen = false;
	void write_redirected_stream (const Message& msg);

	void update_column (std::string_view str);
	std::string_view resume_line (std::string_view str);

public:
	Output (Console& con);

	void push (Message msg) { if (!msg.str.empty()) printQueue.push (std::move (msg)); }
	OptMessage pop () { return printQueue.pop(); }
	void write (const Message& msg);

	void finish_line (); // Move cursor to new line to display input
	void reset_output_cursor () noexcept;
	void resize ();

	BASED_CLASS_NO_COPY_MOVE (Output);
};

}
