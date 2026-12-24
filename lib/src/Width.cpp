#include "Width.hpp"

extern "C" {
#include <grapheme.h>
}
#include "widechar_width.h"

namespace Basedline {

static std::vector<char32_t> u8_to_u32 (std::u8string_view u8) {
	std::vector<char32_t> u32;
	u32.reserve (u8.size());
	std::size_t pos = 0;
	while (pos < u8.size()) {
		uint_least32_t cp = GRAPHEME_INVALID_CODEPOINT;
		std::size_t processed = grapheme_decode_utf8 (reinterpret_cast<const char*> (u8.data() + pos), u8.size() - pos, &cp);
		if (processed == 0 || processed > u8.size() - pos || cp == GRAPHEME_INVALID_CODEPOINT)
			break;
		pos += processed;
		u32.push_back (static_cast<char32_t> (cp));
	}
	return u32;
}

static int cp_width (char32_t cp) {
	switch (cp) {
		case U'\u200B': // ZWS
		case U'\u200C': // ZWNJ
		case U'\u200D': // ZWJ
			return 0;
		default: [[likely]] break;
	}

	int w = widechar_wcwidth (static_cast<uint32_t> (cp));
	if (w > 0) return w;

	switch (w) {
		case widechar_combining:
			return 0;
		case widechar_ambiguous: // TODO: make ambigous width configurable
		case widechar_private_use:
		case widechar_unassigned:
			return 1;
		case widechar_widened_in_9:
			return 2;
	}
	return -1;
}

int grapheme_width (std::u8string_view u8grapheme) {
	if (u8grapheme.empty()) [[unlikely]] return 0;

	std::vector<char32_t> cps = u8_to_u32 (u8grapheme);
	if (cps.empty()) [[unlikely]] return 0;

	int sum = 0;
	bool vs16 = false;
	bool keycap = false;

	for (char32_t cp : cps) {
		if (cp == U'\uFE0F') [[unlikely]] vs16 = true;
		if (cp == U'\u20E3') [[unlikely]] keycap = true;
		int w = cp_width (cp);
		if (w < 0) return -1;
		sum += w;
	}

	if (sum == 0) return 0;
	if (vs16 || keycap) return 2;
	return std::min (sum, 2);
}

struct GraphemeSize {
	std::size_t byteSize;
	int width;
	bool ok;
};

inline static std::size_t grapheme_byte_size (std::u8string_view str, std::size_t pos) {
	return grapheme_next_character_break_utf8 (reinterpret_cast <const char*> (str.data() + pos), str.size() - pos);
}

inline static GraphemeSize grapheme_size (std::u8string_view str, std::size_t pos) {
	GraphemeSize gs = {};

	gs.byteSize = grapheme_byte_size (str, pos);
	if (gs.byteSize == 0) [[unlikely]] return gs;

	gs.width = grapheme_width ({str.data() + pos, gs.byteSize});
	if (gs.width < 0) [[unlikely]] return gs;

	gs.ok = true;
	return gs;
}

ssize_t u8string_width (std::u8string_view str) {
	std::size_t pos = 0;
	std::size_t width = 0;

	while (pos < str.size()) {
		GraphemeSize gs = grapheme_size (str, pos);
		if (!gs.ok) return gs.width;

		width += gs.width;
		pos += gs.byteSize;
	}

	return width;
}

std::vector<std::u8string_view> wrap (std::u8string_view str, std::size_t termWidth) {
	// don't try to fit a 2-width grapheme in 1-width line
	if (termWidth < 2) [[unlikely]] return {};

	std::vector<std::u8string_view> lines;
	std::size_t pos = 0;
	std::size_t lineStart = 0;
	std::size_t lineWidth = 0;

	auto push_line = [&]() {
		lines.emplace_back (std::u8string_view {str.data() + lineStart, pos - lineStart});
		lineStart = pos;
		lineWidth = 0;
	};

	while (pos < str.size()) {
		GraphemeSize gs = grapheme_size (str, pos);
		if (!gs.ok) break;

		if (lineWidth + gs.width > termWidth) push_line();

		lineWidth += gs.width;
		pos += gs.byteSize;
	}

	if (pos > lineStart) push_line();

	return lines;
}

CursorLineLayout layout (std::u8string_view str, std::size_t termWidth, std::size_t cursorByteOffset, LineLayoutStart start) {
	CursorLineLayout lo = {
		.rows = start.pos.y,
		.pendingWrap = start.pendingWrap
	};

	// don't try to fit a 2-width grapheme in 1-width line
	if (termWidth < 2) [[unlikely]] return {};

	std::size_t pos = 0;
	std::size_t lineWidth = start.pos.x;
	bool cursorFound = false;

	auto new_line = [&]() {
		lo.rows++;
		lineWidth = 0;
	};

	auto place_cursor = [&]() {
		lo.cursorPos.x = lineWidth;
		lo.cursorPos.y = lo.rows;
		cursorFound = true;
	};

	while (pos < str.size()) {
		GraphemeSize gs = grapheme_size (str, pos);
		if (!gs.ok) return {};

		if (lineWidth + gs.width > termWidth) new_line();
		if (!cursorFound && pos >= cursorByteOffset) place_cursor();

		lineWidth += gs.width;

		if (lineWidth == termWidth) {
			new_line();
			lo.pendingWrap = true;
		} else if (gs.width > 0) {
			lo.pendingWrap = false;
		}

		pos += gs.byteSize;
	}

	// Assume the cursor is at the end of the lines if not found
	if (!cursorFound) place_cursor();

	lo.rows++;

	return lo;
}

}
