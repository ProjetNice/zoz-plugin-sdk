package io.castscreen.plugin.api;

import java.util.Map;

/**
 * Capability-gated host context provided to each loaded Android plugin instance.
 * Plugins cannot access internal host implementation classes directly and must interact
 * exclusively through this audited facade.
 */
public interface ZozPluginContext {
    int LOG_DEBUG = 1;
    int LOG_INFO  = 2;
    int LOG_WARN  = 3;
    int LOG_ERROR = 4;

    String pluginId();

    String version();

    ZozPluginDescriptor descriptor();

    boolean hasPermission(String permission);

    void requirePermission(String permission) throws SecurityException;

    String settingsJson();

    /**
     * Sends a message over the dedicated P2 64 KB/s USB AOA NRU1 companion channel to the PC host.
     * Requires {@link ZozPluginPermissions#COMPANION_USB_CHANNEL}.
     */
    boolean sendCompanionMessage(String topic, byte[] utf8Payload);

    void log(int level, String message);

    /**
     * Resolves an optional capability bridge (InputBridge, OverlayBridge, TelemetryBridge, StorageBridge).
     * Throws {@link SecurityException} if the plugin lacks the required permission for the bridge,
     * or returns {@code null} if the capability is unavailable in the current execution domain.
     */
    <T> T getCapability(Class<T> capabilityInterface);

    /** Domain 1: Zero-Accessibility cross-app touch & key injection (normalized 0..65535 coordinates). */
    interface InputBridge {
        void tap(int normX, int normY) throws Exception;
        void swipe(int startNormX, int startNormY, int endNormX, int endNormY, int durationMs) throws Exception;
        void touchAction(int action, int pointerId, int normX, int normY) throws Exception;
        void keyEvent(int keyCode, int action) throws Exception;
    }

    /** Domain 2: Touch-passthrough HUD & interactive floating window overlay manager. */
    interface OverlayBridge {
        void submitHudSceneJson(String sceneJson);
        void attachNativeView(String slotId, Object androidView, boolean touchable);
        void detachSlot(String slotId);
    }

    /** Domain 3: Real-time projection telemetry, motion sensors, and hardware encoder tuning. */
    interface TelemetryBridge {
        interface MotionListener {
            void onSample(int sensorType, long timestampNs, float x, float y, float z);
        }
        String latestSnapshotJson();
        void requestIdrKeyframe();
        boolean setBitrateCeilingBps(int maxBitrateBps);
        void subscribeMotion(int rateHz, MotionListener listener);
        void unsubscribeMotion();
    }

    /** Domain 4: Isolated encrypted/in-memory KV store, clipboard/IME bridge, and allowlisted HTTPS. */
    interface StorageBridge {
        void putBytes(String key, byte[] data);
        byte[] getBytes(String key);
        void remove(String key);
        void setClipboardText(String text, boolean autoPaste);
        byte[] httpsRequest(String method, String url, Map<String, String> headers, byte[] body, int timeoutMs) throws Exception;
    }

    /**
     * Domain 5: User-authorized local loopback (127.0.0.1) IPC bridge for external independent apps/services.
     * Requires {@link ZozPluginPermissions#ANDROID_SOCKET_LOCAL} and explicit user risk-disclaimer consent.
     */
    interface LocalSocketBridge {
        byte[] requestTcp(int port, byte[] requestPayload, int timeoutMs) throws Exception;
        void sendUdp(int port, byte[] datagramPayload) throws Exception;
    }
}
