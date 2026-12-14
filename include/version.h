#pragma once
#include <cstdint>
constexpr uint32_t FW_BUILD=400;
constexpr const char* FW_VERSION="0.4.0-dev";
// CH343P UART1 compatibility test: writes deliberately disabled until physical validation.
constexpr bool RTU_WRITE_TESTED=false;
