package io.castscreen.plugin.api;

/**
 * Primary lifecycle and diskless hot-swap contract for Android Dex plugins (android-dex/v1).
 * Implementations must expose a public zero-argument constructor.
 */
public interface ZozAndroidPlugin {
    void onLoad(ZozPluginContext context) throws Exception;

    void onStart() throws Exception;

    void onStop();

    void onUnload();

    default void onCompanionMessage(String topic, byte[] payload) { }

    default void onSettingsChanged(String settingsJson) { }

    /**
     * Invoked right before an atomic in-memory hot-swap to a newer version of the same plugin ID.
     * Return serialized transient state (or {@code null} if stateless) to transfer to the new generation.
     */
    default byte[] onHotSwapSaveState() {
        return null;
    }

    /**
     * Invoked on the newly preloaded generation prior to {@link #onStart()} when upgrading in memory.
     */
    default void onHotSwapRestoreState(byte[] state) { }
}
