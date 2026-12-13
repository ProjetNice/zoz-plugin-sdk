#pragma once

#include <zoz/host_sdk.hpp>
#include <json.hpp>

#include <array>
#include <atomic>
#include <cstdint>
#include <exception>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

/* ============================================================================
 * NewZoZ Declarative Plugin Version, Entity (DTO/SHM) & Interface Attributes
 *
 * Single Source of Truth for:
 *   1. Plugin identity & SemVer declaration (`ZOZ_ATTR_PLUGIN_VERSION`)
 *   2. Typed Entity structs (`ZOZ_ENTITY_BEGIN` for JSON DTOs + `ZOZ_SHM_STRUCT_BEGIN` for SHM)
 *   3. Typed RPC Interface signatures (`ZOZ_ATTR_RPC_TYPED` + `ServiceProviderRunner::OnTyped`)
 *   4. Version-pinned cross-plugin dependencies (`ZOZ_ATTR_CONSUMES_PLUGIN`)
 * ========================================================================== */

namespace zoz::sdk {

struct VoidEntity {
    friend void to_json(nlohmann::json& j, const VoidEntity&) { j = nlohmann::json::object(); }
    friend void from_json(const nlohmann::json&, VoidEntity&) {}
};

} // namespace zoz::sdk

namespace zoz::sdk::contract {

template <typename T>
struct IsStdVector : std::false_type {};
template <typename T, typename A>
struct IsStdVector<std::vector<T, A>> : std::true_type {};

template <typename T>
struct IsStdArray : std::false_type {};
template <typename T, std::size_t N>
struct IsStdArray<std::array<T, N>> : std::true_type {};

template <typename T>
struct IsStdOptional : std::false_type {};
template <typename T>
struct IsStdOptional<std::optional<T>> : std::true_type {};

template <typename T>
constexpr const char* WireTypeName() noexcept {
    using U = std::remove_cv_t<std::remove_reference_t<T>>;
    if constexpr (std::is_same_v<U, bool>) return "bool";
    else if constexpr (std::is_same_v<U, std::int8_t> || std::is_same_v<U, signed char>) return "int8";
    else if constexpr (std::is_same_v<U, std::uint8_t> || std::is_same_v<U, unsigned char>) return "uint8";
    else if constexpr (std::is_same_v<U, std::int16_t>) return "int16";
    else if constexpr (std::is_same_v<U, std::uint16_t>) return "uint16";
    else if constexpr (std::is_same_v<U, std::int32_t>) return "int32";
    else if constexpr (std::is_same_v<U, std::uint32_t>) return "uint32";
    else if constexpr (std::is_same_v<U, std::int64_t>) return "int64";
    else if constexpr (std::is_same_v<U, std::uint64_t>) return "uint64";
    else if constexpr (std::is_same_v<U, float>) return "float32";
    else if constexpr (std::is_same_v<U, double>) return "float64";
    else if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) return "string";
    else if constexpr (std::is_same_v<U, nlohmann::json>) return "object";
    else if constexpr (IsStdVector<U>::value || IsStdArray<U>::value) return "array";
    else if constexpr (IsStdOptional<U>::value) return WireTypeName<typename U::value_type>();
    else if constexpr (std::is_array_v<U>) {
        using Elem = std::remove_cv_t<std::remove_extent_t<U>>;
        if constexpr (std::is_same_v<Elem, char>) return "char[]";
        else if constexpr (std::is_same_v<Elem, float>) return "float32[]";
        else if constexpr (std::is_same_v<Elem, std::uint8_t>) return "uint8[]";
        else if constexpr (std::is_same_v<Elem, std::int16_t>) return "int16[]";
        else if constexpr (std::is_same_v<Elem, std::uint32_t>) return "uint32[]";
        else return "array";
    } else {
        return "object";
    }
}

struct CapabilityAttr {
    std::string id;
    std::uint32_t min_version{1};
    std::uint32_t max_version{1};
};

struct EntityFieldAttr {
    std::string name;
    std::string type;
    bool required{true};
    std::string description;
};

struct EntityAttr {
    std::string name;
    std::string kind{"dto"}; // "dto" | "shm-struct"
    std::string summary;
    std::uint32_t cadence_hz{0};
    std::vector<EntityFieldAttr> fields;
};

struct RpcMethodAttr {
    std::string name;
    std::string summary;
    std::string request_schema{"{}"};
    std::string response_schema{"{}"};
    std::string example_request{"{}"};
    std::string example_response{"{}"};
    std::string request_entity;
    std::string response_entity;
};

struct ShmFieldAttr {
    std::string name;
    std::string type;
    std::string description;
};

struct ShmStructAttr {
    std::string struct_name;
    std::string format{"c-struct"};
    std::uint32_t cadence_hz{60};
    std::vector<ShmFieldAttr> fields;
};

struct ServiceAttr {
    std::string service_id;
    std::uint32_t version{1};
    std::string plane{"rpc"};
    std::uint32_t max_payload_bytes{65536};
    std::string summary;
    std::vector<std::string> required_permissions;
    std::vector<RpcMethodAttr> methods;
    std::vector<EntityAttr> entities;
    bool has_shm_schema{false};
    ShmStructAttr shm_schema{};
};

struct ConsumesAttr {
    std::string service_id;
    std::uint32_t min_version{1};
    bool optional{false};
    std::string purpose;
    std::string target_plugin;
    std::string min_plugin_version;
};

struct MacroActionAttr {
    std::string id;
    std::string label;
    std::string summary;
};

class ContractRegistry {
public:
    static ContractRegistry& Instance() {
        static ContractRegistry reg;
        return reg;
    }

    int RegisterPluginIdentity(std::string plugin_id, std::string version, std::string name = {}) {
        std::lock_guard lock(mutex_);
        if (!plugin_id.empty()) plugin_id_ = std::move(plugin_id);
        if (!version.empty()) plugin_version_ = std::move(version);
        if (!name.empty()) plugin_name_ = std::move(name);
        return 1;
    }

    int RegisterPluginVersion(std::string version) {
        std::lock_guard lock(mutex_);
        plugin_version_ = std::move(version);
        return 1;
    }

    std::string PluginVersion() const {
        std::lock_guard lock(mutex_);
        return plugin_version_;
    }

    int RegisterCapability(std::string id, std::uint32_t min_v, std::uint32_t max_v) {
        std::lock_guard lock(mutex_);
        for (auto& c : capabilities_) {
            if (c.id == id) {
                c.min_version = min_v;
                c.max_version = max_v;
                return 1;
            }
        }
        capabilities_.push_back(CapabilityAttr{std::move(id), min_v, max_v});
        return 1;
    }

    int RegisterPermission(std::string perm) {
        std::lock_guard lock(mutex_);
        for (const auto& existing : permissions_) {
            if (existing == perm) return 1;
        }
        permissions_.push_back(std::move(perm));
        return 1;
    }

    int RegisterService(std::string service_id, std::uint32_t version, std::string plane,
                        std::uint32_t max_bytes, std::string summary) {
        std::lock_guard lock(mutex_);
        auto& svc = EnsureServiceLocked(service_id);
        svc.version = version;
        svc.plane = std::move(plane);
        svc.max_payload_bytes = max_bytes;
        if (!summary.empty()) svc.summary = std::move(summary);
        return 1;
    }

    int RegisterServicePermission(std::string service_id, std::string perm) {
        std::lock_guard lock(mutex_);
        auto& svc = EnsureServiceLocked(service_id);
        for (const auto& existing : svc.required_permissions) {
            if (existing == perm) return 1;
        }
        svc.required_permissions.push_back(std::move(perm));
        return 1;
    }

    int RegisterEntity(std::string service_id, std::string entity_name, std::string kind,
                       std::string summary, std::uint32_t cadence_hz = 0) {
        std::lock_guard lock(mutex_);
        auto& ent = EnsureEntityLocked(EnsureServiceLocked(service_id), entity_name);
        ent.kind = std::move(kind);
        if (!summary.empty()) ent.summary = std::move(summary);
        ent.cadence_hz = cadence_hz;
        return 1;
    }

    int RegisterEntityField(std::string service_id, std::string entity_name,
                            std::string field_name, std::string field_type,
                            bool required, std::string description) {
        std::lock_guard lock(mutex_);
        auto& ent = EnsureEntityLocked(EnsureServiceLocked(service_id), entity_name);
        for (auto& f : ent.fields) {
            if (f.name == field_name) {
                f.type = std::move(field_type);
                f.required = required;
                f.description = std::move(description);
                return 1;
            }
        }
        ent.fields.push_back(EntityFieldAttr{
            std::move(field_name), std::move(field_type), required, std::move(description)});
        return 1;
    }

    int RegisterRpcMethod(std::string service_id, RpcMethodAttr method) {
        std::lock_guard lock(mutex_);
        auto& svc = EnsureServiceLocked(service_id);
        for (auto& m : svc.methods) {
            if (m.name == method.name) {
                m = std::move(method);
                return 1;
            }
        }
        svc.methods.push_back(std::move(method));
        return 1;
    }

    int RegisterShmStruct(std::string service_id, std::string struct_name, std::uint32_t cadence_hz,
                          std::string format = "c-struct") {
        std::lock_guard lock(mutex_);
        auto& svc = EnsureServiceLocked(service_id);
        svc.has_shm_schema = true;
        svc.shm_schema.struct_name = struct_name;
        svc.shm_schema.cadence_hz = cadence_hz;
        svc.shm_schema.format = std::move(format);
        auto& ent = EnsureEntityLocked(svc, struct_name);
        ent.kind = "shm-struct";
        ent.cadence_hz = cadence_hz;
        return 1;
    }

    int RegisterShmField(std::string service_id, std::string struct_name,
                         std::string field_name, std::string field_type, std::string description) {
        std::lock_guard lock(mutex_);
        auto& svc = EnsureServiceLocked(service_id);
        svc.has_shm_schema = true;
        if (svc.shm_schema.struct_name.empty()) {
            svc.shm_schema.struct_name = struct_name;
        }
        for (auto& f : svc.shm_schema.fields) {
            if (f.name == field_name) {
                f.type = field_type;
                f.description = description;
                return 1;
            }
        }
        svc.shm_schema.fields.push_back(ShmFieldAttr{field_name, field_type, description});
        auto& ent = EnsureEntityLocked(svc, struct_name);
        ent.kind = "shm-struct";
        ent.fields.push_back(EntityFieldAttr{
            std::move(field_name), std::move(field_type), true, std::move(description)});
        return 1;
    }

    int RegisterConsumes(ConsumesAttr item) {
        std::lock_guard lock(mutex_);
        for (auto& c : consumes_) {
            if (c.service_id == item.service_id) {
                c = std::move(item);
                return 1;
            }
        }
        consumes_.push_back(std::move(item));
        return 1;
    }

    int RegisterMacroAction(MacroActionAttr action) {
        std::lock_guard lock(mutex_);
        for (auto& a : macro_actions_) {
            if (a.id == action.id) {
                a = std::move(action);
                return 1;
            }
        }
        macro_actions_.push_back(std::move(action));
        return 1;
    }

    nlohmann::json ToManifestPatchJson() const {
        using Json = nlohmann::json;
        std::lock_guard lock(mutex_);
        Json out = Json::object();
        if (!plugin_id_.empty()) out["id"] = plugin_id_;
        if (!plugin_version_.empty()) out["version"] = plugin_version_;
        if (!plugin_name_.empty()) out["name"] = plugin_name_;
        if (!capabilities_.empty()) {
            Json arr = Json::array();
            for (const auto& c : capabilities_) {
                arr.push_back(Json{{"id", c.id}, {"min_version", c.min_version}, {"max_version", c.max_version}});
            }
            out["capabilities"] = std::move(arr);
        }
        if (!permissions_.empty()) out["permissions"] = permissions_;
        if (!services_order_.empty()) {
            Json arr = Json::array();
            for (const auto& sid : services_order_) {
                const auto it = services_.find(sid);
                if (it == services_.end()) continue;
                const auto& s = it->second;
                Json item = Json{
                    {"service", s.service_id},
                    {"version", s.version},
                    {"plane", s.plane},
                    {"max_payload_bytes", s.max_payload_bytes}
                };
                if (!s.summary.empty()) item["summary"] = s.summary;
                if (!s.required_permissions.empty()) item["required_permissions"] = s.required_permissions;
                if (!s.entities.empty()) {
                    Json ents = Json::array();
                    for (const auto& e : s.entities) {
                        Json f_arr = Json::array();
                        for (const auto& f : e.fields) {
                            f_arr.push_back(Json{
                                {"name", f.name},
                                {"type", f.type},
                                {"required", f.required},
                                {"description", f.description}
                            });
                        }
                        Json ej{
                            {"name", e.name},
                            {"kind", e.kind},
                            {"fields", std::move(f_arr)}
                        };
                        if (!e.summary.empty()) ej["summary"] = e.summary;
                        if (e.cadence_hz > 0) ej["cadence_hz"] = e.cadence_hz;
                        ents.push_back(std::move(ej));
                    }
                    item["entities"] = std::move(ents);
                }
                if (!s.methods.empty()) {
                    Json methods = Json::array();
                    for (const auto& m : s.methods) {
                        Json mj = Json{{"name", m.name}};
                        if (!m.summary.empty()) mj["summary"] = m.summary;
                        if (!m.request_entity.empty()) mj["request_entity"] = m.request_entity;
                        if (!m.response_entity.empty()) mj["response_entity"] = m.response_entity;
                        if (!m.request_schema.empty()) mj["request_schema"] = m.request_schema;
                        if (!m.response_schema.empty()) mj["response_schema"] = m.response_schema;
                        const auto ex_req = Json::parse(m.example_request, nullptr, false);
                        mj["example_request"] = ex_req.is_discarded() ? Json(m.example_request) : ex_req;
                        const auto ex_resp = Json::parse(m.example_response, nullptr, false);
                        mj["example_response"] = ex_resp.is_discarded() ? Json(m.example_response) : ex_resp;
                        methods.push_back(std::move(mj));
                    }
                    item["methods"] = std::move(methods);
                }
                if (s.has_shm_schema) {
                    Json fields = Json::array();
                    for (const auto& f : s.shm_schema.fields) {
                        fields.push_back(Json{
                            {"name", f.name},
                            {"type", f.type},
                            {"description", f.description}
                        });
                    }
                    item["shm_schema"] = Json{
                        {"struct_name", s.shm_schema.struct_name},
                        {"format", s.shm_schema.format},
                        {"cadence_hz", s.shm_schema.cadence_hz},
                        {"fields", std::move(fields)}
                    };
                }
                arr.push_back(std::move(item));
            }
            out["provides_services"] = std::move(arr);
        }
        if (!consumes_.empty()) {
            Json arr = Json::array();
            for (const auto& c : consumes_) {
                Json cj = Json{
                    {"service", c.service_id},
                    {"min_version", c.min_version},
                    {"optional", c.optional}
                };
                if (!c.target_plugin.empty()) cj["target_plugin"] = c.target_plugin;
                if (!c.min_plugin_version.empty()) cj["min_plugin_version"] = c.min_plugin_version;
                if (!c.purpose.empty()) cj["purpose"] = c.purpose;
                arr.push_back(std::move(cj));
            }
            out["consumes_services"] = std::move(arr);
        }
        if (!macro_actions_.empty()) {
            Json arr = Json::array();
            for (const auto& a : macro_actions_) {
                arr.push_back(Json{
                    {"id", a.id},
                    {"name", a.label.empty() ? a.id : a.label},
                    {"handler", a.summary.empty() ? "open-page" : a.summary},
                    {"parameter_version", 1}
                });
            }
            out["macro_actions"] = std::move(arr);
        }
        return out;
    }

private:
    ServiceAttr& EnsureServiceLocked(const std::string& service_id) {
        auto it = services_.find(service_id);
        if (it == services_.end()) {
            services_order_.push_back(service_id);
            ServiceAttr init;
            init.service_id = service_id;
            it = services_.emplace(service_id, std::move(init)).first;
        }
        return it->second;
    }

    static EntityAttr& EnsureEntityLocked(ServiceAttr& svc, const std::string& entity_name) {
        for (auto& e : svc.entities) {
            if (e.name == entity_name) return e;
        }
        EntityAttr init;
        init.name = entity_name;
        svc.entities.push_back(std::move(init));
        return svc.entities.back();
    }

    mutable std::mutex mutex_;
    std::string plugin_id_;
    std::string plugin_version_;
    std::string plugin_name_;
    std::vector<CapabilityAttr> capabilities_;
    std::vector<std::string> permissions_;
    std::vector<std::string> services_order_;
    std::map<std::string, ServiceAttr> services_;
    std::vector<ConsumesAttr> consumes_;
    std::vector<MacroActionAttr> macro_actions_;
};

} // namespace zoz::sdk::contract

namespace zoz::sdk {

class ServiceProviderRunner {
public:
    using JsonHandler = std::function<nlohmann::json(std::string_view caller_plugin, const nlohmann::json& request)>;
    using RawHandler = std::function<bool(std::string_view caller_plugin,
                                          std::string_view request_payload,
                                          std::string& response_payload,
                                          std::string& error)>;

    explicit ServiceProviderRunner(std::string plugin_id) : plugin_id_(std::move(plugin_id)) {}
    ~ServiceProviderRunner() { Stop(); }

    ServiceProviderRunner(const ServiceProviderRunner&) = delete;
    ServiceProviderRunner& operator=(const ServiceProviderRunner&) = delete;

    void On(std::string service_id, std::string method, JsonHandler handler) {
        std::lock_guard lock(mutex_);
        handlers_[MakeKey(service_id, method)] =
            [fn = std::move(handler)](std::string_view caller,
                                      std::string_view req_raw,
                                      std::string& resp_raw,
                                      std::string& err) -> bool {
            try {
                const auto req_doc = req_raw.empty()
                    ? nlohmann::json::object()
                    : nlohmann::json::parse(req_raw.begin(), req_raw.end(), nullptr, false);
                if (req_doc.is_discarded()) {
                    err = "Invalid JSON request payload";
                    return false;
                }
                const nlohmann::json out = fn(caller, req_doc);
                resp_raw = out.dump();
                return true;
            } catch (const std::exception& ex) {
                err = ex.what();
                return false;
            }
        };
    }

    template <typename ReqEntity, typename RespEntity, typename Fn>
    void OnTyped(std::string service_id, std::string method, Fn&& handler) {
        On(std::move(service_id), std::move(method),
           [fn = std::forward<Fn>(handler)](std::string_view caller, const nlohmann::json& req_doc) -> nlohmann::json {
               ReqEntity req{};
               if (!req_doc.is_null()) {
                   req = req_doc.get<ReqEntity>();
               }
               RespEntity resp = fn(caller, req);
               return nlohmann::json(resp);
           });
    }

    void OnRaw(std::string service_id, std::string method, RawHandler handler) {
        std::lock_guard lock(mutex_);
        handlers_[MakeKey(service_id, method)] = std::move(handler);
    }

    bool RegisterDynamicService(DomainServicePipeClient& client,
                                std::string_view service_id,
                                std::uint32_t version = 1,
                                std::string_view plane = "rpc",
                                std::uint32_t max_payload_bytes = 65536) const {
        if (!client.Connected()) return false;
        const nlohmann::json req{
            {"service", service_id},
            {"version", version},
            {"plane", plane},
            {"max_payload_bytes", max_payload_bytes}
        };
        std::string resp, err;
        return client.CallRpc(plugin_id_, "zoz.host.service", "register_service", req.dump(), resp, err);
    }

    std::size_t PumpOnce(DomainServicePipeClient& client, int wait_ms = 0) {
        if (!client.Connected()) return 0;
        const nlohmann::json poll_req{
            {"wait_ms", std::clamp(wait_ms, 0, 500)},
            {"limit", 8}
        };
        std::string poll_resp, poll_err;
        if (!client.CallRpc(plugin_id_, "zoz.host.service", "poll_requests", poll_req.dump(), poll_resp, poll_err)) {
            return 0;
        }
        const auto doc = nlohmann::json::parse(poll_resp, nullptr, false);
        if (!doc.is_object() || !doc.contains("requests") || !doc["requests"].is_array()) {
            return 0;
        }

        std::size_t handled = 0;
        for (const auto& item : doc["requests"]) {
            if (!item.is_object()) continue;
            const std::uint64_t call_id = item.value("call_id", 0ull);
            const std::string service = item.value("service", std::string{});
            const std::string caller = item.value("caller", std::string{});
            const std::string method = item.value("method", std::string{});
            const std::string payload = item.value("payload", std::string{});
            if (call_id == 0 || service.empty() || method.empty()) continue;

            RawHandler handler;
            {
                std::lock_guard lock(mutex_);
                const auto it = handlers_.find(MakeKey(service, method));
                if (it != handlers_.end()) handler = it->second;
            }

            std::string resp_body, err_msg;
            bool ok = false;
            if (handler) {
                ok = handler(caller, payload, resp_body, err_msg);
            } else {
                err_msg = "Unsupported RPC method '" + method + "' on service " + service;
            }

            nlohmann::json submit_req{{"call_id", call_id}, {"ok", ok}};
            if (ok) submit_req["response_raw"] = resp_body;
            else submit_req["error"] = err_msg.empty() ? "RPC handler failed" : err_msg;

            std::string ack_resp, ack_err;
            client.CallRpc(plugin_id_, "zoz.host.service", "submit_response", submit_req.dump(), ack_resp, ack_err);
            ++handled;
        }
        return handled;
    }

    bool Start(const wchar_t* explicit_pipe_name = nullptr, std::string session_token = {}) {
        Stop();
        auto test_client = (explicit_pipe_name && *explicit_pipe_name)
            ? DomainServicePipeClient::Connect(explicit_pipe_name, session_token)
            : DomainServicePipeClient::FromEnvironment();
        if (!test_client.Connected()) return false;

        stopping_.store(false, std::memory_order_release);
        std::wstring saved_pipe = explicit_pipe_name ? explicit_pipe_name : L"";
        worker_ = std::thread([this, client = std::move(test_client), saved_pipe = std::move(saved_pipe),
                               tok = std::move(session_token)]() mutable {
            while (!stopping_.load(std::memory_order_acquire)) {
                if (!client.Connected()) {
                    client = !saved_pipe.empty()
                        ? DomainServicePipeClient::Connect(saved_pipe.c_str(), tok)
                        : DomainServicePipeClient::FromEnvironment();
                    if (!client.Connected()) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                        continue;
                    }
                }
                PumpOnce(client, 120);
            }
        });
        return true;
    }

    void Stop() noexcept {
        stopping_.store(true, std::memory_order_release);
        if (worker_.joinable()) worker_.join();
    }

private:
    static std::string MakeKey(std::string_view service, std::string_view method) {
        std::string k;
        k.reserve(service.size() + 2 + method.size());
        k.append(service).append("::").append(method);
        return k;
    }

    std::string plugin_id_;
    mutable std::mutex mutex_;
    std::map<std::string, RawHandler> handlers_;
    std::atomic_bool stopping_{false};
    std::thread worker_;
};

} // namespace zoz::sdk

#define ZOZ_DETAIL_PP_CAT2(a, b) a##b
#define ZOZ_DETAIL_PP_CAT(a, b) ZOZ_DETAIL_PP_CAT2(a, b)

#define ZOZ_ATTR_PLUGIN(PluginIdStr, VersionStr, NameStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_plugin_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterPluginIdentity((PluginIdStr), (VersionStr), (NameStr))

#define ZOZ_ATTR_PLUGIN_VERSION(VersionStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_ver_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterPluginVersion((VersionStr))

#define ZOZ_ATTR_CAPABILITY(CapIdStr, MinVer, MaxVer) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_cap_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterCapability((CapIdStr), (MinVer), (MaxVer))

#define ZOZ_ATTR_PERMISSION(PermIdStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_perm_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterPermission((PermIdStr))

#define ZOZ_ATTR_SERVICE(ServiceIdStr, VersionNum, PlaneStr, MaxBytesNum, SummaryStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_svc_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterService( \
            (ServiceIdStr), (VersionNum), (PlaneStr), (MaxBytesNum), (SummaryStr))

#define ZOZ_ATTR_SERVICE_PERM(ServiceIdStr, PermIdStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_svc_perm_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterServicePermission((ServiceIdStr), (PermIdStr))

#define ZOZ_ATTR_RPC_METHOD(ServiceIdStr, MethodNameStr, SummaryStr, ReqSchemaStr, RespSchemaStr, ExampleReqStr, ExampleRespStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_rpc_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterRpcMethod( \
            (ServiceIdStr), ::zoz::sdk::contract::RpcMethodAttr{ \
                (MethodNameStr), (SummaryStr), (ReqSchemaStr), (RespSchemaStr), (ExampleReqStr), (ExampleRespStr), {}, {}})

#define ZOZ_ATTR_RPC_TYPED(ServiceIdStr, MethodNameStr, ReqEntityName, RespEntityName, SummaryStr, ExampleReqStr, ExampleRespStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_rpct_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterRpcMethod( \
            (ServiceIdStr), ::zoz::sdk::contract::RpcMethodAttr{ \
                (MethodNameStr), (SummaryStr), "{}", "{}", (ExampleReqStr), (ExampleRespStr), #ReqEntityName, #RespEntityName})

#define ZOZ_ATTR_CONSUMES(ServiceIdStr, MinVerNum, IsOptionalBool, PurposeStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_cons_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterConsumes( \
            ::zoz::sdk::contract::ConsumesAttr{(ServiceIdStr), (MinVerNum), (IsOptionalBool), (PurposeStr), {}, {}})

#define ZOZ_ATTR_CONSUMES_PLUGIN(ServiceIdStr, MinVerNum, TargetPluginIdStr, MinPluginVerStr, IsOptionalBool, PurposeStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_consp_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterConsumes( \
            ::zoz::sdk::contract::ConsumesAttr{ \
                (ServiceIdStr), (MinVerNum), (IsOptionalBool), (PurposeStr), (TargetPluginIdStr), (MinPluginVerStr)})

#define ZOZ_ATTR_MACRO_ACTION(ActionIdStr, LabelStr, SummaryStr) \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_attr_macro_, __LINE__) = \
        ::zoz::sdk::contract::ContractRegistry::Instance().RegisterMacroAction( \
            ::zoz::sdk::contract::MacroActionAttr{(ActionIdStr), (LabelStr), (SummaryStr)})

#define ZOZ_ENTITY_BEGIN(EntityName, ServiceIdStr, SummaryStr) \
    struct EntityName { \
        static constexpr const char* _zoz_entity_name = #EntityName; \
        static constexpr const char* _zoz_entity_service_id = (ServiceIdStr); \
        static int _zoz_register_entity() { \
            ::zoz::sdk::contract::ContractRegistry::Instance().RegisterEntity( \
                (ServiceIdStr), #EntityName, "dto", (SummaryStr), 0u); \
            return 1; \
        }

#define ZOZ_ENTITY_FIELD(FieldType, FieldName, DescStr) \
        FieldType FieldName{}; \
        static inline const int _zoz_entity_field_##FieldName = ( \
            ::zoz::sdk::contract::ContractRegistry::Instance().RegisterEntityField( \
                _zoz_entity_service_id, _zoz_entity_name, #FieldName, \
                ::zoz::sdk::contract::WireTypeName<FieldType>(), true, (DescStr)));

#define ZOZ_ENTITY_OPT_FIELD(FieldType, FieldName, DescStr) \
        FieldType FieldName{}; \
        static inline const int _zoz_entity_field_##FieldName = ( \
            ::zoz::sdk::contract::ContractRegistry::Instance().RegisterEntityField( \
                _zoz_entity_service_id, _zoz_entity_name, #FieldName, \
                ::zoz::sdk::contract::WireTypeName<FieldType>(), false, (DescStr)));

#define ZOZ_ENTITY_SERIALIZE(EntityName, ...) \
        NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(EntityName, __VA_ARGS__)

#define ZOZ_ENTITY_END(EntityName) \
    }; \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_ent_init_, __LINE__) = EntityName::_zoz_register_entity()

#define ZOZ_SHM_STRUCT_BEGIN(StructName, ServiceIdStr, CadenceHzVal) \
    struct StructName { \
        static constexpr const char* _zoz_shm_struct_name = #StructName; \
        static constexpr const char* _zoz_shm_service_id = (ServiceIdStr); \
        static int _zoz_register_fields() { \
            ::zoz::sdk::contract::ContractRegistry::Instance().RegisterShmStruct( \
                (ServiceIdStr), #StructName, static_cast<std::uint32_t>(CadenceHzVal)); \
            return 1; \
        }

#define ZOZ_SHM_FIELD(FieldType, FieldName, DescStr) \
        FieldType FieldName{}; \
        static inline const int _zoz_shm_field_##FieldName = ( \
            ::zoz::sdk::contract::ContractRegistry::Instance().RegisterShmField( \
                _zoz_shm_service_id, _zoz_shm_struct_name, #FieldName, \
                ::zoz::sdk::contract::WireTypeName<FieldType>(), (DescStr)));

#define ZOZ_SHM_STRUCT_END(StructName) \
    }; \
    static_assert(std::is_trivially_copyable_v<StructName>, \
                  #StructName " must be trivially copyable for zero-copy SHM transport"); \
    static_assert(std::is_standard_layout_v<StructName>, \
                  #StructName " must have standard layout for cross-language SHM ABI"); \
    [[maybe_unused]] static const int ZOZ_DETAIL_PP_CAT(_zoz_shm_init_, __LINE__) = StructName::_zoz_register_fields()
