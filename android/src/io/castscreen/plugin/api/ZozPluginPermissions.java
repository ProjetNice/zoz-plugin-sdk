package io.castscreen.plugin.api;

/**
 * Canonical least-privilege permission identifiers matching zoz-plugin/v3 manifest permissions[].
 */
public final class ZozPluginPermissions {
    public static final String COMPANION_USB_CHANNEL = "companion.usb_channel";
    public static final String ANDROID_INPUT_INJECT  = "android.input.inject";
    public static final String ANDROID_OVERLAY_HUD   = "android.overlay.hud";
    public static final String ANDROID_TELEMETRY_READ = "android.telemetry.read";
    public static final String ANDROID_SENSOR_MOTION = "android.sensor.motion";
    public static final String ANDROID_ENCODER_TUNE  = "android.encoder.tune";
    public static final String ANDROID_STORAGE_KV    = "android.storage.kv";
    public static final String ANDROID_CLIPBOARD_IME = "android.clipboard_ime";
    public static final String ANDROID_NETWORK_HTTPS = "android.network.https";
    public static final String ANDROID_SOCKET_LOCAL  = "android.socket.local";

    private ZozPluginPermissions() { }
}
