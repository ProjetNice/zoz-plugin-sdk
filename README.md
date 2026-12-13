# ZoZ 插件 SDK 公开接口

这里提供 Windows 插件的 C/C++ 头文件和 Android 插件的 Java 接口。第一次开发插件，可以先从 [ZoZ 插件模板](https://github.com/ProjetNice/zoz-plugin-templates) 选择示例工程。

## Windows 插件

| 用途 | 入口 |
| --- | --- |
| 用 C++20 调用宿主服务 | [host_sdk.hpp](include/zoz/host_sdk.hpp) |
| 用 C 或其他语言调用桥接库 | [plugin_api.h](include/zoz/plugin_api.h) 和 [sdk_bridge_c.h](include/zoz/sdk_bridge_c.h) |
| 查看数据结构和常量 | [sdk_c_abi.h](include/zoz/sdk_c_abi.h) |
| 声明插件接口与配置 | [contract_attributes.hpp](include/zoz/contract_attributes.hpp) 和 [manifest_spec.hpp](include/zoz/manifest_spec.hpp) |

将 `include/` 和 `third_party/` 加入编译器的头文件搜索路径。链接或运行插件时，从与宿主版本匹配的 **SDK 发行包** 获取闭源运行库。C++ 插件链接 `lib/zoz_sdk_core.lib`，动态调用 C 接口时加载 `bin/zoz_sdk_bridge.dll`。

构建 `cpp-worker` 模板时，将 `ZOZ_SDK_ROOT` 指向发行包的解压目录。模板还需要其中的 CMake 配置和静态库，本仓库单独使用时只提供接口。

## Android 插件

实现 [ZozAndroidPlugin](android/src/io/castscreen/plugin/api/ZozAndroidPlugin.java)，通过 [ZozPluginContext](android/src/io/castscreen/plugin/api/ZozPluginContext.java) 调用宿主提供的功能。

安装 JDK 17，确保 `javac` 和 `jar` 在 PATH 中。在仓库根目录用 PowerShell 生成兼容 Java 8 的接口 JAR。

```powershell
$sources = Get-ChildItem -LiteralPath android/src/io/castscreen/plugin/api -Filter '*.java' -File
$classes = Join-Path 'build' ('classes-' + [guid]::NewGuid().ToString('N'))
[void][System.IO.Directory]::CreateDirectory($classes)
javac --release 8 -encoding UTF-8 -d $classes $sources.FullName
if ($LASTEXITCODE -ne 0) { throw 'Java 接口编译失败' }
jar --create --file build/zoz-android-plugin-api.jar -C $classes .
if ($LASTEXITCODE -ne 0) { throw 'JAR 打包失败' }
```

将 `build/zoz-android-plugin-api.jar` 复制到插件模块的 `libs/` 下，在 Gradle 中仅声明编译期依赖。

```kotlin
dependencies {
    compileOnly(files("libs/zoz-android-plugin-api.jar"))
}
```

运行时由宿主提供这些类。请勿将 `io.castscreen.plugin.api` 打入插件的 DEX。

## 授权

SDK 源码的使用范围见 [LICENSE.txt](LICENSE.txt)。随附的 `json.hpp` 保留原有 MIT 许可，详见 [第三方声明](THIRD_PARTY_NOTICES.txt)。
