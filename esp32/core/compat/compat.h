/// @file
/// @brief Force-included in every translation unit of the ESP32 tree.
///
/// The shared LwM2M sources under apps/ include "coap_adapter.hpp" and
/// "dtls_adapter.hpp", which pull in ACE, tinydtls and zlib, and use very
/// little of either. The headers included here declare that subset and claim
/// the real headers' include guards, so the real ones expand to nothing and no
/// shared file has to change.
#ifndef ESP32_CORE_COMPAT_COMPAT_H_
#define ESP32_CORE_COMPAT_COMPAT_H_

#include "coap_adapter.h"
#include "dtls_adapter.h"

#endif  // ESP32_CORE_COMPAT_COMPAT_H_
