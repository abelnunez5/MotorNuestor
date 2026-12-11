#pragma once

#include <cstdint>

using UUID = uint64_t;
inline constexpr UUID kInvalidUUID = 0;

namespace UUIDGen {

	UUID Generate();

}

