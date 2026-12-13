#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * NewZoZ Unified Plugin & Domain-Service SDK — Public Application DTO ABI v1
 *
 * NOTE: Internal shared-memory ring headers, SeqLock framing, named-pipe wire
 * envelopes, and dynamic session magics are strictly private to the closed-source
 * SDK runtime (zoz_sdk_core / zoz_sdk_bridge) and are NOT part of public headers.
 * ========================================================================== */

#define ZOZ_SDK_ABI_VERSION          1u
#define ZOZ_BROKER_PIPE_MAX_BYTES    (512u * 1024u)
#define ZOZ_MAX_DOMAIN_SERVICES      64u
#define ZOZ_EVENT_RING_CAPACITY      128u
#define ZOZ_LOG_RING_CAPACITY        256u
#define ZOZ_INPUT_CMD_RING_CAPACITY  256u
#define ZOZ_SINK_RING_CAPACITY       256u
#define ZOZ_COMPANION_EVENT_CAPACITY 128u
#define ZOZ_COMPANION_MAX_EDGE       2048u
#define ZOZ_WINDOW_MAX_SLOTS         256u
#define ZOZ_DXGI_TEX_SLOTS           3u
#define ZOZ_COMPANION_LAYER_SLOTS    3u
#define ZOZ_COMPANION_LAYER_MAX_BYTES (128u * 1024u)
#define ZOZ_AUDIO_PCM_RING_CAPACITY  64u
#define ZOZ_AUDIO_PCM_MAX_FRAMES     480u
#define ZOZ_AUDIO_PCM_MAX_SAMPLES    960u
#define ZOZ_AUDIO_PCM_FLAG_POST_FX   (1u << 0)

/* Standard libpcap / L3 IPv4 reverse-proxy read-only diagnostic tap constants */
#define ZOZ_NET_PCAP_LINKTYPE_IPV4   228u
#define ZOZ_NET_TAP_RING_CAPACITY    256u
#define ZOZ_NET_TAP_MAX_PACKET_BYTES 1500u
#define ZOZ_NET_TAP_DEFAULT_SNAPLEN  1500u
#define ZOZ_NET_TAP_HEADER_SNAPLEN   96u
#define ZOZ_NET_TAP_DIR_UPLINK       0u
#define ZOZ_NET_TAP_DIR_DOWNLINK     1u
#define ZOZ_NET_TAP_FLAG_TRUNCATED   (1u << 0)

/* Companion surface alpha & pointer constants */
#define ZOZ_ALPHA_OPAQUE             0u
#define ZOZ_ALPHA_PREMULTIPLIED      1u
#define ZOZ_ALPHA_STRAIGHT           2u

#define ZOZ_CW_EVENT_POINTER_MOVE    1u
#define ZOZ_CW_EVENT_POINTER_DOWN    2u
#define ZOZ_CW_EVENT_POINTER_UP      3u
#define ZOZ_CW_EVENT_POINTER_WHEEL   4u
#define ZOZ_CW_EVENT_POINTER_LEAVE   5u
#define ZOZ_CW_EVENT_RESIZED         6u
#define ZOZ_CW_EVENT_VISIBILITY      7u
#define ZOZ_CW_EVENT_CLOSED          8u
#define ZOZ_CW_EVENT_WIDGET_ACTION   9u

#define ZOZ_WIDGET_ACT_NONE          0u
#define ZOZ_WIDGET_ACT_CLICK         1u
#define ZOZ_WIDGET_ACT_TOGGLE        2u
#define ZOZ_WIDGET_ACT_CHANGE        3u
#define ZOZ_WIDGET_ACT_COMMIT        4u
#define ZOZ_WIDGET_ACT_SELECT        5u

#define ZOZ_CW_BTN_NONE              0u
#define ZOZ_CW_BTN_LEFT              1u
#define ZOZ_CW_BTN_RIGHT             2u
#define ZOZ_CW_BTN_MIDDLE            3u
#define ZOZ_CW_BTN_X1                4u
#define ZOZ_CW_BTN_X2                5u

#define ZOZ_CW_MOD_SHIFT             (1u << 0)
#define ZOZ_CW_MOD_CTRL              (1u << 1)
#define ZOZ_CW_MOD_ALT               (1u << 2)

/* Unified host & plugin log levels */
#define ZOZ_LOG_TRACE                0u
#define ZOZ_LOG_DEBUG                1u
#define ZOZ_LOG_INFO                 2u
#define ZOZ_LOG_WARN                 3u
#define ZOZ_LOG_ERROR                4u
#define ZOZ_LOG_OFF                  255u

/* Source kinds */
#define ZOZ_SOURCE_USB_ADB           0u
#define ZOZ_SOURCE_WIRELESS_ADB      1u
#define ZOZ_SOURCE_USB_AOA           2u
#define ZOZ_SOURCE_CAPTURE_CARD      3u
#define ZOZ_SOURCE_NDI               4u

/* Video codecs & display scale modes */
#define ZOZ_CODEC_NONE               0u
#define ZOZ_CODEC_H264               1u
#define ZOZ_CODEC_HEVC               2u
#define ZOZ_CODEC_RAW_BGRA           3u

#define ZOZ_VIDEO_SCALE_FIT          0
#define ZOZ_VIDEO_SCALE_FILL         1
#define ZOZ_VIDEO_SCALE_STRETCH      2
#define ZOZ_VIDEO_SCALE_PIXEL_1_TO_1 3

/* Domain service transport planes */
#define ZOZ_SERVICE_PLANE_SHM_TOPIC  1u
#define ZOZ_SERVICE_PLANE_RPC        2u
#define ZOZ_SERVICE_PLANE_HYBRID     3u

/* Input control modes & normative FSM states */
#define ZOZ_CONTROL_GAME_MAPPING     0u
#define ZOZ_CONTROL_MIRROR_ONLY      1u

#define ZOZ_FSM_FREE_POINTER         0u
#define ZOZ_FSM_FPS_LOCKED           1u
#define ZOZ_FSM_TEMP_CURSOR          2u
#define ZOZ_FSM_CONTEXT_MENU         3u
#define ZOZ_FSM_WHEEL_SELECT         4u
#define ZOZ_FSM_MACRO_RECORDING      5u
#define ZOZ_FSM_EDITOR_OPEN          6u
#define ZOZ_FSM_EDITOR_DIRECT        7u

/* Physical button & generic plugin hold-channel bitmask (published in ZozInputStateParams) */
#define ZOZ_SIGNAL_MASK_PLUGIN_HOLD_1    (1u << 0)
#define ZOZ_SIGNAL_MASK_PLUGIN_HOLD_2    (1u << 1)
#define ZOZ_SIGNAL_MASK_PLUGIN_HOLD_3    (1u << 2)
#define ZOZ_SIGNAL_MASK_PLUGIN_HOLD_4    (1u << 3)
#define ZOZ_SIGNAL_MASK_MOUSE_LEFT       (1u << 4)
#define ZOZ_SIGNAL_MASK_MOUSE_RIGHT      (1u << 5)
#define ZOZ_SIGNAL_MASK_MANUAL_MOVE      (1u << 6)
#define ZOZ_SIGNAL_MASK_MOUSE_SIDE       (1u << 7)
#define ZOZ_SIGNAL_MASK_MOVE_UP          (1u << 8)
#define ZOZ_SIGNAL_MASK_MOVE_DOWN        (1u << 9)
#define ZOZ_SIGNAL_MASK_MOVE_LEFT        (1u << 10)
#define ZOZ_SIGNAL_MASK_MOVE_RIGHT       (1u << 11)
#define ZOZ_SIGNAL_MASK_KEY_JUMP         (1u << 12)
#define ZOZ_SIGNAL_MASK_KEY_RELOAD       (1u << 13)
#define ZOZ_SIGNAL_MASK_KEY_SLOT_1       (1u << 14)
#define ZOZ_SIGNAL_MASK_KEY_SLOT_2       (1u << 15)
#define ZOZ_SIGNAL_MASK_KEY_SLOT_3       (1u << 16)
#define ZOZ_SIGNAL_MASK_MOUSE_MIDDLE     (1u << 17)
#define ZOZ_SIGNAL_MASK_MOD_SHIFT        (1u << 18)
#define ZOZ_SIGNAL_MASK_MOD_CTRL         (1u << 19)
#define ZOZ_SIGNAL_MASK_MOD_ALT          (1u << 20)
#define ZOZ_SIGNAL_MASK_SPRINT           (1u << 21)

#define ZOZ_MAX_ACTIVE_TOUCH_POINTS      10u

/* Plugin input command kinds & flags */
#define ZOZ_INPUT_CMD_NONE               0u
#define ZOZ_INPUT_CMD_RELATIVE_LOOK      1u
#define ZOZ_INPUT_CMD_PRIMARY_HOLD       2u
#define ZOZ_INPUT_CMD_NAV_VECTOR         3u
#define ZOZ_INPUT_CMD_NAV_LOOK           4u
#define ZOZ_INPUT_CMD_VIRTUAL_TOUCH      5u

#define ZOZ_INPUT_FLAG_PRIMARY_REQUIRES_LEFT (1u << 0)
#define ZOZ_INPUT_FLAG_SECONDARY_ALWAYS      (1u << 1)
#define ZOZ_INPUT_FLAG_KEEP_CONTACT          (1u << 2)
#define ZOZ_INPUT_FLAG_WANT_DOWN             (1u << 3)

#define ZOZ_INPUT_PERM_RELATIVE_LOOK     (1u << 0)
#define ZOZ_INPUT_PERM_NAVIGATION        (1u << 1)
#define ZOZ_INPUT_PERM_ACTIONS           (1u << 2)
#define ZOZ_INPUT_PERM_ALL               (ZOZ_INPUT_PERM_RELATIVE_LOOK | ZOZ_INPUT_PERM_NAVIGATION | ZOZ_INPUT_PERM_ACTIONS)

/* External hardware control sink event kinds */
#define ZOZ_SINK_EVENT_TOUCH         1u
#define ZOZ_SINK_EVENT_KEY           2u
#define ZOZ_SINK_EVENT_RESET         3u

/* Subscribable host event bitmask flags */
#define ZOZ_EVENT_SOURCE_CONNECTED     (1ull << 0)
#define ZOZ_EVENT_SOURCE_DISCONNECTED  (1ull << 1)
#define ZOZ_EVENT_VIDEO_PARAMS_CHANGED (1ull << 2)
#define ZOZ_EVENT_SCREEN_CHANGED       (1ull << 3)
#define ZOZ_EVENT_PROFILE_CHANGED      (1ull << 4)
#define ZOZ_EVENT_SERVICE_REGISTERED   (1ull << 5)
#define ZOZ_EVENT_SERVICE_REVOKED      (1ull << 6)
#define ZOZ_EVENT_INPUT_STATE_CHANGED  (1ull << 7)
#define ZOZ_EVENT_PLUGIN_ACTION        (1ull << 8)
#define ZOZ_EVENT_WINDOW_CHANGED       (1ull << 9)
#define ZOZ_EVENT_GRAPHICS_DEVICE_RESET (1ull << 10)
#define ZOZ_EVENT_LAYER_CHANGED        (1ull << 11)
#define ZOZ_EVENT_KEYMAP_CHANGED       (1ull << 12)
#define ZOZ_EVENT_KEYMAP_ACTION        (1ull << 13)
#define ZOZ_EVENT_ALL                  0xFFFFFFFFFFFFFFFFull

typedef struct ZozVideoParams {
    uint32_t source_width;
    uint32_t source_height;
    uint32_t render_width;
    uint32_t render_height;
    double   source_fps;
    double   present_fps;
    double   frame_p50_ms;
    double   frame_p95_ms;
    double   frame_p99_ms;
    uint32_t bitrate_bps;
    uint32_t codec;
    uint32_t source_kind;
    int32_t  quarter_turns; /* 0, 1 (90 CW), 2 (180), 3 (270 CW) */
    int32_t  scale_mode;    /* 0=Fit, 1=Fill, 2=Stretch, 3=1:1 */
    float    crop_left;
    float    crop_top;
    float    crop_right;
    float    crop_bottom;
    uint8_t  connected;
    uint8_t  connecting;
    uint8_t  filter_enabled;
    uint8_t  reserved0;
} ZozVideoParams;

typedef struct ZozScreenParams {
    int32_t  window_x;
    int32_t  window_y;
    int32_t  window_width;
    int32_t  window_height;
    float    canvas_x;
    float    canvas_y;
    float    canvas_width;
    float    canvas_height;
    float    video_x;
    float    video_y;
    float    video_width;
    float    video_height;
    float    dpi_scale;
    uint8_t  fullscreen;
    uint8_t  focused;
    uint8_t  minimized;
    uint8_t  fps_cursor_locked;
} ZozScreenParams;

typedef struct ZozSessionParams {
    uint64_t frame_sequence;
    uint64_t qpc_timestamp;
    uint64_t qpc_frequency;
    uint8_t  input_ready;
    uint8_t  mapping_enabled;
    uint8_t  developer_mode;
    uint8_t  gamepad_connected;
    uint8_t  log_enabled;          /* 1 when host accepts plugin log writes */
    uint8_t  log_min_level;        /* Minimum ZozLogLevel active on host */
    uint8_t  video_stats_enabled;  /* 1 when host video perf telemetry is active */
    uint8_t  pressure_level;       /* 0=Normal, 1=Elevated, 2=Overloaded, 3=Critical */
    char     active_profile_id[96];
    char     active_game_profile[96];
} ZozSessionParams;

typedef struct ZozActiveTouchPoint {
    uint64_t pointer_id;
    float    norm_u;
    float    norm_v;
    float    pressure;
    uint32_t reserved;
} ZozActiveTouchPoint;

typedef struct ZozGamepadSnapshot {
    uint8_t  connected;
    uint8_t  reserved0[1];
    uint16_t buttons_mask;
    float    left_x;
    float    left_y;
    float    right_x;
    float    right_y;
    float    left_trigger;
    float    right_trigger;
} ZozGamepadSnapshot;

typedef struct ZozInputStateParams {
    uint32_t control_mode;        /* ZOZ_CONTROL_GAME_MAPPING or ZOZ_CONTROL_MIRROR_ONLY */
    uint32_t fsm_state;           /* ZOZ_FSM_* */
    uint32_t sink_mode;           /* 0=Auto, 1=Mirror, 2=AuxAoaHid, 3=PluginExternal, 4=ViewOnly */
    uint32_t active_signal_mask;  /* ZOZ_SIGNAL_MASK_* */
    uint32_t active_touch_count;
    uint32_t mouse_input_source;  /* 0=RawInput, 1=CursorPolling, 2=RawInputFallback */
    double   mouse_received_hz;
    double   mouse_mapped_hz;
    float    look_sensitivity;
    float    keymap_opacity;
    uint8_t  relative_look_ready;
    uint8_t  navigation_ready;
    uint8_t  primary_hold_active;
    uint8_t  external_sink_active;
    uint8_t  allow_plugin_look;
    uint8_t  allow_plugin_nav;
    uint8_t  allow_plugin_actions;
    uint8_t  random_pressure;
    char     active_nav_owner[64];
    char     external_sink_id[64];
    double   fps_look_accum_x;    /* Monotonic cumulative FPS raw mouse delta X (px) */
    double   fps_look_accum_y;    /* Monotonic cumulative FPS raw mouse delta Y (px) */
    int64_t  mouse_wheel_accum;   /* Monotonic cumulative mouse wheel delta (120 per detent) */
    float    joy_x;               /* Fused analog movement vector X [-1..1] (keyboard + gamepad) */
    float    joy_y;               /* Fused analog movement vector Y [-1..1] (+1 forward) */
    uint8_t  joy_sprinting;       /* 1 when sprint key / sprint radius is active */
    uint8_t  macro_running;       /* 1 while a TouchMacro is actively executing */
    uint8_t  macro_phase;         /* TouchMacroPhase enum value */
    uint8_t  pointer_ctx_active;  /* 1 when a radial wheel / menu pointer context is open */
    uint8_t  pointer_ctx_kind;    /* 0=None, 1=Macro, 2=Wheel */
    uint8_t  pointer_ctx_hide_overlays; /* 1 when active wheel/menu requests hiding overlays */
    uint8_t  active_touch_snapshot_count; /* Number of valid entries in active_touches[] */
    uint8_t  reserved1;
    float    pointer_ctx_x;       /* Normalized [0..1] wheel/menu anchor X */
    float    pointer_ctx_y;       /* Normalized [0..1] wheel/menu anchor Y */
    uint64_t keymap_revision;     /* Monotonic revision incremented on keymap save/apply */
    char     active_macro_name[64];
    char     pointer_ctx_name[64];
    ZozGamepadSnapshot  gamepad;
    ZozActiveTouchPoint active_touches[ZOZ_MAX_ACTIVE_TOUCH_POINTS];
} ZozInputStateParams;

typedef struct ZozDomainServiceEntry {
    char     service_id[96];
    char     provider_plugin_id[96];
    uint32_t version;
    uint32_t plane;
    uint64_t provider_generation;
    uint32_t max_payload_bytes;
    uint8_t  online;
    uint8_t  reserved[3];
} ZozDomainServiceEntry;

typedef struct ZozHostStatePayload {
    ZozVideoParams        video;
    ZozScreenParams       screen;
    ZozSessionParams      session;
    ZozInputStateParams   input;
    uint32_t              service_count;
    uint32_t              graphics_generation_id; /* Monotonic D3D11 device generation (>=1); increments on TDR/reset */
    ZozDomainServiceEntry services[ZOZ_MAX_DOMAIN_SERVICES];
} ZozHostStatePayload;

typedef struct ZozHostEvent {
    uint64_t event_id;
    uint64_t qpc_timestamp;
    uint64_t kind_bit;
    uint64_t generation;
    char     subject[96];
    char     detail[160];
} ZozHostEvent;

typedef struct ZozPluginLogRecord {
    uint64_t record_id;
    uint64_t qpc_timestamp;
    uint32_t pid;
    uint32_t tid;
    uint32_t level;
    uint32_t flags;
    char     plugin_id[64];
    char     category[48];
    char     message[320];
} ZozPluginLogRecord;

typedef struct ZozInputCommand {
    uint64_t command_id;
    uint64_t qpc_timestamp;
    uint64_t plugin_generation;
    uint32_t kind;            /* ZOZ_INPUT_CMD_* */
    uint32_t flags;           /* ZOZ_INPUT_FLAG_* */
    char     plugin_id[64];
    float    primary_dx;      /* Or nav right [-1..1] / touch norm_u [0..1] */
    float    primary_dy;      /* Or nav forward [-1..1] / touch norm_v [0..1] */
    float    secondary_dx;    /* Optional secondary look delta overlay X */
    float    secondary_dy;    /* Optional secondary look delta overlay Y */
    float    pressure;        /* [0..1] for virtual touch */
    int32_t  slot_or_action;  /* Virtual touch slot [0..7] */
    int32_t  touch_action;    /* 0=Down, 1=Up, 2=Move, 3=Cancel */
} ZozInputCommand;

typedef struct ZozExternalSinkEvent {
    uint64_t event_id;
    uint64_t qpc_timestamp;
    uint64_t pointer_id;
    uint32_t kind;            /* ZOZ_SINK_EVENT_TOUCH / KEY / RESET */
    uint32_t action;          /* Touch: 0=Down,1=Up,2=Move,3=Cancel; Key: 1=Down,0=Up */
    uint32_t keycode;         /* Android keycode when kind == ZOZ_SINK_EVENT_KEY */
    uint16_t frame_width;
    uint16_t frame_height;
    float    norm_u;
    float    norm_v;
    float    pressure;
    char     target_sink_id[64];
} ZozExternalSinkEvent;

typedef struct ZozCompanionEvent {
    uint64_t event_id;
    uint64_t qpc_timestamp;
    uint64_t generation;
    uint32_t kind;            /* ZOZ_CW_EVENT_* */
    uint32_t button;          /* ZOZ_CW_BTN_* */
    uint32_t button_mask;
    uint32_t modifiers;       /* ZOZ_CW_MOD_* */
    float    norm_u;
    float    norm_v;
    int32_t  pixel_x;
    int32_t  pixel_y;
    float    wheel_delta;
    float    dpi_scale;
    uint32_t viewport_width;
    uint32_t viewport_height;
    float    float_value;
    int32_t  int_value;
    uint32_t action_kind;     /* ZOZ_WIDGET_ACT_* */
    uint8_t  visible;
    uint8_t  interactive;
    uint8_t  reserved0[2];
    char     canvas_id[32];
    char     widget_id[64];
    char     text_utf8[96];
} ZozCompanionEvent;

/* Track B zero-copy DXGI shared texture ring slot metadata DTO */
typedef struct ZozDxgiTextureSlotMeta {
    volatile uint64_t seq;
    uint32_t          width;
    uint32_t          height;
    uint32_t          alpha_mode;             /* ZOZ_ALPHA_* */
    uint32_t          format;                 /* DXGI_FORMAT (e.g. 87 = B8G8R8A8_UNORM) */
    uint64_t          shared_nt_handle_value;
    uint64_t          qpc_timestamp;
    uint32_t          source_pid;             /* Creator PID for cross-process DuplicateHandle */
    uint32_t          graphics_generation_id; /* Host graphics_generation_id this handle was created for */
} ZozDxgiTextureSlotMeta;

/* Read-only zero-copy 48 kHz S16LE audio PCM bypass chunk DTO */
typedef struct ZozAudioPcmChunk {
    uint64_t chunk_id;
    uint64_t qpc_timestamp;
    uint64_t media_pts_us;
    uint32_t sample_rate;
    uint16_t channels;
    uint16_t frame_count;
    uint32_t flags;
    uint32_t reserved0;
    int16_t  samples[ZOZ_AUDIO_PCM_MAX_SAMPLES];
} ZozAudioPcmChunk;

/* Read-only zero-copy standard pcap (LINKTYPE_IPV4 = 228) L3 diagnostic packet DTO */
typedef struct ZozNetPcapPacket {
    uint64_t packet_id;
    uint64_t qpc_timestamp;
    uint64_t timestamp_ns;
    uint32_t orig_len;
    uint32_t cap_len;
    uint16_t link_type;
    uint8_t  direction;
    uint8_t  ip_protocol;
    uint32_t flags;
    uint8_t  ipv4_bytes[ZOZ_NET_TAP_MAX_PACKET_BYTES];
    uint8_t  reserved0[4];
} ZozNetPcapPacket;

/* Read-only SDK host attestation & channel entanglement summary (no secret material) */
typedef struct ZozAttestationStatus {
    uint32_t abi_version;
    uint32_t ticket_verified;       /* 1 when ECDSA-P256 ticket signature & freshness passed */
    uint32_t host_text_verified;    /* 1 when host .text ASLR-normalized Merkle root matched */
    uint32_t channel_entangled;     /* 1 when ChannelKey is bound to verified host + ticket */
    uint32_t perm_ceiling;          /* Effective ZOZ_INPUT_PERM_* ceiling from ticket */
    uint32_t host_pid;
    uint64_t verified_at_ms;
} ZozAttestationStatus;

#ifdef __cplusplus
}
#endif
