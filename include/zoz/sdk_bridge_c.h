#pragma once

#include <zoz/sdk_c_abi.h>

#ifdef _WIN32
#  ifdef ZOZ_SDK_BRIDGE_EXPORTS
#    define ZOZ_BRIDGE_API __declspec(dllexport)
#  else
#    define ZOZ_BRIDGE_API __declspec(dllimport)
#  endif
#  define ZOZ_BRIDGE_CALL __cdecl
#else
#  define ZOZ_BRIDGE_API
#  define ZOZ_BRIDGE_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * NewZoZ Closed-Source Multi-Language C FFI Runtime Bridge (zoz_sdk_bridge.dll)
 * Exposes strictly opaque handles over the entangled IPC & attestation runtime
 * for Python (ctypes), Rust, C#/.NET (P/Invoke), Go, Node, and LuaJIT.
 * ========================================================================== */

typedef struct ZozStateReaderOpaque*   ZozStateReaderHandle;
typedef struct ZozEventSubOpaque*      ZozEventSubHandle;
typedef struct ZozPluginLoggerOpaque*  ZozPluginLoggerHandle;
typedef struct ZozInputClientOpaque*   ZozInputClientHandle;
typedef struct ZozSinkSubOpaque*       ZozSinkSubHandle;
typedef struct ZozManagedProcOpaque*   ZozManagedProcHandle;
typedef struct ZozCwSurfaceOpaque*     ZozCwSurfaceHandle;
typedef struct ZozCwEventSubOpaque*    ZozCwEventSubHandle;
typedef struct ZozWindowSlotOpaque*    ZozWindowSlotHandle;
typedef struct ZozDxgiTexOpaque*       ZozDxgiTexHandle;
typedef struct ZozCwLayerOpaque*       ZozCwLayerHandle;
typedef struct ZozBrokerClientOpaque*  ZozBrokerClientHandle;
typedef struct ZozAudioPcmSubOpaque*   ZozAudioPcmSubHandle;
typedef struct ZozNetTapSubOpaque*     ZozNetTapSubHandle;

/* Reports public application DTO sizes only (internal wire headers are private). */
typedef struct ZozAbiLayoutInfo {
    uint32_t abi_version;
    uint32_t sizeof_video_params;
    uint32_t sizeof_screen_params;
    uint32_t sizeof_session_params;
    uint32_t sizeof_input_state_params;
    uint32_t sizeof_domain_service_entry;
    uint32_t sizeof_host_state_payload;
    uint32_t sizeof_host_event;
    uint32_t sizeof_plugin_log_record;
    uint32_t sizeof_input_command;
    uint32_t sizeof_external_sink_event;
    uint32_t sizeof_companion_event;
    uint32_t sizeof_attestation_status;
    uint32_t sizeof_audio_pcm_chunk;
    uint32_t sizeof_net_pcap_packet;
} ZozAbiLayoutInfo;

ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_abi_query_layout(ZozAbiLayoutInfo* out_info);

/* --- 0. Closed-Source SDK Host Attestation & Entanglement Status --- */
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_sdk_query_attestation(ZozAttestationStatus* out_status);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_sdk_apply_cloud_ticket(const char* utf8_payload_hex,
                                                              const char* utf8_signature_hex);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_sdk_require_vendor(const char* utf8_vendor_pubkey_hex);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_context_require_vendor(const char* utf8_vendor_pubkey_hex);

/* --- 1. Host State Page Reader (Opaque Entangled Shared Memory) --- */
ZOZ_BRIDGE_API ZozStateReaderHandle ZOZ_BRIDGE_CALL zoz_state_open_env(void);
ZOZ_BRIDGE_API ZozStateReaderHandle ZOZ_BRIDGE_CALL zoz_state_open_named(const char* utf8_mapping_name);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_state_close(ZozStateReaderHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_state_read(ZozStateReaderHandle handle,
                                                  ZozHostStatePayload* out_payload,
                                                  uint64_t* out_sequence);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_state_screen_to_source(const ZozHostStatePayload* state,
                                                              float screen_x,
                                                              float screen_y,
                                                              float* out_norm_u,
                                                              float* out_norm_v);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_state_source_to_screen(const ZozHostStatePayload* state,
                                                              float norm_u,
                                                              float norm_v,
                                                              float* out_screen_x,
                                                              float* out_screen_y);

/* --- 2. Host Event Broadcast Subscriber --- */
ZOZ_BRIDGE_API ZozEventSubHandle ZOZ_BRIDGE_CALL zoz_event_open_env(uint64_t event_mask, int start_from_latest);
ZOZ_BRIDGE_API ZozEventSubHandle ZOZ_BRIDGE_CALL zoz_event_open_named(const char* utf8_mapping_name,
                                                                      uint64_t event_mask,
                                                                      int start_from_latest);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_event_close(ZozEventSubHandle handle);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_event_set_mask(ZozEventSubHandle handle, uint64_t event_mask);
ZOZ_BRIDGE_API size_t ZOZ_BRIDGE_CALL zoz_event_poll(ZozEventSubHandle handle,
                                                     ZozHostEvent* out_events,
                                                     size_t max_events);
ZOZ_BRIDGE_API uint64_t ZOZ_BRIDGE_CALL zoz_event_dropped(ZozEventSubHandle handle);

/* --- 3. Multi-Producer Lock-Free Plugin Logger --- */
ZOZ_BRIDGE_API ZozPluginLoggerHandle ZOZ_BRIDGE_CALL zoz_log_open_env(const char* utf8_plugin_id);
ZOZ_BRIDGE_API ZozPluginLoggerHandle ZOZ_BRIDGE_CALL zoz_log_open_named(const char* utf8_mapping_name,
                                                                        const char* utf8_plugin_id);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_log_close(ZozPluginLoggerHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_log_connected(ZozPluginLoggerHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_log_should_log(ZozPluginLoggerHandle handle, uint32_t level);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_log_write(ZozPluginLoggerHandle handle,
                                                 uint32_t level,
                                                 const char* utf8_category,
                                                 const char* utf8_message);

/* --- 4. High-Frequency Authenticated Plugin Input Command Client --- */
ZOZ_BRIDGE_API ZozInputClientHandle ZOZ_BRIDGE_CALL zoz_input_open_env(const char* utf8_plugin_id,
                                                                       uint64_t generation);
ZOZ_BRIDGE_API ZozInputClientHandle ZOZ_BRIDGE_CALL zoz_input_open_named(const char* utf8_mapping_name,
                                                                         const char* utf8_plugin_id,
                                                                         uint64_t generation);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_input_close(ZozInputClientHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_input_connected(ZozInputClientHandle handle);
ZOZ_BRIDGE_API uint32_t ZOZ_BRIDGE_CALL zoz_input_permissions(ZozInputClientHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_input_submit(ZozInputClientHandle handle,
                                                    const ZozInputCommand* command);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_input_relative_look(ZozInputClientHandle handle,
                                                           float primary_dx,
                                                           float primary_dy,
                                                           float secondary_dx,
                                                           float secondary_dy,
                                                           uint32_t flags);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_input_primary_hold(ZozInputClientHandle handle, int want_down);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_input_nav_vector(ZozInputClientHandle handle, float right, float forward);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_input_nav_look(ZozInputClientHandle handle,
                                                      float dx,
                                                      float dy,
                                                      int keep_contact);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_input_virtual_touch(ZozInputClientHandle handle,
                                                           int32_t slot_index,
                                                           int32_t touch_action,
                                                           float norm_u,
                                                           float norm_v,
                                                           float pressure);

/* --- 5. External Hardware Control Sink Subscriber --- */
ZOZ_BRIDGE_API ZozSinkSubHandle ZOZ_BRIDGE_CALL zoz_sink_open_env(int start_from_latest);
ZOZ_BRIDGE_API ZozSinkSubHandle ZOZ_BRIDGE_CALL zoz_sink_open_named(const char* utf8_mapping_name,
                                                                    int start_from_latest);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_sink_close(ZozSinkSubHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_sink_connected(ZozSinkSubHandle handle);
ZOZ_BRIDGE_API size_t ZOZ_BRIDGE_CALL zoz_sink_poll(ZozSinkSubHandle handle,
                                                    const char* utf8_sink_filter,
                                                    ZozExternalSinkEvent* out_events,
                                                    size_t max_events);
ZOZ_BRIDGE_API uint64_t ZOZ_BRIDGE_CALL zoz_sink_dropped(ZozSinkSubHandle handle);

/* --- 6. Managed Process Lifecycle (managed-process/v1) --- */
ZOZ_BRIDGE_API ZozManagedProcHandle ZOZ_BRIDGE_CALL zoz_managed_open(uint16_t port,
                                                                     const char* utf8_stop_event,
                                                                     const char* utf8_ready_event,
                                                                     uint32_t parent_pid,
                                                                     uint64_t startup_handle_value);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_managed_close(ZozManagedProcHandle handle);
ZOZ_BRIDGE_API uint16_t ZOZ_BRIDGE_CALL zoz_managed_port(ZozManagedProcHandle handle);
ZOZ_BRIDGE_API uint32_t ZOZ_BRIDGE_CALL zoz_managed_host_pid(ZozManagedProcHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_managed_ready(ZozManagedProcHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_managed_stopping(ZozManagedProcHandle handle, uint32_t wait_ms);
ZOZ_BRIDGE_API size_t ZOZ_BRIDGE_CALL zoz_managed_startup_input(ZozManagedProcHandle handle,
                                                                uint8_t* out_buf,
                                                                size_t buf_cap);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_managed_clear_startup_input(ZozManagedProcHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_managed_take_runtime_input(ZozManagedProcHandle handle,
                                                                  uint8_t* out_buf,
                                                                  size_t buf_cap,
                                                                  size_t* out_size);

/* --- 7. Companion Viewport Surface & Events (companion-window/v1) --- */
ZOZ_BRIDGE_API ZozCwSurfaceHandle ZOZ_BRIDGE_CALL zoz_cw_surface_open_named(const char* utf8_mapping_name);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_cw_surface_close(ZozCwSurfaceHandle handle);
ZOZ_BRIDGE_API uint32_t ZOZ_BRIDGE_CALL zoz_cw_surface_max_width(ZozCwSurfaceHandle handle);
ZOZ_BRIDGE_API uint32_t ZOZ_BRIDGE_CALL zoz_cw_surface_max_height(ZozCwSurfaceHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_cw_surface_publish_bgra(ZozCwSurfaceHandle handle,
                                                               uint32_t width,
                                                               uint32_t height,
                                                               uint32_t stride,
                                                               uint32_t alpha_mode,
                                                               const uint8_t* pixels);

ZOZ_BRIDGE_API ZozCwEventSubHandle ZOZ_BRIDGE_CALL zoz_cw_event_open_named(const char* utf8_mapping_name,
                                                                           int start_from_latest);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_cw_event_close(ZozCwEventSubHandle handle);
ZOZ_BRIDGE_API size_t ZOZ_BRIDGE_CALL zoz_cw_event_poll(ZozCwEventSubHandle handle,
                                                        ZozCompanionEvent* out_events,
                                                        size_t max_events);
ZOZ_BRIDGE_API uint64_t ZOZ_BRIDGE_CALL zoz_cw_event_dropped(ZozCwEventSubHandle handle);

/* --- 8. Dynamic UI High-Frequency SHM Float Slots (zoz-ui/v1) --- */
ZOZ_BRIDGE_API ZozWindowSlotHandle ZOZ_BRIDGE_CALL zoz_window_slot_open_named(const char* utf8_mapping_name);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_window_slot_close(ZozWindowSlotHandle handle);
ZOZ_BRIDGE_API uint32_t ZOZ_BRIDGE_CALL zoz_window_slot_count(ZozWindowSlotHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_window_slot_write(ZozWindowSlotHandle handle,
                                                         uint32_t index,
                                                         float value);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_window_slot_publish_range(ZozWindowSlotHandle handle,
                                                                 uint32_t start_index,
                                                                 const float* values,
                                                                 size_t count);

/* --- 9. Track C DXGI Shared Texture & Track B ZL2D Layer Exchange Rings (zoz-ui/v1) --- */
ZOZ_BRIDGE_API ZozDxgiTexHandle ZOZ_BRIDGE_CALL zoz_dxgi_tex_open_named(const char* utf8_mapping_name);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_dxgi_tex_close(ZozDxgiTexHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_dxgi_tex_publish(ZozDxgiTexHandle handle,
                                                        uint64_t shared_nt_handle_value,
                                                        uint32_t width,
                                                        uint32_t height,
                                                        uint32_t dxgi_format,
                                                        uint32_t alpha_mode);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_dxgi_tex_publish_ex(ZozDxgiTexHandle handle,
                                                           uint64_t shared_nt_handle_value,
                                                           uint32_t width,
                                                           uint32_t height,
                                                           uint32_t dxgi_format,
                                                           uint32_t alpha_mode,
                                                           uint32_t graphics_generation_id);

ZOZ_BRIDGE_API ZozCwLayerHandle ZOZ_BRIDGE_CALL zoz_cw_layer_open_named(const char* utf8_mapping_name);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_cw_layer_close(ZozCwLayerHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_cw_layer_publish(ZozCwLayerHandle handle,
                                                        const char* utf8_target_canvas_id,
                                                        const uint8_t* zl2d_bytes,
                                                        size_t byte_len);

/* --- 10. Cross-Process DomainServiceBroker Named-Pipe RPC Client --- */
ZOZ_BRIDGE_API ZozBrokerClientHandle ZOZ_BRIDGE_CALL zoz_broker_open_env(void);
ZOZ_BRIDGE_API ZozBrokerClientHandle ZOZ_BRIDGE_CALL zoz_broker_open_named(const char* utf8_pipe_name);
ZOZ_BRIDGE_API ZozBrokerClientHandle ZOZ_BRIDGE_CALL zoz_broker_open_named_auth(const char* utf8_pipe_name,
                                                                                const char* utf8_session_token);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_broker_close(ZozBrokerClientHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_broker_connected(ZozBrokerClientHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_broker_call_rpc(ZozBrokerClientHandle handle,
                                                       const char* utf8_caller,
                                                       const char* utf8_service,
                                                       const char* utf8_method,
                                                       const char* utf8_request_payload,
                                                       char** out_response_or_error,
                                                       size_t* out_len);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_free_buffer(void* ptr);

/* --- 11. Zero-Copy Read-Only Audio PCM Bypass Subscriber (zoz.host.audio) --- */
ZOZ_BRIDGE_API ZozAudioPcmSubHandle ZOZ_BRIDGE_CALL zoz_audio_pcm_open_named(const char* utf8_mapping_name,
                                                                             int start_from_latest);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_audio_pcm_close(ZozAudioPcmSubHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_audio_pcm_connected(ZozAudioPcmSubHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_audio_pcm_active(ZozAudioPcmSubHandle handle);
ZOZ_BRIDGE_API size_t ZOZ_BRIDGE_CALL zoz_audio_pcm_poll(ZozAudioPcmSubHandle handle,
                                                         ZozAudioPcmChunk* out_chunks,
                                                         size_t max_chunks);
ZOZ_BRIDGE_API uint64_t ZOZ_BRIDGE_CALL zoz_audio_pcm_dropped(ZozAudioPcmSubHandle handle);

/* --- 12. Zero-Copy Read-Only Reverse-Proxy Packet Tap Subscriber (zoz.host.net) --- */
ZOZ_BRIDGE_API ZozNetTapSubHandle ZOZ_BRIDGE_CALL zoz_net_tap_open_named(const char* utf8_mapping_name,
                                                                         int start_from_latest);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_net_tap_close(ZozNetTapSubHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_net_tap_connected(ZozNetTapSubHandle handle);
ZOZ_BRIDGE_API int ZOZ_BRIDGE_CALL zoz_net_tap_active(ZozNetTapSubHandle handle);
ZOZ_BRIDGE_API uint32_t ZOZ_BRIDGE_CALL zoz_net_tap_snaplen(ZozNetTapSubHandle handle);
ZOZ_BRIDGE_API size_t ZOZ_BRIDGE_CALL zoz_net_tap_poll(ZozNetTapSubHandle handle,
                                                       ZozNetPcapPacket* out_packets,
                                                       size_t max_packets);
ZOZ_BRIDGE_API uint64_t ZOZ_BRIDGE_CALL zoz_net_tap_dropped(ZozNetTapSubHandle handle);
ZOZ_BRIDGE_API void ZOZ_BRIDGE_CALL zoz_net_pcap_global_header(uint32_t snaplen,
                                                               int nanosecond_precision,
                                                               uint8_t out_header24[24]);

#ifdef __cplusplus
}
#endif
