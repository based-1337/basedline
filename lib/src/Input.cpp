#include "Basedline/Input.hpp"

#include <print>
#include <variant>

#include "Basedlib/Meta/Overloaded.hpp"

#include "Basedline/ScreenBuf.hpp"

#include "Debug.hpp"

namespace Basedline {

static bool needs_flush (ByteSpan buf, uint8_t currByte) noexcept {
	return (buf.size() == 1 && buf[0] == '\e') // single ESC
	    || (buf.size() == 2 && buf[0] == '\e' && currByte == '[')  // CSI entry
	    || (buf.size() == 2 && buf[0] == '\e' && currByte == 'O'); // SS3 entry
}

Input::InputEvents Input::decode (ByteSpan buf) {
	Input::InputEvents evs;
	for (uint8_t b : buf) {
		vtparser.feed (b);
		auto event = needs_flush (buf, b) ? vtparser.flush() : vtparser.get();
		if (event) {
			InputEventType eventType = std::visit (Basedlib::Overloaded {
				[&] (BasedVT::InputEvent::KeyInput k) {
					// check for Tab etc.
					return InputEventType::Edit;
				}
			}, *event);
			evs.emplace_back (eventType, std::move (*event));
		}
	}
	return evs;
}

OptString Input::dispatch (const InputEvent& ev) {
	switch (ev.type) {
		case InputEventType::Edit:
			return dispatch_edit (std::get<BasedVT::InputEvent::KeyInput> (ev.ev));
	}
	return std::nullopt;
}

OptString Input::dispatch_edit (const BasedVT::InputEvent::KeyInput& k) {
	using namespace BasedVT::InputEvent;
	const std::size_t sizeOld = ed.size();
	const std::size_t posOld = ed.pos();

	switch (k.key) {
		[[likely]]
		case KeyInput::Key::CHAR: ed.accumulate (k.byte); break;
		case KeyInput::Key::ENTER:
			add_edit_type (EditType::Modify);
			return ed.commit();
		case KeyInput::Key::BACKSPACE: ed.erase_prev_grapheme(); break;
		case KeyInput::Key::DELETE: ed.erase_pos_grapheme(); break;
		case KeyInput::Key::LEFT:
			if (!k.ctrl) [[likely]]
				ed.move_prev_grapheme();
			else
				ed.move_prev_word();
			break;
		case KeyInput::Key::RIGHT:
			if (!k.ctrl) [[likely]]
				ed.move_next_grapheme();
			else
				ed.move_next_word();
			break;
		case KeyInput::Key::HOME: ed.move_begin(); break;
		case KeyInput::Key::END: ed.move_end(); break;
	}

	if (ed.size() != sizeOld) {
		if (ed.size() > sizeOld && posOld == sizeOld)
			add_edit_type (EditType::Append);
		else
			add_edit_type (EditType::Modify);
	} else if (ed.pos() != posOld) {
		add_edit_type (EditType::Cursor);
	}

	return std::nullopt;
}

Inputs Input::process (ByteSpan buf) {
	Inputs ins;
	InputEvents evs = decode (buf);
	for (const InputEvent& ev : evs) {
		OptString in = dispatch (ev);
		if (in) ins.push_back (std::move (*in));
	}
	return ins;
}

Inputs Input::process_stream (ByteSpan buf, bool eof) {
	Inputs ins;
	std::string_view str = {reinterpret_cast<const char*> (buf.data()), buf.size()};

	auto emit_input = [&]() { ins.push_back (std::exchange (streamBuf, {})); };

	while (!str.empty()) {
		const std::size_t newline = str.find ('\n');
		if (newline == std::string_view::npos) {
			streamBuf.append (str);
			break;
		}

		streamBuf.append (str.substr (0, newline));
		if (streamBuf.ends_with ('\r')) streamBuf.pop_back();

		emit_input();
		str.remove_prefix (newline + 1);
	}

	if (eof && !streamBuf.empty()) emit_input();

	return ins;
}

}
