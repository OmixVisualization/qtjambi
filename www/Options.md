# Useful Java System Properties for QtJambi

Following system properties are accepted by QtJambi.
You can specify Java system properties as start argument `-Dproperty=value` or in Java code `System.setProperty("property", "value")`.

## Logging

* `io.qt.log-messages` - By specifying any combination of `ALL`, `CRITICAL`, `DEBUG`, `WARNING`, `FATAL`, `INFO` and `SYSTEM` you can install a message handler forwarding messages of given types to Java logging. In combination with this use following properties to define logging levels. All specified values have to be parsable by [`Level.parse(String)`](https://docs.oracle.com/en/java/javase/11/docs/api/java.logging/java/util/logging/Level.html#parse(java.lang.String)):
    * `io.qt.log.debug.level` - Specify level value to define the log level for `QtDebugMsg` (defaults to `FINEST`)
    * `io.qt.log.critical.level` - Specify level value to define the log level for `QtCriticalMsg` (defaults to `SEVERE`)
    * `io.qt.log.fatal.level` - Specify level value to define the log level for `QtFatalMsg` (defaults to `SEVERE`)
    * `io.qt.log.info.level` - Specify level value to define the log level for `QtInfoMsg` (defaults to `INFO`)
    * `io.qt.log.warning.level` - Specify level value to define the log level for `QtWarningMsg` (defaults to `WARNING`)
* `io.qt.exceptions-for-messages` - By specifying any combination of `ALL`, `CRITICAL`, `DEBUG`, `WARNING`, `FATAL`, `INFO` and `SYSTEM` you can install a message handler causing exceptions to be thrown in the event of a message of given type.

## Runtime Diagnostics

* `io.qt.enable-event-logs` - Specify `true` to activate logging of all handled events with their receivers.
* `io.qt.enable-method-logs` - Specify `true` to activate method logging. *Caution! This highly decreases performance especially in combination with `io.qt.log-messages` or custom message handlers.*
* `io.qt.enable-cleanup-logs` - Specify `true` to log native object cleanup after GC.
* `io.qt.enable-metaobject-logs` - Specify `true` to log metaobject analysis results.
* `io.qt.enable-dangling-pointer-check` - Specify `true` to activate dangling pointer checks.
* `io.qt.enable-signal-argument-check` - Specify `true` to activate signal argument checks where applicable.
* `io.qt.enable-signal-emit-thread-check` - Specify `true` to activate thread checks on signal emits. If a signal is emitted from a foreign thread a warning is given. Install custom handler with `QtUtilities.installSignalEmitThreadCheckHandler` to change this behavior.
* `io.qt.enable-concurrent-container-modification-check` - Specify `true` to activate concurrent modification checks during container iteration.
* `io.qt.enable-thread-affinity-check` - Specify `true` to activate thread affinity checks when calling certain thread-affine methods.
* `io.qt.enable-event-thread-affinity-check` - ...the same applying to access checks during event handling.
* ~~`io.qt.disable-thread-affinity-check`~~ - _check is disabled by default since QtJambi 6.5.1._
* ~~`io.qt.disable-event-thread-affinity-check`~~ - _check is disabled by default since QtJambi 6.5.1._

## Library Management

* `io.qt.library-path-override` - Use this property if you want to force Java to load Qt and QtJambi libraries from other paths than given by `java.library.path`.
* `io.qt.debug` - Specify `debug` to force Java using debug libraries of Qt and QtJambi.
* `io.qt.pluginpath` - Specify list of paths added as plugin search path.

If you don't specify QtJambi's native location in library path QtJambi will extract libraries from native bundles to temporary directory each time at program startup.
Typically, it is a process specific directory purged at program termination. This behavior can be adapted with following properties:

* `io.qt.deploymentdir` - Specify `temp` to let QtJambi extract libraries to temporary directory (default), `user` for the user's cache directory and `common` for the machine-wide cache directory. Specify a target directory (`io.qt.deploymentdir=<path>`) to let them be extracted at the specified location. Except for `temp`, the extracted libraries are kept and reused by subsequent program starts, which considerably reduces startup time.
  * `user` extracts to
    * Windows: `%LOCALAPPDATA%\QtJambi`
    * macOS: `~/Library/Caches/QtJambi`
    * Linux and other Unix systems: `$XDG_CACHE_HOME/qtjambi`, by default `~/.cache/qtjambi`
    
    On macOS and Linux, QtJambi restricts this directory to its owner (permissions `0700`). It logs a warning if the directory belongs to another user or is a symbolic link.
  * `common` extracts to
    * Windows: `%ProgramData%\QtJambi`
    * macOS: `/Library/Caches/QtJambi`
    * Linux and other Unix systems: `/var/cache/qtjambi`
    
    On Linux, `/var/cache` is writable by administrators only. Thus, `/var/cache/qtjambi` has to be populated in advance, e.g. by an installer running the application with administrator rights. Libraries are extracted on demand, so such a run only provides the libraries the application actually loads. On macOS, `/Library/Caches` is writable by all users (sticky bit): the first user starting an application with `common` creates `/Library/Caches/QtJambi` and owns it, other users cannot extract to it afterwards. Create and populate it in advance as administrator if it is shared by several users. On macOS and Linux, QtJambi uses the machine-wide directory only if it belongs to root or the current user, is not writable by group or others and is not a symbolic link; if it does not exist, it must be possible to create it. Otherwise, QtJambi logs a warning and extracts to the user's cache directory instead. On Windows, `%ProgramData%` is writable by all users by default. Restrict the write permissions of `%ProgramData%\QtJambi` if the directory is shared by several users, otherwise one user could place libraries loaded by another user. QtJambi logs a warning if other users are allowed to add files to this directory.

  To populate a persistent location in advance, e.g. the machine-wide directory with administrator rights, run the extractor with the same class path as the application (QtJambi jars and all native bundles):
  ```
  java -cp <jars> io.qt.internal.LibraryExtractor common
  ```
  Instead of `common`, specify `user` or a directory. The extractor extracts all libraries, plugins and QML files of all native bundles on the class path without loading them. It reports every file it cannot extract and exits with code 1 in this case.

  In these persistent locations (`user`, `common` or a path), every native bundle is extracted to a subdirectory named after a hash of its content, e.g. `v6.12.1-windows-x64/qtjambi-693e68d4fe279d43` and `v6.12.1-windows-x64/Qt6.12.1-4cd44f02102dfdcd` for all Qt libraries. Thus, a changed bundle of the same version gets a new directory and never reuses stale files. Files are written atomically, so several processes may start concurrently and an interrupted extraction is repaired at the next start.

  On Windows, libraries can only be loaded from paths with at most 251 characters (`java.exe` is not long-path aware, so `LongPathsEnabled` has no effect). Below the specified directory, QtJambi needs up to about 140 characters, so a directory specified by `io.qt.deploymentdir=<path>` should not be longer than about 110 characters. If it is too long, QtJambi logs a warning and extracts to the user's cache directory (`user`) instead.
* `io.qt.deployment-cleanup-days` - Number of days after which unused directories in a persistent deployment location (`io.qt.deploymentdir` set to `user`, `common` or a path) are deleted in the background, including those of other QtJambi versions. Default is `30`, `0` disables the cleanup.
* `io.qt.keep-temp-deployment` - Specify `true` to avoid library deletion at program termination. The libraries remain in temporary directory instead.
* `io.qt.no-native-deployment` - Specify `true` if you want to inhibit the search for native library bundles at all and load QtJambi from library path instead.
* `io.qt.software-opengl` - (Windows only) Controls the extraction of Qt's software OpenGL library `opengl32sw.dll`, which Qt only loads if no usable OpenGL driver is available or software rendering is requested. Specify `async` (default) to extract it in a background thread (loading QtOpenGL waits for it), `lazy` to extract it when QtOpenGL is loaded and `eager` to extract it together with QtGui. Setting `QT_OPENGL=software` implies `eager`. Use `eager` if your application creates OpenGL contexts by means of QtGui only (e.g. `QOpenGLContext` without any OpenGL-related module) and must run on systems without OpenGL driver.

Library extraction only takes place if QtJambi does not detect the required libraries elsewhere (e.g. in `io.qt.library-path-override`, `java.library.path` or system's library path).

## Debugging

When using a native debugger to debug your application you need to provide debuginfo along with the native Qtjambi libraries.
This information is available in specific bundles corresponding to native bundles. QtJambi will extract the debug info files if you enable it with `io.qt.provide-debuginfo=true`.
The extraction behavior can be adapted by following properties: 

* `io.qt.provide-debuginfo` - Specify `true` to let QtJambi extract debuginfo files.

Along with debuginfo files, source code files could be extracted. However, this is not done unless you specify a target sources directory:

* `io.qt.sourcesdir` - Specify `temp` to let QtJambi extract source code files to temporary directory, `user` for the user's cache directory and `common` for the machine-wide cache directory (same locations as for `io.qt.deploymentdir`). Specify a target directory (`io.qt.sourcesdir=<path>`) to let them be extracted at the specified location.

## Development

For development purpose it is possible to let QtJambi extract header files from native bundles. 

* `io.qt.headersdir` - Specify `user` to let QtJambi extract header files to the user's cache directory. Specify `common` to let them be extracted to the machine-wide cache directory (same locations as for `io.qt.deploymentdir`). Specify a target directory to let them be extracted there. On Windows (MSVC), the import libraries `lib/QtJambi*.lib` contained in the generator bundle are extracted to this directory as well, next to the header files, to link generated code against QtJambi. They are not extracted otherwise.

## QtJambi Runtime

* `io.qt.allow-nonfinal-signals` - Specify `true` to avoid exception to be thrown when detecting non-final signal declarations.
* `io.qt.allow-nonfinal-qproperties` - Specify `true` to avoid exception to be thrown when detecting non-final QProperty declarations.
* `io.qt.no-library-shutdown-hook` - Specify `true` to avoid library shutdown at program termination.
* `io.qt.no-app-deletion` - Specify `true` if you combine native code with Java code and your `QCoreApplication` instance has been created elsewhere than inside Java.
* `io.qt.no-exception-forwarding-from-meta-calls` - Specify `true` to avoid `QMetaObject` calls (like method invocation and property access) forwarding exceptions to the Qt caller in any case (it is avoided by default in case of Qml-related QObjects).
* `io.qt.no-exception-forwarding-from-virtual-calls` - Specify `true` to avoid virtual calls (i.e. Java overrides) forwarding exceptions to the Qt caller in any case.
* `io.qt.avoid-jni-global-references` - Specify `true` to avoid using JNI global references. Instead, QtJambi will use a Java `HashMap` to manage references. (default on Android)
* `io.qt.use-jni-global-references` - Only on Android: Specify `true` to let QtJambi use JNI global references instead of `HashMap` to manage references.
* `io.qt.disable-thread-purger` - Specify `true` to not starting a watcher thread for purging Java-related thread data.
* `io.qt.legacy-function-pointers` - Specify `true` to create native function pointers for Java callbacks (e.g. `QEasingCurve.setCustomType`, `QVariantAnimation.registerInterpolator`) from precompiled functions and function pointer libraries instead of allocating them in executable memory at runtime (legacy option). Runtime allocation is the default since QtJambi 6.12.1 on Windows x64/arm64, Linux x64/arm64, macOS and Android; on other platforms, or if the system refuses executable memory, QtJambi uses the legacy function pointers automatically. Alternatively set the environment variable `QTJAMBI_LEGACY_FUNCTION_POINTERS`.
* `io.qt.disable-invalid-modelindex-singleton` - Specify `true` to convert every invalid `QModelIndex` passed from Qt to Java into a separate Java copy. By default, all invalid `QModelIndex` objects share one immutable Java object (since QtJambi 6.12.1).
* `io.qt.resourcepath` - (semi)colon-separated list of jar files or directories to be added as Qt resource path at initialization. Skips classpath from being used.
* `io.qt.no-classpath-to-resourcepath` - Specify `true` to not adding Java classpath to Qt resource path. You may neeed to do this manually by using `QResource.addClassPath`.
* `io.qt.no-directories-to-resourcepath` - Specify `true` to not adding Java classpath directories to Qt resource path (jar files only). This has no effect on `QResource.addClassPath`.
* `io.qt.allow-classfiles-as-resource` - Specify `true` to allow `.class` files in jar bundles to be found by Qt resources.
* `io.qt.allow-meta-inf-as-resource` - Specify `true` to add the META-INF of jar files to Qt resource path (legacy option).
* `io.qt.resource-cache-timeout` - Specify the amount of time in milliseconds a resource is kept alive in cache.

## QML

* `io.qt.enable-qml-debugging` - Specify `true` to allow QML debugging for the entire runtime of the application.
* ~~`io.qt.enabled-qml-debugging`~~ - Specify `true` to allow QML debugging for the entire runtime of the application.
* `io.qt.enable-qml-debugging-nowarn` - ...also inhibits a security warning.
* ~~`io.qt.enabled-qml-debugging-nowarn`~~ - ...also inhibits a security warning.

Along with this use program argument `-qmljsdebugger=...` to enable QML debugging for Qt. 

## Experimental Features

* `io.qt.experimental.fast-jni` - Specify `true` to enable improved gathering of JNI environment during native calls
* `io.qt.experimental.fast-jni-for-overrides` - Specify `true` to enable improved gathering of JNI environment during native virtual calls
* ~~`io.qt.experimental.allocated-function-pointers`~~ - _enabled by default since QtJambi 6.12.1, see `io.qt.legacy-function-pointers`. `false` still selects the legacy function pointers; the environment variable `QTJAMBI_ALLOCATED_FUNCTION_POINTERS` is no longer evaluated._

Following properties deal with the improvement of item model performance:

* `io.qt.experimental.item-model-cached-virtuals` - Specify `true` to cache the return values of item model's `rowCount()` and `columnCount()` to improve performance of item views.
* ~~`io.qt.experimental.enable-invalid-modelindex-singleton`~~ - _enabled by default since QtJambi 6.12.1, see `io.qt.disable-invalid-modelindex-singleton`._
* `io.qt.experimental.enable-ephemeral-modelindexes` - Specify `true` to call virtual Java methods with an alias for QModelIndex arguments instead of submitting a copies. These alias objects are invalidated after use.
