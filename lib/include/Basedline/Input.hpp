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
	EditType editType;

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

	void add_edit_type (EditType e) noexcept {
		editType = static_cast<EditType> (std::to_underlying (editType) | std::to_underlying (e));
	}

public:
	static const size_t rawBufSize = 256;
	bool enabled = false;

	Inputs process (ByteSpan buf);
	const Editor& editor () const noexcept { return ed; }
	EditType edit_type () const noexcept { return editType; }

	Input () = default;
	BASED_CLASS_NO_COPY_MOVE (Input);
};

}
