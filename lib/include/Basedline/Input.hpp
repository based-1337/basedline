#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "Basedlib/Class.hpp"
#include "BasedVT/Parser.hpp"
#include "BasedVT/InputEvent/Event.hpp"

#include "Basedline/Console.hpp"
#include "Basedline/Defs.hpp"
#include "Basedline/Editor.hpp"

namespace Basedline {

class Input {
public:
	enum class EditType : uint8_t {
		None = 0b00,
		Cursor = 0b01,
		Append = 0b10,
		Modify = 0b11
	};
	EditType editType = EditType::None;

private:
	enum class InputEventType {
		Edit,
		Autocomplete,
		History
	};
	struct InputEvent {
		InputEventType type;
		BasedVT::InputEvent::Event ev;
	};
	using InputEvents = std::vector<InputEvent>;

	Editor ed;
	BasedVT::Parser vtparser;

	InputEvents decode (ByteSpan buf);
	OptString dispatch (const InputEvent& ev);
	OptString dispatch_edit (const BasedVT::InputEvent::KeyInput& k);

	std::string streamBuf = {}; // non-interactive mode

	void add_edit_type (EditType e) noexcept {
		editType = static_cast<EditType> (std::to_underlying (editType) | std::to_underlying (e));
	}

public:
	static const std::size_t rawBufSize = 256;
	const Editor& editor () const noexcept { return ed; }

	Inputs process (ByteSpan buf); // interactive mode
	Inputs process_stream (ByteSpan buf, bool eof); // non-interactive mode
	EditType consume_edit_type () noexcept { return std::exchange (editType, EditType::None); }

	Input () = default;
	BASED_CLASS_NO_COPY_MOVE (Input);
};

}
