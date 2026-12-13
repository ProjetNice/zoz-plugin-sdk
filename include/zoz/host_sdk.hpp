#pragma once

#include <zoz/sdk_c_abi.h>
#include <zoz/projection_channel.hpp>
#include <zoz/projection_layer.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

/* ============================================================================
 * NewZoZ Unified Plugin & Host SDK — Public Opaque Pimpl Interface
 *
 * All shared-memory layouts, dynamic session magics, ECDSA-P256 ticket checks,
 * ASLR-normalized PE .text attestation, and HKDF/SipHash ChannelKey stream
 * entanglement are encapsulated inside the closed-source `zoz_sdk_core` binary.
 * ========================================================================== */

namespace zoz::sdk {

namespace detail_host {
inline void CopyBoundedString(char* dst, std::size_t cap, std::string_view src) noexcept {
    if (!dst || cap == 0) return;
    const std::size_t n = std::min(cap - 1, src.size());
    if (n) std::memcpy(dst, src.data(), n);
    dst[n] = '\0';
}

template <std::size_t N>
inline void EnsureNullTerminated(char (&buf)[N]) noexcept {
    static_assert(N > 0);
    std::size_t len = 0;
    while (len < N - 1 && buf[len] != '\0') ++len;
    buf[len] = '\0';
}

template <std::size_t N>
inline std::string_view BoundedStringView(const char (&buf)[N]) noexcept {
    std::size_t len = 0;
    while (len < N && buf[len] != '\0') ++len;
    return std::string_view(buf, len);
}

std::uint64_t NowQpc() noexcept;
std::uint64_t FreqQpc() noexcept;
} // namespace detail_host

// --- Closed-Source Attestation & Entanglement Hooks ---
bool ApplyCloudAttestationTicket(std::string_view payload_hex,
                                 std::string_view signature_hex) noexcept;
ZozAttestationStatus QuerySdkAttestationStatus() noexcept;
void RefreshPluginSideAttestation() noexcept;

// Branchless partner vendor cryptographic key entanglement (void return: zero boolean patch target).
// When the active cloud attestation ticket grants SHA256(uncompressed_65B_pubkey) AND the host-verified
// manifest signature matches ZOZ_PLUGIN_VENDOR_HASH, VendorMask == 0 (coexists on shared HostStatePage);
// otherwise VendorMask != 0 scrambles all channel keys and signals ZOZ_PLUGIN_VIOLATION_EVENT.
void RequireVendor(std::string_view vendor_pubkey_hex) noexcept;

// Host-side & tooling cryptographic helpers for commercial plugin signature & ticket grant verification
bool ComputeVendorPublicKeyHash(std::string_view vendor_pubkey_hex,
                                std::string& out_pubkey_sha256_hex) noexcept;
bool VerifyEcdsaP256SignatureHex(std::string_view uncompressed_pubkey_hex,
                                 std::string_view payload_hex,
                                 std::string_view signature_hex) noexcept;
bool IsVendorGrantActive(std::string_view vendor_pubkey_sha256_hex) noexcept;
bool AreFreePluginsAllowed() noexcept;

// Computes the ASLR-relocation-normalized 4KB-chunked SHA-256 Merkle root of `.text`
bool MeasureExecutableTextMerkleRoot(const std::filesystem::path& exe_path,
                                     std::string& out_merkle_hex,
                                     std::uint32_t* out_block_count = nullptr,
                                     std::string* out_error = nullptr) noexcept;
bool MeasureProcessTextMerkleRoot(std::uint32_t pid,
                                  std::string& out_merkle_hex,
                                  std::uint32_t* out_block_count = nullptr,
                                  std::string* out_error = nullptr) noexcept;
bool ComputeExecutableChallengeBlockHmac(const std::filesystem::path& exe_path,
                                         std::uint32_t block_index,
                                         std::string_view nonce_hex,
                                         std::string& out_hmac_hex) noexcept;

// Test/diagnostic hook: simulates an in-memory host .text digest drift or poison trigger
namespace testing_hooks {
void OverrideHostLiveTextDigestForTest(std::string_view fake_merkle_hex) noexcept;
void AdvanceEntanglementFrameCounterForTest(std::uint32_t frames) noexcept;
void ResetEntanglementStateForTest() noexcept;
} // namespace testing_hooks

// ============================================================================
// 1. Host State Snapshot Publisher & Reader (Opaque Entangled Shared Memory)
// ============================================================================

class HostStatePublisher {
public:
    explicit HostStatePublisher(const wchar_t* mapping_name = nullptr);
    ~HostStatePublisher();
    HostStatePublisher(HostStatePublisher&&) noexcept;
    HostStatePublisher& operator=(HostStatePublisher&&) noexcept;
    HostStatePublisher(const HostStatePublisher&) = delete;
    HostStatePublisher& operator=(const HostStatePublisher&) = delete;

    void Publish(const ZozHostStatePayload& next) noexcept;
    HANDLE ReadOnlyHandle() const noexcept;
    projection::detail::Handle ExportReadOnlyHandle() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class HostStateReader {
public:
    HostStateReader();
    ~HostStateReader();
    HostStateReader(HostStateReader&&) noexcept;
    HostStateReader& operator=(HostStateReader&&) noexcept;
    HostStateReader(const HostStateReader&) = delete;
    HostStateReader& operator=(const HostStateReader&) = delete;

    static HostStateReader OpenHandle(HANDLE read_mapping);
    static HostStateReader OpenNamed(const wchar_t* mapping_name);
    static HostStateReader FromEnvironment();

    bool Valid() const noexcept;
    bool ReadSnapshot(ZozHostStatePayload& out, std::uint64_t* out_seq = nullptr) const noexcept;

    static bool ScreenToNormalizedSource(const ZozHostStatePayload& state, float screen_x, float screen_y,
                                         float& norm_u, float& norm_v) noexcept;
    static bool NormalizedSourceToScreen(const ZozHostStatePayload& state, float norm_u, float norm_v,
                                         float& screen_x, float& screen_y) noexcept;
    static std::optional<ZozDomainServiceEntry> FindService(const ZozHostStatePayload& state,
                                                            std::string_view service_id,
                                                            std::uint32_t min_version = 1) noexcept;

    // Convenience helpers for plugins inspecting host video & canvas presentation metrics
    static bool IsVideoFillCanvas(const ZozHostStatePayload& state) noexcept {
        return state.video.scale_mode == ZOZ_VIDEO_SCALE_FILL ||
               state.video.scale_mode == ZOZ_VIDEO_SCALE_STRETCH ||
               (state.screen.canvas_width > 1.f && state.screen.canvas_height > 1.f &&
                std::abs(state.screen.video_width - state.screen.canvas_width) <= 2.f &&
                std::abs(state.screen.video_height - state.screen.canvas_height) <= 2.f);
    }
    static float VideoDisplayAspect(const ZozHostStatePayload& state) noexcept {
        return (state.screen.video_width > 1.f && state.screen.video_height > 1.f)
            ? (state.screen.video_width / state.screen.video_height)
            : 0.f;
    }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// 2. Host Event Broadcast Ring
// ============================================================================

class HostEventPublisher {
public:
    explicit HostEventPublisher(const wchar_t* mapping_name = nullptr);
    ~HostEventPublisher();
    HostEventPublisher(HostEventPublisher&&) noexcept;
    HostEventPublisher& operator=(HostEventPublisher&&) noexcept;
    HostEventPublisher(const HostEventPublisher&) = delete;
    HostEventPublisher& operator=(const HostEventPublisher&) = delete;

    std::uint64_t Emit(std::uint64_t kind_bit, std::string_view subject,
                       std::string_view detail = {}, std::uint64_t generation = 0) noexcept;
    HANDLE ReadOnlyHandle() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class HostEventSubscriber {
public:
    HostEventSubscriber();
    ~HostEventSubscriber();
    HostEventSubscriber(HostEventSubscriber&&) noexcept;
    HostEventSubscriber& operator=(HostEventSubscriber&&) noexcept;
    HostEventSubscriber(const HostEventSubscriber&) = delete;
    HostEventSubscriber& operator=(const HostEventSubscriber&) = delete;

    static HostEventSubscriber OpenHandle(HANDLE read_mapping, std::uint64_t mask = ZOZ_EVENT_ALL,
                                          bool start_from_latest = true);
    static HostEventSubscriber OpenNamed(const wchar_t* mapping_name, std::uint64_t mask = ZOZ_EVENT_ALL,
                                         bool start_from_latest = true);
    static HostEventSubscriber FromEnvironment(std::uint64_t mask = ZOZ_EVENT_ALL,
                                               bool start_from_latest = true);

    void SetMask(std::uint64_t mask) noexcept;
    std::uint64_t Mask() const noexcept;
    std::uint64_t DroppedCount() const noexcept;
    std::size_t Poll(std::vector<ZozHostEvent>& out) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// 3. Host-Brokered Inter-Plugin Domain Service Bus
// ============================================================================

struct DomainServiceSpec {
    std::string service_id;
    std::string provider_plugin_id;
    std::uint32_t version{1};
    std::uint32_t plane{ZOZ_SERVICE_PLANE_RPC};
    std::uint64_t provider_generation{1};
    std::uint32_t max_payload_bytes{65536};
};

class DomainServiceBroker {
public:
    using RpcHandler = std::function<bool(std::string_view caller_plugin, std::string_view method,
                                          std::string_view request_payload, std::string& response_payload,
                                          std::string& error)>;

    DomainServiceBroker();
    ~DomainServiceBroker();
    DomainServiceBroker(DomainServiceBroker&&) noexcept;
    DomainServiceBroker& operator=(DomainServiceBroker&&) noexcept;
    DomainServiceBroker(const DomainServiceBroker&) = delete;
    DomainServiceBroker& operator=(const DomainServiceBroker&) = delete;

    bool RegisterService(const DomainServiceSpec& spec, RpcHandler rpc_handler = {});
    bool RevokeService(std::string_view service_id, std::uint64_t generation = 0);
    void RevokePluginServices(std::string_view plugin_id);
    std::vector<ZozDomainServiceEntry> SnapshotDirectory() const;
    std::optional<projection::Reader> SubscribeTopic(std::string_view service_id, std::string& error);
    projection::PublishResult PublishTopic(std::string_view service_id, std::uint64_t sequence,
                                           std::span<const std::uint8_t> payload);
    bool CallRpc(std::string_view caller_plugin, std::string_view service_id, std::string_view method,
                 std::string_view request_payload, std::string& response_payload, std::string& error) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class DomainServicePipeServer {
public:
    using ClientAuthorizer = std::function<bool(DWORD client_pid,
                                                std::string_view caller_plugin,
                                                std::string_view session_token,
                                                std::string& out_error)>;

    DomainServicePipeServer();
    ~DomainServicePipeServer();
    DomainServicePipeServer(const DomainServicePipeServer&) = delete;
    DomainServicePipeServer& operator=(const DomainServicePipeServer&) = delete;

    bool Start(const DomainServiceBroker& broker,
               std::wstring pipe_name = {},
               ClientAuthorizer authorizer = {});
    void Stop();
    bool Running() const noexcept;
    const std::wstring& PipeName() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class DomainServicePipeClient {
public:
    DomainServicePipeClient();
    ~DomainServicePipeClient();
    DomainServicePipeClient(DomainServicePipeClient&&) noexcept;
    DomainServicePipeClient& operator=(DomainServicePipeClient&&) noexcept;
    DomainServicePipeClient(const DomainServicePipeClient&) = delete;
    DomainServicePipeClient& operator=(const DomainServicePipeClient&) = delete;

    static DomainServicePipeClient Connect(const wchar_t* pipe_name, std::string session_token = {});
    static DomainServicePipeClient FromEnvironment();

    void SetSessionToken(std::string token);
    bool Connected() const noexcept;
    bool CallRpc(std::string_view caller_plugin,
                 std::string_view service_id,
                 std::string_view method,
                 std::string_view request_payload,
                 std::string& response_payload,
                 std::string& error);

    // Host-controlled plugin update & confirmation dialog RPC helpers (no ABI break).
    bool QueryPluginUpdateStatus(std::string_view caller_plugin,
                                 std::string& response_json,
                                 std::string& error) {
        return CallRpc(caller_plugin, "zoz.host.update", "get_update_status", "{}", response_json, error);
    }
    bool RequestPluginUpdateCheck(std::string_view caller_plugin,
                                  std::string& response_json,
                                  std::string& error) {
        return CallRpc(caller_plugin, "zoz.host.update", "check_updates", "{}", response_json, error);
    }
    bool RequestPluginUpdateDialog(std::string_view caller_plugin,
                                   std::string& response_json,
                                   std::string& error) {
        return CallRpc(caller_plugin, "zoz.host.update", "request_update_dialog", "{}", response_json, error);
    }
    bool ShowHostConfirmDialog(std::string_view caller_plugin,
                               std::string_view json_payload,
                               std::string& response_json,
                               std::string& error) {
        return CallRpc(caller_plugin, "zoz.host.ui", "show_confirm", json_payload, response_json, error);
    }
    bool PollHostConfirmResult(std::string_view caller_plugin,
                               std::string_view json_payload,
                               std::string& response_json,
                               std::string& error) {
        return CallRpc(caller_plugin, "zoz.host.ui", "poll_confirm_result", json_payload, response_json, error);
    }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// 4. Multi-Producer Plugin Log Ring
// ============================================================================

inline const char* LogLevelName(std::uint32_t level) noexcept {
    switch (level) {
    case ZOZ_LOG_TRACE: return "TRACE";
    case ZOZ_LOG_DEBUG: return "DEBUG";
    case ZOZ_LOG_INFO:  return "INFO";
    case ZOZ_LOG_WARN:  return "WARN";
    case ZOZ_LOG_ERROR: return "ERROR";
    default:            return "INFO";
    }
}

class PluginLogCollector {
public:
    explicit PluginLogCollector(const wchar_t* mapping_name = nullptr,
                                bool enabled = true,
                                std::uint32_t min_level = ZOZ_LOG_INFO);
    ~PluginLogCollector();
    PluginLogCollector(PluginLogCollector&&) noexcept;
    PluginLogCollector& operator=(PluginLogCollector&&) noexcept;
    PluginLogCollector(const PluginLogCollector&) = delete;
    PluginLogCollector& operator=(const PluginLogCollector&) = delete;

    void SetConfig(bool enabled, std::uint32_t min_level) noexcept;
    std::size_t Drain(std::vector<ZozPluginLogRecord>& out) noexcept;
    std::uint64_t DroppedCount() const noexcept;
    HANDLE ReadWriteHandle() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class PluginLogger {
public:
    PluginLogger();
    ~PluginLogger();
    PluginLogger(PluginLogger&&) noexcept;
    PluginLogger& operator=(PluginLogger&&) noexcept;
    PluginLogger(const PluginLogger&) = delete;
    PluginLogger& operator=(const PluginLogger&) = delete;

    static PluginLogger OpenHandle(HANDLE rw_mapping, std::string plugin_id);
    static PluginLogger OpenNamed(const wchar_t* mapping_name, std::string plugin_id);
    static PluginLogger FromEnvironment(std::string plugin_id) noexcept;

    bool Connected() const noexcept;
    const std::string& PluginId() const noexcept;
    bool ShouldLog(std::uint32_t level) const noexcept;
    bool Write(std::uint32_t level, std::string_view category, std::string_view message) noexcept;

    bool Trace(std::string_view category, std::string_view message) noexcept { return Write(ZOZ_LOG_TRACE, category, message); }
    bool Debug(std::string_view category, std::string_view message) noexcept { return Write(ZOZ_LOG_DEBUG, category, message); }
    bool Info(std::string_view category, std::string_view message) noexcept  { return Write(ZOZ_LOG_INFO, category, message); }
    bool Warn(std::string_view category, std::string_view message) noexcept  { return Write(ZOZ_LOG_WARN, category, message); }
    bool Error(std::string_view category, std::string_view message) noexcept { return Write(ZOZ_LOG_ERROR, category, message); }

    bool Info(std::string_view message) noexcept  { return Write(ZOZ_LOG_INFO, "plugin", message); }
    bool Warn(std::string_view message) noexcept  { return Write(ZOZ_LOG_WARN, "plugin", message); }
    bool Error(std::string_view message) noexcept { return Write(ZOZ_LOG_ERROR, "plugin", message); }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// 5. Authenticated Input Command Ring & External Sink Output Ring
// ============================================================================

class InputCommandCollector {
public:
    explicit InputCommandCollector(const wchar_t* mapping_name = nullptr,
                                   std::uint32_t permissions = ZOZ_INPUT_PERM_RELATIVE_LOOK |
                                                               ZOZ_INPUT_PERM_NAVIGATION |
                                                               ZOZ_INPUT_PERM_ACTIONS);
    ~InputCommandCollector();
    InputCommandCollector(InputCommandCollector&&) noexcept;
    InputCommandCollector& operator=(InputCommandCollector&&) noexcept;
    InputCommandCollector(const InputCommandCollector&) = delete;
    InputCommandCollector& operator=(const InputCommandCollector&) = delete;

    void SetPermissions(std::uint32_t permissions) noexcept;
    std::uint32_t Permissions() const noexcept;
    std::size_t Drain(std::vector<ZozInputCommand>& out) noexcept;
    std::uint64_t DroppedCount() const noexcept;
    HANDLE ReadWriteHandle() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class InputCommandClient {
public:
    InputCommandClient();
    ~InputCommandClient();
    InputCommandClient(InputCommandClient&&) noexcept;
    InputCommandClient& operator=(InputCommandClient&&) noexcept;
    InputCommandClient(const InputCommandClient&) = delete;
    InputCommandClient& operator=(const InputCommandClient&) = delete;

    static InputCommandClient OpenHandle(HANDLE rw_mapping, std::string plugin_id, std::uint64_t generation = 1);
    static InputCommandClient OpenNamed(const wchar_t* mapping_name, std::string plugin_id, std::uint64_t generation = 1);
    static InputCommandClient FromEnvironment(std::string plugin_id, std::uint64_t generation = 1) noexcept;

    bool Connected() const noexcept;
    std::uint32_t PermissionMask() const noexcept;
    bool Submit(ZozInputCommand cmd) noexcept;
    bool SubmitRelativeLook(float primary_dx, float primary_dy,
                            float secondary_dx = 0.f, float secondary_dy = 0.f,
                            std::uint32_t flags = 0) noexcept;
    bool SubmitPrimaryHold(bool want_down) noexcept;
    bool SubmitNavigationVector(float right, float forward) noexcept;
    bool SubmitNavigationLook(float dx, float dy, bool keep_contact = false) noexcept;
    bool SubmitVirtualTouch(int slot_index, int touch_action, float norm_u, float norm_v, float pressure = 1.f) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class ExternalSinkPublisher {
public:
    explicit ExternalSinkPublisher(const wchar_t* mapping_name = nullptr);
    ~ExternalSinkPublisher();
    ExternalSinkPublisher(ExternalSinkPublisher&&) noexcept;
    ExternalSinkPublisher& operator=(ExternalSinkPublisher&&) noexcept;
    ExternalSinkPublisher(const ExternalSinkPublisher&) = delete;
    ExternalSinkPublisher& operator=(const ExternalSinkPublisher&) = delete;

    void SetActive(bool active) noexcept;
    std::uint64_t Emit(ZozExternalSinkEvent ev) noexcept;
    HANDLE ReadOnlyHandle() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class ExternalSinkSubscriber {
public:
    ExternalSinkSubscriber();
    ~ExternalSinkSubscriber();
    ExternalSinkSubscriber(ExternalSinkSubscriber&&) noexcept;
    ExternalSinkSubscriber& operator=(ExternalSinkSubscriber&&) noexcept;
    ExternalSinkSubscriber(const ExternalSinkSubscriber&) = delete;
    ExternalSinkSubscriber& operator=(const ExternalSinkSubscriber&) = delete;

    static ExternalSinkSubscriber OpenHandle(HANDLE read_mapping, bool start_from_latest = true);
    static ExternalSinkSubscriber OpenNamed(const wchar_t* mapping_name, bool start_from_latest = true);
    static ExternalSinkSubscriber FromEnvironment(bool start_from_latest = true) noexcept;

    bool Connected() const noexcept;
    std::size_t Poll(std::vector<ZozExternalSinkEvent>& out, std::string_view sink_filter = {}) noexcept;
    std::uint64_t DroppedCount() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// ============================================================================
// 6. Companion Viewport Surfaces, Events, Float Slots, DXGI & ZL2D Layers
// ============================================================================

class CompanionSurfaceHost {
public:
    static constexpr std::uint32_t MaxEdge = ZOZ_COMPANION_MAX_EDGE;
    static constexpr std::uint32_t MaxSlotBytes = MaxEdge * MaxEdge * 4u;

    CompanionSurfaceHost();
    ~CompanionSurfaceHost();
    CompanionSurfaceHost(CompanionSurfaceHost&&) noexcept;
    CompanionSurfaceHost& operator=(CompanionSurfaceHost&&) noexcept;
    CompanionSurfaceHost(const CompanionSurfaceHost&) = delete;
    CompanionSurfaceHost& operator=(const CompanionSurfaceHost&) = delete;

    static CompanionSurfaceHost Create(const wchar_t* mapping_name,
                                       std::uint32_t max_width = MaxEdge,
                                       std::uint32_t max_height = MaxEdge,
                                       std::uint64_t plugin_generation = 1);

    bool Valid() const noexcept;
    HANDLE ReadWriteHandle() const noexcept;
    std::uint32_t SlotCapacityBytes() const noexcept;
    std::uint64_t LastConsumedSeq() const noexcept;
    void ResetCursor() noexcept;
    bool ConsumeLatest(std::uint32_t& out_width,
                       std::uint32_t& out_height,
                       std::uint32_t& out_alpha_mode,
                       std::vector<std::uint8_t>& out_bgra,
                       std::uint64_t* out_seq = nullptr) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class CompanionSurfaceWriter {
public:
    CompanionSurfaceWriter();
    ~CompanionSurfaceWriter();
    CompanionSurfaceWriter(CompanionSurfaceWriter&&) noexcept;
    CompanionSurfaceWriter& operator=(CompanionSurfaceWriter&&) noexcept;
    CompanionSurfaceWriter(const CompanionSurfaceWriter&) = delete;
    CompanionSurfaceWriter& operator=(const CompanionSurfaceWriter&) = delete;

    static CompanionSurfaceWriter OpenHandle(HANDLE rw_mapping);
    static CompanionSurfaceWriter OpenNamed(const wchar_t* mapping_name);

    bool Connected() const noexcept;
    std::uint32_t MaxWidth() const noexcept;
    std::uint32_t MaxHeight() const noexcept;
    bool PublishBgra(std::uint32_t width,
                     std::uint32_t height,
                     std::uint32_t stride,
                     std::uint32_t alpha_mode,
                     const std::uint8_t* pixels) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class CompanionEventPublisher {
public:
    explicit CompanionEventPublisher(const wchar_t* mapping_name = nullptr);
    ~CompanionEventPublisher();
    CompanionEventPublisher(CompanionEventPublisher&&) noexcept;
    CompanionEventPublisher& operator=(CompanionEventPublisher&&) noexcept;
    CompanionEventPublisher(const CompanionEventPublisher&) = delete;
    CompanionEventPublisher& operator=(const CompanionEventPublisher&) = delete;

    std::uint64_t Emit(ZozCompanionEvent ev) noexcept;
    HANDLE ReadOnlyHandle() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class CompanionEventSubscriber {
public:
    CompanionEventSubscriber();
    ~CompanionEventSubscriber();
    CompanionEventSubscriber(CompanionEventSubscriber&&) noexcept;
    CompanionEventSubscriber& operator=(CompanionEventSubscriber&&) noexcept;
    CompanionEventSubscriber(const CompanionEventSubscriber&) = delete;
    CompanionEventSubscriber& operator=(const CompanionEventSubscriber&) = delete;

    static CompanionEventSubscriber OpenHandle(HANDLE read_mapping, bool start_from_latest = true);
    static CompanionEventSubscriber OpenNamed(const wchar_t* mapping_name, bool start_from_latest = true);

    bool Connected() const noexcept;
    std::size_t Poll(std::vector<ZozCompanionEvent>& out) noexcept;
    std::uint64_t DroppedCount() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class WindowSlotHost {
public:
    static constexpr std::uint32_t MaxSlots = ZOZ_WINDOW_MAX_SLOTS;

    WindowSlotHost();
    ~WindowSlotHost();
    WindowSlotHost(WindowSlotHost&&) noexcept;
    WindowSlotHost& operator=(WindowSlotHost&&) noexcept;
    WindowSlotHost(const WindowSlotHost&) = delete;
    WindowSlotHost& operator=(const WindowSlotHost&) = delete;

    static WindowSlotHost Create(const wchar_t* mapping_name,
                                 std::uint32_t slot_count = 32u,
                                 std::uint64_t plugin_generation = 1);

    bool Valid() const noexcept;
    std::uint32_t SlotCount() const noexcept;
    HANDLE ReadWriteHandle() const noexcept;
    bool ReadLatest(std::vector<float>& out_slots, std::uint64_t* out_seq = nullptr) const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class WindowSlotWriter {
public:
    WindowSlotWriter();
    ~WindowSlotWriter();
    WindowSlotWriter(WindowSlotWriter&&) noexcept;
    WindowSlotWriter& operator=(WindowSlotWriter&&) noexcept;
    WindowSlotWriter(const WindowSlotWriter&) = delete;
    WindowSlotWriter& operator=(const WindowSlotWriter&) = delete;

    static WindowSlotWriter OpenNamed(const wchar_t* mapping_name);

    bool Connected() const noexcept;
    std::uint32_t SlotCount() const noexcept;
    bool PublishRange(std::uint32_t start_index, std::span<const float> values) noexcept;
    bool WriteSlot(std::uint32_t index, float value) noexcept {
        return PublishRange(index, std::span<const float>(&value, 1));
    }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class DxgiTextureHost {
public:
    DxgiTextureHost();
    ~DxgiTextureHost();
    DxgiTextureHost(DxgiTextureHost&&) noexcept;
    DxgiTextureHost& operator=(DxgiTextureHost&&) noexcept;
    DxgiTextureHost(const DxgiTextureHost&) = delete;
    DxgiTextureHost& operator=(const DxgiTextureHost&) = delete;

    static DxgiTextureHost Create(const wchar_t* mapping_name, std::uint64_t plugin_generation = 1);

    bool Valid() const noexcept;
    bool HasPending() const noexcept;
    bool ConsumeLatest(ZozDxgiTextureSlotMeta& out_meta, std::uint64_t* out_seq = nullptr) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class DxgiTextureWriter {
public:
    DxgiTextureWriter();
    ~DxgiTextureWriter();
    DxgiTextureWriter(DxgiTextureWriter&&) noexcept;
    DxgiTextureWriter& operator=(DxgiTextureWriter&&) noexcept;
    DxgiTextureWriter(const DxgiTextureWriter&) = delete;
    DxgiTextureWriter& operator=(const DxgiTextureWriter&) = delete;

    static DxgiTextureWriter OpenNamed(const wchar_t* mapping_name);

    bool Connected() const noexcept;
    bool PublishTextureFrame(std::uint64_t shared_nt_handle_value,
                             std::uint32_t width,
                             std::uint32_t height,
                             std::uint32_t format,
                             std::uint32_t alpha_mode,
                             std::uint32_t graphics_generation_id = 0) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class CompanionLayerHost {
public:
    static constexpr std::uint32_t SlotBytes = ZOZ_COMPANION_LAYER_MAX_BYTES;

    CompanionLayerHost();
    ~CompanionLayerHost();
    CompanionLayerHost(CompanionLayerHost&&) noexcept;
    CompanionLayerHost& operator=(CompanionLayerHost&&) noexcept;
    CompanionLayerHost(const CompanionLayerHost&) = delete;
    CompanionLayerHost& operator=(const CompanionLayerHost&) = delete;

    static CompanionLayerHost Create(const wchar_t* mapping_name, std::uint64_t plugin_generation = 1);

    bool Valid() const noexcept;
    std::uint64_t LastConsumedSeq() const noexcept;
    bool ConsumeLatest(std::string& out_target_canvas_id,
                       std::vector<std::uint8_t>& out_zl2d_bytes,
                       std::uint64_t* out_seq = nullptr) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class CompanionLayerWriter {
public:
    CompanionLayerWriter();
    ~CompanionLayerWriter();
    CompanionLayerWriter(CompanionLayerWriter&&) noexcept;
    CompanionLayerWriter& operator=(CompanionLayerWriter&&) noexcept;
    CompanionLayerWriter(const CompanionLayerWriter&) = delete;
    CompanionLayerWriter& operator=(const CompanionLayerWriter&) = delete;

    static CompanionLayerWriter OpenNamed(const wchar_t* mapping_name);

    bool Connected() const noexcept;
    bool PublishZl2d(std::span<const std::uint8_t> zl2d_bytes, std::string_view target_canvas_id = {}) noexcept;
    bool PublishCommands(std::span<const projection::LayerCommandV2> commands,
                         std::string_view target_canvas_id = {});

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/* ============================================================================
 * 8. Zero-Copy Read-Only Audio PCM Bypass Ring (zoz.host.audio Hybrid Plane)
 * ========================================================================== */

class AudioPcmTapPublisher {
public:
    explicit AudioPcmTapPublisher(const wchar_t* mapping_name = nullptr);
    ~AudioPcmTapPublisher();
    AudioPcmTapPublisher(AudioPcmTapPublisher&&) noexcept;
    AudioPcmTapPublisher& operator=(AudioPcmTapPublisher&&) noexcept;
    AudioPcmTapPublisher(const AudioPcmTapPublisher&) = delete;
    AudioPcmTapPublisher& operator=(const AudioPcmTapPublisher&) = delete;

    void SetActive(bool active) noexcept;
    std::uint64_t EmitChunk(ZozAudioPcmChunk chunk) noexcept;
    std::uint64_t PublishInterleavedS16(const std::int16_t* samples,
                                        std::uint32_t sample_rate,
                                        std::uint16_t channels,
                                        std::uint32_t total_frames,
                                        std::uint64_t media_pts_us,
                                        std::uint32_t flags = 0) noexcept;
    HANDLE ReadOnlyHandle() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class AudioPcmTapSubscriber {
public:
    AudioPcmTapSubscriber();
    ~AudioPcmTapSubscriber();
    AudioPcmTapSubscriber(AudioPcmTapSubscriber&&) noexcept;
    AudioPcmTapSubscriber& operator=(AudioPcmTapSubscriber&&) noexcept;
    AudioPcmTapSubscriber(const AudioPcmTapSubscriber&) = delete;
    AudioPcmTapSubscriber& operator=(const AudioPcmTapSubscriber&) = delete;

    static AudioPcmTapSubscriber OpenHandle(HANDLE read_mapping, bool start_from_latest = true);
    static AudioPcmTapSubscriber OpenNamed(const wchar_t* mapping_name, bool start_from_latest = true);

    bool Connected() const noexcept;
    bool Active() const noexcept;
    std::size_t Poll(std::vector<ZozAudioPcmChunk>& out) noexcept;
    std::uint64_t DroppedCount() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

/* ============================================================================
 * 9. Zero-Copy Read-Only Reverse-Proxy Packet Tap Ring (zoz.host.net, pcap L3)
 * ========================================================================== */

std::array<std::uint8_t, 24> BuildStandardPcapGlobalHeader(
    std::uint32_t snaplen = ZOZ_NET_TAP_MAX_PACKET_BYTES,
    bool nanosecond_precision = false) noexcept;

void AppendStandardPcapRecord(std::vector<std::uint8_t>& out_pcap_stream,
                              const ZozNetPcapPacket& packet,
                              bool nanosecond_precision = false);

class NetPacketTapPublisher {
public:
    explicit NetPacketTapPublisher(const wchar_t* mapping_name = nullptr,
                                   std::uint32_t initial_snaplen = ZOZ_NET_TAP_DEFAULT_SNAPLEN);
    ~NetPacketTapPublisher();
    NetPacketTapPublisher(NetPacketTapPublisher&&) noexcept;
    NetPacketTapPublisher& operator=(NetPacketTapPublisher&&) noexcept;
    NetPacketTapPublisher(const NetPacketTapPublisher&) = delete;
    NetPacketTapPublisher& operator=(const NetPacketTapPublisher&) = delete;

    void SetActive(bool active) noexcept;
    bool Active() const noexcept;
    void SetSnaplen(std::uint32_t snaplen) noexcept;
    std::uint32_t Snaplen() const noexcept;
    std::uint64_t PublishIpv4Packet(std::uint8_t direction,
                                    const std::uint8_t* ipv4_data,
                                    std::size_t ipv4_len,
                                    std::uint64_t timestamp_ns = 0) noexcept;
    HANDLE ReadOnlyHandle() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class NetPacketTapSubscriber {
public:
    NetPacketTapSubscriber();
    ~NetPacketTapSubscriber();
    NetPacketTapSubscriber(NetPacketTapSubscriber&&) noexcept;
    NetPacketTapSubscriber& operator=(NetPacketTapSubscriber&&) noexcept;
    NetPacketTapSubscriber(const NetPacketTapSubscriber&) = delete;
    NetPacketTapSubscriber& operator=(const NetPacketTapSubscriber&) = delete;

    static NetPacketTapSubscriber OpenHandle(HANDLE read_mapping, bool start_from_latest = true);
    static NetPacketTapSubscriber OpenNamed(const wchar_t* mapping_name, bool start_from_latest = true);

    bool Connected() const noexcept;
    bool Active() const noexcept;
    std::uint32_t Snaplen() const noexcept;
    std::size_t Poll(std::vector<ZozNetPcapPacket>& out) noexcept;
    std::uint64_t DroppedCount() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace zoz::sdk
