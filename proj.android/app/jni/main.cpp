#include "AppDelegate.h"
#include "platform/android/jni/JniHelper.h"
#include <jni.h>

using namespace ax;

void ax_android_app_init(JNIEnv* env) {
    auto pAppDelegate = new AppDelegate();
}
