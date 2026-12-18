#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Basedlib/Class.hpp"

namespace Basedline {

using tsize_t = uint16_t;

struct tpos_t {
	tsize_t x, y;

	constexpr BASED_CLASS_DEFAULT_EQUALITY (tpos_t);
};

struct CursorLineLayout {
	tsize_t rows;
	tpos_t cursorPos;
	bool pendingWrap;

	constexpr BASED_CLASS_DEFAULT_EQUALITY (CursorLineLayout);
};

using OptString = std::optional <std::string>;
using Inputs = std::vector <std::string>;

}
