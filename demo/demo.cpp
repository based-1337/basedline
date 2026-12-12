#include "Basedline/Basedline.hpp"

#include <string>

// TODO: Temporary fix for read() blocking on \r
#include <io.h>
#include <fcntl.h>

int main () {
// TODO: Temporary fix for read() blocking on \r
	_setmode(STDIN_FILENO, _O_BINARY);

	Basedline::Basedline bl;

	Basedline::Inputs allInputs;
	bool stop = false;
	while (!stop) {
		bl.read();
		Basedline::Inputs inputs = bl.loop();
		for (const std::string& input : inputs) {
			if (input == "quit" || input == "exit" || input == "stop")
				stop = true;
			allInputs.push_back (input);
		}
	}

	bl.print ("All commands:\n");
	for (const std::string& input : allInputs) {
		bl.print (input + "\n");
	}

	bl.flush();

	return 0;
}
