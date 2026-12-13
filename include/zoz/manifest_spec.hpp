#pragma once

#include <zoz/setting_color.hpp>
#include <zoz/setting_curve.hpp>
#include <json.hpp>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>

namespace zoz::sdk::manifest {

inline constexpr std::uint32_t kHostApiVersion = 2u;

// Canonical manifest schema identifiers
inline constexpr std::string_view kSchemaDataProviderV1 = "zoz-data-provider/v1";
inline constexpr std::string_view kSchemaPluginV1       = "zoz-plugin/v1";
inline constexpr std::string_view kSchemaPluginV2       = "zoz-plugin/v2";
inline constexpr std::string_view kSchemaPluginV3       = "zoz-plugin/v3";
inline constexpr std::string_view kSignatureSchemaV1    = "zoz-plugin-signature/v1";

// Canonical capability identifiers (capabilities[].id)
namespace capability {
inline constexpr std::string_view kDeclarativePage   = "declarative-page";
inline constexpr std::string_view kNativePage        = "native-page";
inline constexpr std::string_view kScene             = "scene";
inline constexpr std::string_view kSceneLayer        = "scene-layer";
inline constexpr std::string_view kMacroActions      = "macro-actions";
inline constexpr std::string_view kProjectionChannel = "projection-channel";
inline constexpr std::string_view kCompanionWindow   = "companion-window";
inline constexpr std::string_view kWorkbenchPage     = "workbench-page";
inline constexpr std::string_view kDynamicUi         = "dynamic-ui";
inline constexpr std::string_view kBackgroundService = "background-service";
inline constexpr std::string_view kAndroidPlugin     = "android-plugin";
} // namespace capability

// Curated linear vector icon identifiers for workbench_page.icon
namespace workbench_icon {
inline constexpr std::string_view kPlugins     = "plugins";
inline constexpr std::string_view kDashboard   = "dashboard";
inline constexpr std::string_view kDevices     = "devices";
inline constexpr std::string_view kMedia       = "media";
inline constexpr std::string_view kKeymap      = "keymap";
inline constexpr std::string_view kOverlay     = "overlay";
inline constexpr std::string_view kDiagnostics = "diagnostics";
inline constexpr std::string_view kSettings    = "settings";
inline constexpr std::string_view kSliders     = "sliders";
inline constexpr std::string_view kVolume      = "volume";
inline constexpr std::string_view kEye         = "eye";
inline constexpr std::string_view kRadar       = "radar";
inline constexpr std::string_view kCpu         = "cpu";
inline constexpr std::string_view kSparkles    = "sparkles";
inline constexpr std::string_view kTerminal    = "terminal";
} // namespace workbench_icon

// Canonical least-privilege permission identifiers (permissions[])
namespace permission {
inline constexpr std::string_view kVideoRoiRead        = "video.roi_read";
inline constexpr std::string_view kVideoRoiConfigure   = "video.roi_configure";
inline constexpr std::string_view kInputRelativeLook   = "input.relative_look";
inline constexpr std::string_view kInputNavigation     = "input.navigation";
inline constexpr std::string_view kInputMacroTrigger   = "input.macro_trigger";
inline constexpr std::string_view kInputExternalSink   = "input.external_sink";
inline constexpr std::string_view kCompanionUsbChannel = "companion.usb_channel";
inline constexpr std::string_view kAudioPcmRead         = "audio.pcm_read";
inline constexpr std::string_view kNetworkLoopback      = "network.loopback";
inline constexpr std::string_view kNetworkPacketTapRead = "network.packet_tap_read";
inline constexpr std::string_view kAndroidInputInject   = "android.input.inject";
inline constexpr std::string_view kAndroidOverlayHud    = "android.overlay.hud";
inline constexpr std::string_view kAndroidTelemetryRead = "android.telemetry.read";
inline constexpr std::string_view kAndroidSensorMotion  = "android.sensor.motion";
inline constexpr std::string_view kAndroidEncoderTune   = "android.encoder.tune";
inline constexpr std::string_view kAndroidStorageKv     = "android.storage.kv";
inline constexpr std::string_view kAndroidClipboardIme  = "android.clipboard_ime";
inline constexpr std::string_view kAndroidNetworkHttps  = "android.network.https";
inline constexpr std::string_view kAndroidSocketLocal   = "android.socket.local";
} // namespace permission

// Canonical marketplace categories (category)
namespace category {
inline constexpr std::string_view kVision    = "vision";
inline constexpr std::string_view kScene     = "scene";
inline constexpr std::string_view kOverlay   = "overlay";
inline constexpr std::string_view kAudio     = "audio";
inline constexpr std::string_view kInput     = "input";
inline constexpr std::string_view kHardware  = "hardware";
inline constexpr std::string_view kTelemetry = "telemetry";
inline constexpr std::string_view kUtility   = "utility";
} // namespace category

// Canonical resource profiles (resource_profile)
namespace resource_profile {
inline constexpr std::string_view kComputeRealtime      = "compute_realtime";
inline constexpr std::string_view kCompanionInteractive = "companion_interactive";
inline constexpr std::string_view kBackgroundLow        = "background_low";
} // namespace resource_profile

// Canonical partner vendor commercial licensing constants (commercial_auth)
namespace commercial_auth {
inline constexpr std::string_view kModeVendorLicense      = "vendor_license";
inline constexpr std::string_view kEnvPluginVendorHash    = "ZOZ_PLUGIN_VENDOR_HASH";
inline constexpr std::string_view kEnvPluginUntrustedFree = "ZOZ_PLUGIN_UNTRUSTED_FREE";
inline constexpr std::string_view kEnvViolationEvent      = "ZOZ_PLUGIN_VIOLATION_EVENT";
} // namespace commercial_auth

// Helper for plugin workers to read resolved settings injected via ZOZ_PLUGIN_SETTINGS_JSON
// merged over defaults declared in local plugin.json.
class PluginRuntimeSettings {
public:
    PluginRuntimeSettings() = default;
    explicit PluginRuntimeSettings(nlohmann::json values) : values_(std::move(values)) {}

    static PluginRuntimeSettings FromEnvironment(const char* manifest_path = "plugin.json") {
        nlohmann::json merged = nlohmann::json::object();
        if (manifest_path && *manifest_path) {
            std::ifstream f(manifest_path, std::ios::binary);
            if (f) {
                const auto doc = nlohmann::json::parse(f, nullptr, false);
                if (doc.is_object() && doc.contains("settings") && doc["settings"].is_array()) {
                    for (const auto& item : doc["settings"]) {
                        if (item.is_object() && item.contains("key") && item["key"].is_string() &&
                            item.contains("default")) {
                            merged[item["key"].get<std::string>()] = item["default"];
                        }
                    }
                }
            }
        }
#ifdef _WIN32
        const DWORD need = GetEnvironmentVariableA("ZOZ_PLUGIN_SETTINGS_JSON", nullptr, 0);
        if (need > 1) {
            std::string raw(need - 1, '\0');
            if (GetEnvironmentVariableA("ZOZ_PLUGIN_SETTINGS_JSON", raw.data(), need) == need - 1) {
                const auto env_doc = nlohmann::json::parse(raw, nullptr, false);
                if (env_doc.is_object()) {
                    for (const auto& [k, v] : env_doc.items()) merged[k] = v;
                }
            }
        }
#else
        if (const char* env_raw = std::getenv("ZOZ_PLUGIN_SETTINGS_JSON"); env_raw && *env_raw) {
            const auto env_doc = nlohmann::json::parse(env_raw, nullptr, false);
            if (env_doc.is_object()) {
                for (const auto& [k, v] : env_doc.items()) merged[k] = v;
            }
        }
#endif
        return PluginRuntimeSettings(std::move(merged));
    }

    [[nodiscard]] const nlohmann::json& Raw() const noexcept { return values_; }

    [[nodiscard]] bool GetBool(std::string_view key, bool fallback = false) const {
        const auto it = values_.find(key);
        return (it != values_.end() && it->is_boolean()) ? it->get<bool>() : fallback;
    }

    [[nodiscard]] std::int64_t GetInt(std::string_view key, std::int64_t fallback = 0) const {
        const auto it = values_.find(key);
        return (it != values_.end() && it->is_number_integer()) ? it->get<std::int64_t>() : fallback;
    }

    [[nodiscard]] double GetNumber(std::string_view key, double fallback = 0.0) const {
        const auto it = values_.find(key);
        return (it != values_.end() && it->is_number()) ? it->get<double>() : fallback;
    }

    [[nodiscard]] std::string GetString(std::string_view key, std::string_view fallback = {}) const {
        const auto it = values_.find(key);
        return (it != values_.end() && it->is_string()) ? it->get<std::string>() : std::string(fallback);
    }

    [[nodiscard]] std::optional<SettingRgba> GetColor(std::string_view key) const {
        const auto it = values_.find(key);
        if (it == values_.end() || !it->is_string()) return std::nullopt;
        return ParseSettingColor(it->get_ref<const std::string&>());
    }

    [[nodiscard]] std::optional<SettingCurve> GetCurve(std::string_view key) const {
        const auto it = values_.find(key);
        if (it == values_.end() || !it->is_string()) return std::nullopt;
        return ParseSettingCurve(it->get_ref<const std::string&>());
    }

private:
    nlohmann::json values_ = nlohmann::json::object();
};

} // namespace zoz::sdk::manifest
