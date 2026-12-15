#pragma once
// Compile-time only: never allow an installed unit to switch physical pins via HTTP.
#if defined(ZSDI_BOARD_XIAO) && defined(ZSDI_BOARD_N16R8)
#error Exactly one hardware profile must be selected
#elif defined(ZSDI_BOARD_N16R8)
constexpr int RTU_PORT=0, RTU_TX_PIN=43, RTU_RX_PIN=44, SDA_PIN=5, SCL_PIN=6;
constexpr int STATUS_RGB_PIN=48;
constexpr const char* BOARD_ID="n16r8";
constexpr const char* TRANSPORT_ID="ch343p_uart0";
#define ZSDI_IMAGE_PROFILE "ZSDI_HW_PROFILE=n16r8;"
#elif defined(ZSDI_BOARD_XIAO)
constexpr int RTU_PORT=1, RTU_TX_PIN=1, RTU_RX_PIN=2, SDA_PIN=5, SCL_PIN=6;
constexpr const char* BOARD_ID="xiao-esp32s3";
constexpr const char* TRANSPORT_ID="ch343p_uart1";
#define ZSDI_IMAGE_PROFILE "ZSDI_HW_PROFILE=xiao-esp32s3;"
#else
#error Select a supported hardware profile in platformio.ini
#endif
// Referenced at runtime by the status API and OTA image verifier.
inline constexpr char IMAGE_PROFILE[]=ZSDI_IMAGE_PROFILE;
