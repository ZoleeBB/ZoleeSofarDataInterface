#pragma once
#include <cstdint>
constexpr uint32_t FW_BUILD=406;
constexpr const char* FW_VERSION="0.4.6-dev";
// General SOC writes stay disabled; one explicit, tightly bounded N16R8 trial only.
constexpr bool RTU_WRITE_TESTED=false;
#if defined(ZSDI_BOARD_N16R8)
constexpr bool RTU_WRITE_TRIAL=true;
#else
constexpr bool RTU_WRITE_TRIAL=false;
#endif
