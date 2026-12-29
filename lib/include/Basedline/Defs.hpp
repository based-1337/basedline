#pragma once

#include <cstdint>
#include <cstdio>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "Basedlib/Class.hpp"

#define BL_PENDING_WRAP " \r"
#define BL_FORCE_NEWLINE "\r\n"

namespace Basedline {

using tsize_t = uint16_t;

struct tpos_t {
	tsize_t x, y;

	constexpr BASED_CLASS_DEFAULT_EQUALITY (tpos_t);
};

struct LineLayoutStart {
	tpos_t pos;
	bool pendingWrap;

	constexpr BASED_CLASS_DEFAULT_EQUALITY (LineLayoutStart);
};

struct CursorLineLayout {
	tsize_t rows;
	tpos_t cursorPos;
	bool pendingWrap;

	constexpr BASED_CLASS_DEFAULT_EQUALITY (CursorLineLayout);
};

using Stream = FILE*;
using ByteSpan = std::span <uint8_t>;
using OptString = std::optional <std::string>;
using Inputs = std::vector <std::string>;

}
