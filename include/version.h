#pragma once
#include <cstdint>
constexpr uint32_t FW_BUILD=300;
constexpr const char* FW_VERSION="0.3.0-dev";
// First native USB release: writes are deliberately disabled until physical validation.
constexpr bool USB_WRITE_TESTED=false;
