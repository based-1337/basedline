#pragma once

#if defined(BASEDLINE_DEBUG)

#include "Basedlib/Core/LogFile.hpp"

namespace Basedline {

inline Basedlib::LogFile& fdbg_inst() {
	static Basedlib::LogFile dbg ("bl_debug.txt");
	return dbg;
}

}

#define BL_DEBUG(...) fdbg_inst().print (__VA_ARGS__)

#else

#define BL_DEBUG(...)

#endif
