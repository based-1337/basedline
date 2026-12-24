#include "Basedline/Basedline.hpp"

#include <chrono>
#include <format>
#include <semaphore>
#include <string>
#include <stop_token>
#include <thread>

using namespace std::chrono_literals;
using Duration = std::chrono::milliseconds;

void test_printer (std::stop_token stop, Basedline::Basedline& bl, Duration timing, bool newline, int n) {
	std::binary_semaphore sem {0};
	std::stop_callback cb (stop, [&sem] { sem.release(); });
	static int i = 0;
	while (!stop.stop_requested()) {
		bl.print (std::move (std::format ("test {} {}{}", n, i++, newline ? "\n" : "")));
		sem.try_acquire_for (timing);
	}
}

auto make_printer (Basedline::Basedline& bl, Duration timing, bool newline, int n) {
	return [&bl, timing, newline, n] (std::stop_token st) { test_printer (st, bl, timing, newline, n); };
}

int main () {
	Basedline::Basedline bl ({.input = true, .echo = true});
	bl.set_prompt ("> ");
	Basedline::Inputs allInputs;

	{
		std::jthread printingThread1 (make_printer (bl, 300ms, false, 1));
		std::jthread printingThread2 (make_printer (bl, 500ms, true, 2));
		std::jthread printingThread3 (make_printer (bl, 2s, false, 3));

		bool stop = false;
		while (!stop) {
			Basedline::Inputs inputs = bl.loop();
			for (const std::string& input : inputs) {
				if (input == "quit" || input == "exit" || input == "stop")
					stop = true;
				allInputs.push_back (input);
			}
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
