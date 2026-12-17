// SPDX-License-Identifier: Apache-2.0
#include <jni.h>
#include "swipe.h"

extern "C" JNIEXPORT jint JNICALL
Java_org_example_swipelab_Ranker_prepare(JNIEnv*, jobject) {
    return kb_prepare();
}

// Kotlin passes interleaved pairs and an ephemeral, bounded preceding context.
// NewStringUTF is valid here because the ranker's output is ASCII.
extern "C" JNIEXPORT jstring JNICALL
Java_org_example_swipelab_Ranker_candidates(JNIEnv* env, jobject, jfloatArray path,
                                           jstring context, jstring blocked) {
    if (!path || !context || !blocked) return nullptr;
    const jsize size = env->GetArrayLength(path);
    if (size < 4 || size % 2 || size > 2048 || env->GetStringLength(context) > 128) {
        return nullptr;
    }
    jfloat points[2048];
    env->GetFloatArrayRegion(path, 0, size, points);
    if (env->ExceptionCheck()) return nullptr;

    const char* prefix = env->GetStringUTFChars(context, nullptr);
    if (!prefix) return nullptr;
    const char* veto = env->GetStringUTFChars(blocked, nullptr);
    if (!veto) {
        env->ReleaseStringUTFChars(context, prefix);
        return nullptr;
    }
    char out[256] = {};
    const int count = kb_rank_filtered(points, size / 2, prefix, veto, out, sizeof(out));
    env->ReleaseStringUTFChars(blocked, veto);
    env->ReleaseStringUTFChars(context, prefix);
    out[sizeof(out) - 1] = '\0';
    return count > 0 ? env->NewStringUTF(out) : nullptr;
}
