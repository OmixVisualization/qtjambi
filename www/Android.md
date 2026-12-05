# How to Create Android Apps

You can use QtJambi to develop Qt-based applications for Android. There are two ways to build the app:

* Build your jars as usual (e.g. with Maven or Gradle) and let the *QtJambi deployer* create the app (APK, or AAB for Google Play).
  It writes the manifest and resources described below, packs the needed Qt libraries and signs the app.
  Your own manifest entries and resources (icons, translated strings) can be added by `--android-manifest` and `--android-res`.
  See [Deploying on Android](How-to-deploy-QtJambi-applications.md#deploying-on-android).
* Use *Android Studio* as IDE, as described in the following.

Start your software project with "No Activity" template. Specify your intended application name and package name. 
You can develop your application in Java or Kotlin. As minimum SDK version choose API 28 or higher
(Qt for Android 6.8 and later is built for API 28).

The new project consists of several directories, most important `manifests`, `java`, and `res`.

## Manifest

The next step is to adapt the `AndroidManifest.xml` specification to be found in `manifests`.
Add the following activity to the `<application>` tag:

```xml
	<activity
		android:name="org.qtproject.qt.android.bindings.QtActivity"
		android:exported="true">
		<intent-filter>
			<action android:name="android.intent.action.MAIN" />
			<category android:name="android.intent.category.LAUNCHER" />
		</intent-filter>
		<meta-data
			android:name="android.app.lib_name"
			android:value="QtJambi" />
	</activity>
```

## Resource Entries

Next step is to add several resources to the project that are needed by Qt library.
Therefore, go to directory `res/values` and open the file `strings.xml`.
Add the following entries to the `<resources>` tag:

```xml
    <array name="qt_libs">
        <item>armeabi-v7a;c++_shared</item>
        <item>arm64-v8a;c++_shared</item>
        <item>x86_64;c++_shared</item>
        <item>x86;c++_shared</item>
    </array>
    <array name="bundled_libs"></array>
    <array name="load_local_libs"></array>
    <string name="static_init_classes"></string>
    <string name="use_local_qt_libs">1</string>
    <string name="bundle_local_qt_libs">1</string>
```

## Dependencies

A critical resource for QtJambi is available Qt library. Download *Qt installer* and install Qt binaries for Android.
Android projects need Qt to be available as jar bundles.
Therefore, follow the instructions [here](How-to-bundle-Qt-libraries.md) to create Qt bundles.
Copy the required bundles to the app folder of your software project, e.g. for ABI arm64-v8a:

- `qt-lib-core-native-android-arm64-6.12.1.jar`
- `qt-lib-core-native-android-common-6.12.1.jar`
- `qt-lib-gui-native-android-arm64-6.12.1.jar`
- `qt-lib-widgets-native-android-arm64-6.12.1.jar`

Several libraries have a `native-android-common` component.

The next step is to add all required QtJambi libraries to the project.
Therefore, open the file `app/build.gradle`. 
Add the following lines to the `dependencies` section (for ABI arm64-v8a):

```gradle
    implementation 'io.qtjambi:qtjambi:6.12.1'
    implementation 'io.qtjambi:qtjambi-native-android-arm64:6.12.1'
    implementation files('qt-lib-core-native-android-arm64-6.12.1.jar',
                         'qt-lib-core-native-android-common-6.12.1.jar',
                         'qt-lib-gui-native-android-arm64-6.12.1.jar',
                         'qt-lib-widgets-native-android-arm64-6.12.1.jar')
```

Exchange `android-arm64` by `android-arm` (armeabi-v7a), `android-x86` (x86) or `android-x64` (x86_64).

In case you add further qtjambi modules you might need to add the following code to the `android` section:

```gradle
    packagingOptions{
        exclude 'META-INF/INDEX.LIST'
    }
```

## Implementation

Now, your Android project's configuration is finished. The next step is to develop the application.
QtJambi expects a start-up class in the application's top level package called `Main`. 
I.e. if your application package is `com.myapp` then create the Java class `com.myapp.Main` containing a static main method
(another class can be given by the meta-data `qtjambi.main` of the `<application>` or `<activity>` tag in the manifest):

```java
package com.myapp;

import io.qt.widgets.*;

public class Main{
    public static void main(String[] args) {
        QApplication.initialize(args);
        QMessageBox.information(null, "QtJambi", "Hello World!");
        QApplication.shutdown();
    }
}
```

Alternatively, if you decide to use *Kotlin*, create a Kotlin file called `main` in your application package:

```kotlin
package com.myapp

import io.qt.widgets.*

fun main(args : Array<String>){
    QApplication.initialize(args)
    QMessageBox.information(null, "QtTest", "Hello World!")
    QApplication.shutdown()
}
```

[Read more](Characteristics-of-QtJambi.md) about how to develop with QtJambi.
