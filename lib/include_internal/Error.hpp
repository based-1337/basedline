#pragma once

#include <system_error>

#ifdef __WIN32
#include "Basedline/Winwrap.hpp"
#else
#include <errno.h>
#endif

namespace Basedline {

inline std::system_error bl_error (int ev, const char* msg) {
	return std::system_error (ev, std::system_category(), msg);
}

inline std::system_error bl_error (const char* msg) {
#ifdef __WIN32
	int ev = static_cast<int> (GetLastError());
#else
	int ev = errno;
#endif
	return bl_error (ev, msg);
}

}
