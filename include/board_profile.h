#pragma once
constexpr int RTU_PORT=0, RTU_TX_PIN=43, RTU_RX_PIN=44, SDA_PIN=5, SCL_PIN=6;
constexpr int STATUS_RGB_PIN=48;
constexpr const char* BOARD_ID="n16r8";
constexpr const char* TRANSPORT_ID="ch343p_uart0";
#define ZSDI_IMAGE_PROFILE "ZSDI_HW_PROFILE=n16r8;"
inline constexpr char IMAGE_PROFILE[]=ZSDI_IMAGE_PROFILE;
