package io.castscreen.plugin.api;

import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;

/**
 * Immutable runtime descriptor parsed from a verified zoz-android-payload/v1 envelope and manifest.
 */
public final class ZozPluginDescriptor {
    public static final String RUNTIME_DEX    = "android-dex/v1";
    public static final String RUNTIME_SCRIPT = "quickjs-script/v1";
    public static final String RUNTIME_APK    = "android-apk/v1";

    public static final String MODE_TETHERED   = "tethered";
    public static final String MODE_STANDALONE = "standalone";
    public static final String MODE_HYBRID     = "hybrid";

    public static final String DOMAIN_APP       = "app";
    public static final String DOMAIN_ADB_SHELL = "adb_shell";

    public static final String PERSIST_MEMORY_ONLY     = "memory_only";
    public static final String PERSIST_ENCRYPTED_CACHE = "encrypted_cache";

    public final String id;
    public final String name;
    public final String version;
    public final String runtimeType;
    public final String entryClass;
    public final String packageName;
    public final String connectivityMode;
    public final String executionDomain;
    public final String persistence;
    public final Set<String> permissions;
    public final List<String> allowedHttpsHosts;
    public final List<Integer> allowedLocalPorts;

    public ZozPluginDescriptor(
            String id,
            String name,
            String version,
            String runtimeType,
            String entryClass,
            String packageName,
            String connectivityMode,
            String executionDomain,
            String persistence,
            Set<String> permissions,
            List<String> allowedHttpsHosts) {
        this(id, name, version, runtimeType, entryClass, packageName,
                connectivityMode, executionDomain, persistence,
                permissions, allowedHttpsHosts, Collections.<Integer>emptyList());
    }

    public ZozPluginDescriptor(
            String id,
            String name,
            String version,
            String runtimeType,
            String entryClass,
            String packageName,
            String connectivityMode,
            String executionDomain,
            String persistence,
            Set<String> permissions,
            List<String> allowedHttpsHosts,
            List<Integer> allowedLocalPorts) {
        if (id == null || id.isEmpty()) throw new IllegalArgumentException("plugin id required");
        if (version == null || version.isEmpty()) throw new IllegalArgumentException("plugin version required");
        this.id = id;
        this.name = (name == null || name.isEmpty()) ? id : name;
        this.version = version;
        this.runtimeType = (runtimeType == null || runtimeType.isEmpty()) ? RUNTIME_DEX : runtimeType;
        this.entryClass = entryClass;
        this.packageName = packageName;
        this.connectivityMode = (connectivityMode == null || connectivityMode.isEmpty()) ? MODE_HYBRID : connectivityMode;
        this.executionDomain = (executionDomain == null || executionDomain.isEmpty()) ? DOMAIN_APP : executionDomain;
        this.persistence = (persistence == null || persistence.isEmpty()) ? PERSIST_MEMORY_ONLY : persistence;
        this.permissions = permissions == null
                ? Collections.<String>emptySet()
                : Collections.unmodifiableSet(new LinkedHashSet<String>(permissions));
        this.allowedHttpsHosts = allowedHttpsHosts == null
                ? Collections.<String>emptyList()
                : Collections.unmodifiableList(new ArrayList<String>(allowedHttpsHosts));
        this.allowedLocalPorts = allowedLocalPorts == null
                ? Collections.<Integer>emptyList()
                : Collections.unmodifiableList(new ArrayList<Integer>(allowedLocalPorts));
    }
}
