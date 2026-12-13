#pragma once

/* ============================================================================
 * NewZoZ Closed-Source Plugin SDK — Canonical Public Opaque C Header
 *
 * Third-party C / Rust / Go / C# plugin authors include this header and link
 * against zoz_sdk_bridge.dll (dynamic FFI) or zoz_sdk_core.lib (C++ static).
 * Underlying shared-memory pages, ring headers, dynamic session magics, and
 * cryptographic ChannelKey entanglement remain strictly internal to the SDK.
 * ========================================================================== */

#include <zoz/sdk_bridge_c.h>
