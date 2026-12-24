#include "Basedline/Basedline.hpp"

#include <string>

int main () {
	Basedline::Basedline bl ({.input = true, .echo = true});
	bl.set_prompt ("> ");

	bl.print ("No newline");

	Basedline::Inputs allInputs;
	bool stop = false;
	while (!stop) {
		Basedline::Inputs inputs = bl.loop();
		for (const std::string& input : inputs) {
			if (input == "quit" || input == "exit" || input == "stop")
				stop = true;
			allInputs.push_back (input);
		}
	}

	bl.hide_input();
	bl.print ("All commands:\n");
	for (const std::string& input : allInputs) {
		bl.print (input + "\n");
	}

	bl.flush();

	return 0;
}
