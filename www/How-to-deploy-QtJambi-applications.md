# How To Deploy QtJambi Applications

You can ship your Java-based application as platform-dependent
executable by using the *QtJambi application deployer tool*. Therefore,
download **qtjambi-deployer.jar** from the release of your choice 
along with platform-dependent **qtjambi-deployer-native-X.jar** for all platforms you aim at.

In the examples below, we assume you created an application in a jar
file `my-company-app.jar` with main class `my.company.app.Main`
depending on `qtjambi-6.12.1.jar`.

Call the app deployer as shown below. Make sure the library path points
to the *Qt* libraries being `bin` on *Windows* and `lib`
on *Linux* and *macOS*.

``` shell
java -Djava.library.path=<path to Qt libraries>
     -p qtjambi-6.12.1.jar:qtjambi-deployer-6.12.1.jar
     -m qtjambi.deployer app
```

Alternative way to call it:

``` shell
java -Djava.library.path=<path to Qt libraries>
     -cp qtjambi-6.12.1.jar:qtjambi-deployer-6.12.1.jar
     io.qt.qtjambi.deployer.Main app
```


Subsequently, you specify arguments for *QtJambi deployer*
to create the platform-dependent executable. The executable is then
equipped with all arguments needed by Java to execute the program.

Possible arguments are:

  - `--executable=...` location of the platform-dependent
    *QtJambiLauncher* executable's location (optional if qtjambi-deployer-native components are in classpath)
  - `--class-path=...` class path to be used by Java to find all
    required classes relative to the executable's location. Use path separator `;` on Windows and `:` on Linux/macOS.
  - `--module-path=...` module path to be used by Java to find all
    required classes relative to the executable's location. Use path separator `;` on Windows and `:` on Linux/macOS.
  - `--library-path=...` path to *Qt* and other required
    libraries relative to the executable's location. Use path separator `;` on Windows and `:` on Linux/macOS.
  - `--jvm-path=...` path to Java Runtime Environment relative to the
    executable's location
  - `--autodetect-jvm` alternatively you can let the program detect Java
    automatically (minimum version required)
  - `--minversion-jvm=...` required when autodetection of Java is
    enabled
  - `--application=...` name of the generated application
  - `--filter=...` filters the program arguments. 
     All program arguments starting with the given filter are treated as JVM argument.
	 (Can be used multiple times)
  - `--dir=...` target directory to place the prepared binary
  - `--ico=...` icon of the executable (`.ico` file, Windows only), see [Deploying on Windows](#deploying-on-windows)
  - ...additional Java runtime arguments after `-- `

*Make sure you specify all `--xyz-path=...` relative to the bundle (macOS) and executable (Windows/Linux), respectively.*
For Android, the deployer creates an app (APK) instead of an executable, see [Deploying on Android](#deploying-on-android).

## Further Deployer Commands

Besides `app`, the deployer provides these commands:

  - `plugin` prepares the loader library of a Qt plugin implemented in Java, see [Custom Plugin Libraries](Characteristics-of-QtJambi.md#custom-plugin-libraries).
  - `qml` prepares a QML module implemented in Java.
  - `qt` creates the native bundles of Qt libraries, see [How to bundle Qt libraries](How-to-bundle-Qt-libraries.md).
  - `batch --jobs=<file>` runs several of these jobs in one Java process, so QtJambi is loaded only once.
    Each line of the UTF-8 encoded job file is one job with its arguments separated by tab characters,
    e.g. `plugin<TAB>--class-name=my.company.CustomImageIOPlugin<TAB>...`; empty lines and lines starting with `#` are skipped.
    A failing job does not stop the batch; the deployer reports all failed jobs at the end and exits with an error.

For `plugin` and `qml`, the native loader library of each target platform can be given as `--plugin-library=<platform>:<path>`
and `--jarimport=<platform>:<path>` (path separator `;` on Windows), e.g. `--plugin-library=macos:libQtJambiPlugin.dylib`.
Its debug information (`.pdb`, `.dll.debug`, `.dSYM`, `.debug`) is copied along with it.

## Deploying on Windows

On *Windows*, the executable needs to be located in the same directory
as the `Qt6Core.dll`. We design the target directory structure as
follows:

``` shell
installation directory
    | bin
        | Qt6Core.dll
        | Qt6Gui.dll
        | Qt6Widgets.dll
        | MyCompanyApp.exe
    | plugins
        | ... (platforms, styles and others)
	| qml (only when using QtQml)
	| resources (only when using QtWebEngine)
    | lib
        | qtjambi-6.12.1.jar
        | qtjambi-native-windows-x64-6.12.1.jar
        | my-company-app.jar
    | jre
        | ... (Java Runtime Environment)
```

To create the corresponding executable `MyCompanyApp.exe` you need to
append the following commands to the above listed *QtJambi deployer* command:

``` shell
java -Djava.library.path=<path to Qt libraries>
     -p qtjambi-6.12.1.jar;qtjambi-deployer-6.12.1.jar
     -m qtjambi.deployer app
     --application=MyCompanyApp
     --executable=utilities/QtJambiLauncher.exe
     --class-path=../lib/my-company-app.jar;../lib/qtjambi-6.12.1.jar;../lib/qtjambi-native-windows-x64-6.12.1.jar
     --library-path=.
     --jvm-path=../jre
     --main-class=my.company.app.Main
     --dir=output directory (may be installation directory)
```

To give the executable an icon of your own, add `--ico=<file.ico>`. The deployer replaces the launcher's icon
resources itself, so this works on every host operating system, also when preparing the Windows executable on Linux or macOS.

## Deploying on Linux

On *Linux*, the executable searches for library `libQt6Core.so` in
directory `lib` or `../lib`. We design the target directory structure as
follows:

``` shell
installation directory
    | MyCompanyApp
    | plugins
        | ... (platforms, styles and others)
	| qml (only when using QtQml)
	| resources (only when using QtWebEngine)
	| libexec (only when using QtWebEngine)
    | lib
        | libQt6Core.so[.6.12.1]
        | libQt6Gui.so[.6.12.1]
        | libQt6Widgets.so[.6.12.1]
        | qtjambi-6.12.1.jar
        | qtjambi-native-linux-x64-6.12.1.jar
        | my-company-app.jar
    | jre
        | ... (Java Runtime Environment)
```

To create the corresponding executable `MyCompanyApp` you need to append
the following commands to the above listed *QtJambi deployer* command:

``` shell
java -Djava.library.path=<path to Qt libraries>
     -p qtjambi-6.12.1.jar:qtjambi-deployer-6.12.1.jar
     -m qtjambi.deployer app
     --application=MyCompanyApp
     --executable=utilities/QtJambiLauncher
     --class-path=lib/my-company-app.jar:lib/qtjambi-6.12.1.jar:lib/qtjambi-native-linux-x64-6.12.1.jar
     --library-path=lib
     --jvm-path=jre
     --main-class=my.company.app.Main
     --dir=output directory (may be installation directory)
```

## Deploying on macOS

On *macOS*, the executable searches for framework `QtCore.framework`
inside of the app bundle or in directory `lib`. Thus, you can place all
libraries and even Java inside of the bundle or use a directory design
similar to *Linux*. Here, we design the target directory structure as
follows:

``` shell
installation directory
    | MyCompanyApp.app
        | Contents
            | MacOS
                | MyCompanyApp
            | plugins
                | ... (platforms, styles and others)
            | qml (only when using QtQml)
            | Frameworks
                | QtCore.framework
                | QtGui.framework
                | QtWidgets.framework
             | lib
                | qtjambi-6.12.1.jar
                | qtjambi-native-macos-6.12.1.jar
                | my-company-app.jar
            | jre
                | ... (Java Runtime Environment)
            | Resources
            | Info.plist
            | PkgInfo
```

To create the corresponding executable `MyCompanyApp.app` you need to
append the following commands to the above listed *QtJambi deployer* command:

``` shell
java -Djava.library.path=<path to Qt libraries>
     -p qtjambi-6.12.1.jar:qtjambi-deployer-6.12.1.jar
     -m qtjambi.deployer app
     --application=MyCompanyApp
     --executable=utilities/QtJambiLauncher.app
     --class-path=MyCompanyApp.app/Contents/lib/my-company-app.jar:MyCompanyApp.app/Contents/lib/qtjambi-6.12.1.jar:MyCompanyApp.app/Contents/lib/qtjambi-native-macos-6.12.1.jar
     --library-path=MyCompanyApp.app/Contents/Frameworks
     --jvm-path=MyCompanyApp.app/Contents/jre
     --main-class=my.company.app.Main
     --dir=output directory (may be installation directory)
```

### Code signing on macOS

If you sign or notarize your application with *Hardened Runtime*, macOS enforces *library validation*:
a process may only load libraries signed with its own Team ID. Qt libraries are signed by The Qt Company,
QtJambi's libraries are signed ad hoc. Without further measures, your application cannot load them
("mapping process and mapped file (non-platform) have different Team IDs"). Either

* add the entitlement `com.apple.security.cs.disable-library-validation` to the signature of the executable
  (and of the bundled Java runtime, if you sign it yourself), or
* re-sign all Qt and QtJambi libraries and frameworks with your own Developer ID.

This applies independently of how the libraries are deployed, including libraries extracted from the native bundles at runtime.
Common Java runtimes distributed for macOS (e.g. Temurin) already contain `disable-library-validation`.

Qt frameworks extracted from QtJambi's native bundles do not contain their headers and `_CodeSignature` directory.
Therefore, `codesign --verify` reports `invalid resource directory` for them. This does not affect loading:
the binaries keep their original signature, and quarantine attributes are not checked when libraries are loaded.

## Deploying on Android

With `--platform=android-arm64` (or `android-arm`, `android-x64`, `android-x86`) the deployer builds a signed
Android app (APK, or an [app bundle](#android-app-bundles) for Google Play) from your jars, without Android Studio
or the Android Gradle plugin. Several platforms separated by comma
create one app for all of them; `--platform=android` takes all platforms whose QtJambi native bundle is in the class path.
The app can be built on Windows, Linux and macOS.

Requirements:

* An Android SDK with *build-tools* (`aapt2`, `lib/d8.jar`, `lib/apksigner.jar`) and a *platform* (`android.jar`),
  e.g. installed by Android Studio or by `sdkmanager "build-tools;35.0.0" "platforms;android-35"`. No NDK is needed.
  The deployer finds the SDK by `--android-sdk`, `ANDROID_HOME`, `ANDROID_SDK_ROOT` or Android Studio's default location
  and uses the newest build-tools and platform unless `--android-build-tools` and `--android-platform` are given.
* The Qt libraries for Android as bundles `qt-*-native-android-*.jar`, see [How to bundle Qt libraries](How-to-bundle-Qt-libraries.md).

``` shell
java -Djava.library.path=<path to Qt libraries of this computer>
     -p qtjambi-6.12.1.jar:qtjambi-deployer-6.12.1.jar
     -m qtjambi.deployer app
     --platform=android-arm64
     --application=MyCompanyApp
     --main-class=my.company.app.Main
     --class-path=my-company-app.jar:qtjambi-6.12.1.jar:qtjambi-native-android-arm64-6.12.1.jar
     --qt-bundles=<directory containing qt-*-native-android-*.jar>
     --dir=output directory
```

Without a Qt installation on the building computer, put the native bundles of this computer on the class path
instead of `-Djava.library.path`, e.g. on macOS:
`-cp qtjambi-native-macos-6.12.1.jar:qtjambi-deployer-native-macos-6.12.1.jar:qt-lib-core-native-macos-6.12.1.jar`
(native bundles are no Java modules, so they cannot be given by `-p`).

The result is `<dir>/MyCompanyApp.apk`, to be installed with `adb install MyCompanyApp.apk`.
Your `main` method is started by QtJambi when the app is launched (the main class is given by the manifest entry `qtjambi.main`).

The class path contains your application's jars or class directories, the QtJambi jars of the modules you use and
the QtJambi native bundles for Android (`qtjambi-native-android-<platform>`, `qtjambi-<module>-native-android-<platform>`),
e.g. as resolved by Maven or Gradle. All of them are packed into the app.
Of the Qt bundles, only the Qt libraries are packed that the native libraries of the class path need,
together with the Qt plugins whose Qt libraries are part of the app and the Java part of the used bundles
(`qt-*-native-android-common`: Qt's Android classes and QML modules). For QML apps, the deployer reads the imports of the
`.qml` files in the class path and of the modules' `qmldir` files; the Qt Quick Controls style *Material* is always included,
because Qt uses it on Android.

Further arguments:

  - `--qt-modules=...` Qt libraries packed in addition, e.g. `quickcontrols2`, a whole bundle like `qt-lib-quick`, or `all`
  - `--qml-imports=...` QML modules used by the app in addition to the imports found in `.qml` files,
    e.g. `QtQuick.Controls` if your QML is not part of the class path
  - `--android-package=...` package name of the app (default: package of the main class)
  - `--android-label=...` name shown by the launcher (default: application name), also a string resource like `@string/app_name`
  - `--android-res=...` resource directories of the app in Android's `res` layout (`mipmap-*`, `drawable-*`, `values-*`, ...),
    separated by path separator. They overlay the deployer's resources. `mipmap*/ic_launcher` (and `ic_launcher_round`)
    becomes the launcher icon, e.g. in all densities or as adaptive icon (`mipmap-anydpi-v26/ic_launcher.xml`).
  - `--android-manifest=...` your `AndroidManifest.xml`, completed by the deployer: your entries win, missing ones are added
    (package, versions, `uses-sdk`, permissions, the attributes of `<application>`, the meta-data `qtjambi.main`,
    Qt's activity `org.qtproject.qt.android.bindings.QtActivity` and its meta-data `android.app.lib_name`).
    Declare Qt's activity yourself to give it intent filters (e.g. deep links) or attributes like `android:screenOrientation`;
    if another activity has the launcher intent filter, Qt's activity is added without it.
    Keep `android:extractNativeLibs="true"`: QtJambi loads the native libraries from the file system.
  - `--android-version-code=...`, `--android-version-name=...` version of the app (default: 1 and 1.0)
  - `--android-min-sdk=...`, `--android-target-sdk=...` API levels (default: 28 and the API level of the SDK platform)
  - `--android-permission=...` permissions, e.g. `INTERNET,CAMERA`
  - `--application-icon=...` launcher icon (`.png` file); for icons in several densities use `--android-res`
  - `--android-exclude=...` classes and resources of the class path not packed into the app, e.g. `com/example/Test*`
  - `--android-debuggable` debuggable app also in release configuration (e.g. for `adb shell run-as`)
  - `--configuration=debug` uses the debug bundles if available and creates a debuggable app
  - `--android-keystore=...`, `--android-key-alias=...`, `--android-ks-pass=...`, `--android-key-pass=...`
    signing key of a release; passwords in *apksigner* syntax: `pass:<password>`, `env:<variable>` or `file:<file>`.
    Without keystore, the app is signed with the debug key `~/.android/debug.keystore` (created if missing), like by Android Studio.
  - `--android-format=aab` creates an Android App Bundle instead of an APK, see below
  - `--android-bundletool=...` bundletool jar for app bundles, e.g. `bundletool-all-1.18.3.jar`

All `--xyz-path` and JVM arguments of the desktop platforms are ignored for Android.
The app contains the native libraries compressed and extracts them at installation (`extractNativeLibs`).

### Android App Bundles

App stores like Google Play take apps as Android App Bundle (AAB). With `--android-format=aab` the deployer creates
`<dir>/MyCompanyApp.aab` signed by the given keystore (the upload key); the store creates and signs the APKs for the devices.
App bundles are built by Google's *bundletool*, which is not part of the Android SDK. The deployer runs bundletool
found in its own class path, or the jar given by `--android-bundletool=<file>` (all-in-one jar from
[bundletool's releases](https://github.com/google/bundletool/releases)).
bundletool is only available in Google's Maven repository. The deployer's POM lists it as optional dependency:
add it to your build if you create app bundles (complete builds: [Maven](#building-the-app-with-maven),
[Gradle](#building-the-app-with-gradle)), e.g. with Maven:

``` xml
<repositories>
    <repository>
        <id>google</id>
        <url>https://maven.google.com</url>
    </repository>
</repositories>
<dependencies>
    <dependency>
        <groupId>com.android.tools.build</groupId>
        <artifactId>bundletool</artifactId>
        <version>1.18.3</version>
    </dependency>
</dependencies>
```

Without Maven, put bundletool's jar and its dependencies on the deployer's class path (`-cp`).
The deployer needs a JDK (not only a JRE) for signing the bundle with `jarsigner`.
To test an app bundle on a device, let bundletool create the APKs:
`bundletool build-apks --bundle=MyCompanyApp.aab --output=MyCompanyApp.apks --ks=...` and `bundletool install-apks --apks=MyCompanyApp.apks`.

### Building the app with Maven

The deployer can run in the `package` phase of your Maven build. The QtJambi artifacts of the app (Java modules and the
native components for Android) are normal dependencies; the deployer and the QtJambi native components of the building
computer are `provided`, so they are not part of the app. *maven-dependency-plugin* puts both class paths into properties,
*exec-maven-plugin* runs the deployer with them:

```xml
<project>
    ...
    <properties>
        <qtjambi.version>6.12.1</qtjambi.version>
        <!-- Android platform of the app -->
        <android.platform>android-arm64</android.platform>
        <!-- apk, or aab for Google Play: mvn package -Dandroid.format=aab -->
        <android.format>apk</android.format>
        <!-- Qt for Android as bundles, created by: deployer qt -->
        <qt.android.bundles>${project.basedir}/qt-bundles</qt.android.bundles>
        <!-- Qt libraries of the building computer for running the deployer -->
        <qt.host.libraries>C:/Qt/6.12.1/msvc2022_64/bin</qt.host.libraries>
    </properties>

    <profiles>
        <!-- app bundles need bundletool (Google's Maven repository) in the deployer's class path -->
        <profile>
            <id>aab</id>
            <activation><property><name>android.format</name><value>aab</value></property></activation>
            <repositories>
                <repository>
                    <id>google</id>
                    <url>https://maven.google.com</url>
                </repository>
            </repositories>
            <dependencies>
                <dependency>
                    <groupId>com.android.tools.build</groupId>
                    <artifactId>bundletool</artifactId>
                    <version>1.18.3</version>
                    <scope>provided</scope>
                </dependency>
            </dependencies>
        </profile>
        <!-- QtJambi native components of the building computer for running the deployer -->
        <profile>
            <id>windows</id>
            <activation><os><family>windows</family></os></activation>
            <properties><qtjambi.host>windows-x64</qtjambi.host></properties>
        </profile>
        <profile>
            <id>macos</id>
            <activation><os><family>mac</family></os></activation>
            <properties><qtjambi.host>macos</qtjambi.host></properties>
        </profile>
        <profile>
            <id>linux</id>
            <activation><os><family>unix</family><name>Linux</name></os></activation>
            <properties><qtjambi.host>linux-x64</qtjambi.host></properties>
        </profile>
    </profiles>

    <dependencies>
        <!-- the app: QtJambi modules and their native components for Android -->
        <dependency>
            <groupId>io.qtjambi</groupId>
            <artifactId>qtjambi</artifactId>
            <version>${qtjambi.version}</version>
        </dependency>
        <dependency>
            <groupId>io.qtjambi</groupId>
            <artifactId>qtjambi-native-${android.platform}</artifactId>
            <version>${qtjambi.version}</version>
            <scope>runtime</scope>
        </dependency>
        <!-- the deployer running on the building computer: provided, so not part of the app -->
        <dependency>
            <groupId>io.qtjambi</groupId>
            <artifactId>qtjambi-deployer</artifactId>
            <version>${qtjambi.version}</version>
            <scope>provided</scope>
        </dependency>
        <dependency>
            <groupId>io.qtjambi</groupId>
            <artifactId>qtjambi-native-${qtjambi.host}</artifactId>
            <version>${qtjambi.version}</version>
            <scope>provided</scope>
        </dependency>
        <dependency>
            <groupId>io.qtjambi</groupId>
            <artifactId>qtjambi-deployer-native-${qtjambi.host}</artifactId>
            <version>${qtjambi.version}</version>
            <scope>provided</scope>
        </dependency>
    </dependencies>

    <build>
        <plugins>
            <plugin>
                <groupId>org.apache.maven.plugins</groupId>
                <artifactId>maven-dependency-plugin</artifactId>
                <version>3.8.1</version>
                <executions>
                    <!-- class path of the app: compile and runtime dependencies -->
                    <execution>
                        <id>android-class-path</id>
                        <phase>package</phase>
                        <goals><goal>build-classpath</goal></goals>
                        <configuration>
                            <includeScope>runtime</includeScope>
                            <outputProperty>android.class.path</outputProperty>
                        </configuration>
                    </execution>
                    <!-- class path of the deployer: compile and provided dependencies -->
                    <execution>
                        <id>deployer-class-path</id>
                        <phase>package</phase>
                        <goals><goal>build-classpath</goal></goals>
                        <configuration>
                            <includeScope>compile</includeScope>
                            <outputProperty>deployer.class.path</outputProperty>
                        </configuration>
                    </execution>
                </executions>
            </plugin>
            <plugin>
                <groupId>org.codehaus.mojo</groupId>
                <artifactId>exec-maven-plugin</artifactId>
                <version>3.5.0</version>
                <executions>
                    <execution>
                        <id>android-app</id>
                        <phase>package</phase>
                        <goals><goal>exec</goal></goals>
                        <configuration>
                            <executable>${java.home}/bin/java</executable>
                            <arguments>
                                <argument>-Djava.library.path=${qt.host.libraries}</argument>
                                <argument>-cp</argument>
                                <argument>${deployer.class.path}</argument>
                                <argument>io.qt.qtjambi.deployer.Main</argument>
                                <argument>app</argument>
                                <argument>--platform=${android.platform}</argument>
                                <argument>--application=${project.artifactId}</argument>
                                <argument>--main-class=com.example.hello.Main</argument>
                                <argument>--class-path=${project.build.directory}/${project.build.finalName}.jar${path.separator}${android.class.path}</argument>
                                <argument>--qt-bundles=${qt.android.bundles}</argument>
                                <argument>--android-version-name=${project.version}</argument>
                                <argument>--android-format=${android.format}</argument>
                                <argument>--dir=${project.build.directory}/android</argument>
                            </arguments>
                        </configuration>
                    </execution>
                </executions>
            </plugin>
        </plugins>
    </build>
</project>
```

`mvn package` creates `target/android/<artifactId>.apk`, `mvn package -Dandroid.format=aab` the app bundle with bundletool
from Google's Maven repository. Adapt `qt.host.libraries` to the Qt installation of the building computer
(e.g. `~/Qt/6.12.1/macos/lib` on macOS, `~/Qt/6.12.1/gcc_64/lib` on Linux), `qt.android.bundles` to your Qt bundles for Android
and the main class. Further options like `--android-res`, `--android-manifest` or the release keystore
(`--android-ks-pass=env:<variable>` keeps the password out of the POM) are added as further `<argument>`s.
For several Android platforms, add their `qtjambi-native-android-<platform>` dependencies and use `--platform=android`.

### Building the app with Gradle

With Gradle, the deployer gets its own configuration, so it is not part of the app's class path.
A `JavaExec` task runs the deployer after the app's jar has been built (`build.gradle.kts`):

```kotlin
plugins {
    java
}

group = "com.example"
version = "1.0"

val qtjambiVersion = "6.12.1"
// Android platform of the app
val androidPlatform = providers.gradleProperty("android.platform").getOrElse("android-arm64")
// apk, or aab for Google Play: gradle build -Pandroid.format=aab
val androidFormat = providers.gradleProperty("android.format").getOrElse("apk")
// Qt for Android as bundles, created by: deployer qt
val qtAndroidBundles = providers.gradleProperty("qt.android.bundles").getOrElse(file("qt-bundles").path)
// Qt libraries of the building computer for running the deployer
val qtHostLibraries = providers.gradleProperty("qt.host.libraries").getOrElse("C:/Qt/6.12.1/msvc2022_64/bin")
// QtJambi native components of the building computer for running the deployer
val qtjambiHost = System.getProperty("os.name").lowercase().let {
    when {
        it.startsWith("windows") -> "windows-x64"
        it.startsWith("mac") -> "macos"
        else -> "linux-x64"
    }
}

tasks.withType<JavaCompile>().configureEach {
    options.release = 11
}

repositories {
    mavenCentral()
    // app bundles need bundletool from Google's Maven repository
    if (androidFormat == "aab") google()
}

// the deployer running on the building computer: not part of the app
val deployer by configurations.creating

dependencies {
    // the app: QtJambi modules and their native components for Android
    implementation("io.qtjambi:qtjambi:$qtjambiVersion")
    runtimeOnly("io.qtjambi:qtjambi-native-$androidPlatform:$qtjambiVersion")
    deployer("io.qtjambi:qtjambi-deployer:$qtjambiVersion")
    deployer("io.qtjambi:qtjambi-native-$qtjambiHost:$qtjambiVersion")
    deployer("io.qtjambi:qtjambi-deployer-native-$qtjambiHost:$qtjambiVersion")
    if (androidFormat == "aab") deployer("com.android.tools.build:bundletool:1.18.3")
}

val androidApp by tasks.registering(JavaExec::class) {
    group = "build"
    description = "Creates the Android app with the QtJambi deployer."
    // class path of the app: its jar and runtime dependencies
    val appClassPath = files(tasks.jar, configurations.runtimeClasspath)
    val outputDir = layout.buildDirectory.dir("android")
    inputs.files(appClassPath)
    outputs.dir(outputDir)
    classpath = deployer
    mainClass = "io.qt.qtjambi.deployer.Main"
    jvmArgs("-Djava.library.path=$qtHostLibraries")
    // local copies keep the configuration cache free of script references
    val arguments = listOf(
        "app",
        "--platform=$androidPlatform",
        "--application=${project.name}",
        "--main-class=com.example.hello.Main",
        "--qt-bundles=$qtAndroidBundles",
        "--android-version-name=${project.version}",
        "--android-format=$androidFormat"
    )
    inputs.property("arguments", arguments)
    inputs.dir(qtAndroidBundles)
    // evaluated at execution time, when the app's jar exists
    argumentProviders.add(CommandLineArgumentProvider {
        arguments + listOf(
            "--class-path=${appClassPath.asPath}",
            "--dir=${outputDir.get().asFile}"
        )
    })
}

tasks.assemble {
    dependsOn(androidApp)
}
```

`gradle build` creates `build/android/<project name>.apk`, `gradle build -Pandroid.format=aab` the app bundle.
The properties can also be set in `gradle.properties`, e.g. `qt.host.libraries=/Users/me/Qt/6.12.1/macos/lib`.
Since the deployer's arguments and the Qt bundles are task inputs, `androidApp` is up to date as long as nothing changes;
the script also works with the configuration cache. Further deployer options are added to `arguments`.
