#include <jni.h>
#include <string>
#include <memory>
#include <android/log.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>

#include "dictionary/DictionaryEngine.h"
#include "braille/BrailleTranslator.h"
#include "motion/MotionProcessor.h"
#include "audio/AudioProcessor.h"
#include "asl/ASLMapper.h"

#define LOG_TAG "JNI_Bridge"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

using namespace specialneedsdictionary;

// ─── Global instances (owned by native layer) ─────────────────────────────────
static std::unique_ptr<DictionaryEngine>  gDictEngine;
static std::unique_ptr<BrailleTranslator> gBraille;
static std::unique_ptr<MotionProcessor>   gMotion;
static std::unique_ptr<AudioProcessor>    gAudio;
static std::unique_ptr<ASLMapper>         gASL;

// ─── Helper: Java string ↔ std::string ────────────────────────────────────────
static std::string jstr(JNIEnv* env, jstring js) {
    if (!js) return {};
    const char* cs = env->GetStringUTFChars(js, nullptr);
    std::string s(cs);
    env->ReleaseStringUTFChars(js, cs);
    return s;
}
static jstring toJstr(JNIEnv* env, const std::string& s) {
    return env->NewStringUTF(s.c_str());
}

// ─── Convert WordEntry → Java HashMap ─────────────────────────────────────────
static jobject wordEntryToMap(JNIEnv* env, const WordEntry& e) {
    jclass    hashMapClass = env->FindClass("java/util/HashMap");
    jmethodID init         = env->GetMethodID(hashMapClass, "<init>", "()V");
    jmethodID put          = env->GetMethodID(hashMapClass, "put",
                                              "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;");
    jobject map = env->NewObject(hashMapClass, init);

    auto putStr = [&](const char* key, const std::string& val) {
        env->CallObjectMethod(map, put,
                              env->NewStringUTF(key),
                              env->NewStringUTF(val.c_str()));
    };
    auto putInt = [&](const char* key, int val) {
        jclass    intClass = env->FindClass("java/lang/Integer");
        jmethodID intInit  = env->GetStaticMethodID(intClass, "valueOf",
                                                    "(I)Ljava/lang/Integer;");
        env->CallObjectMethod(map, put,
                              env->NewStringUTF(key),
                              env->CallStaticObjectMethod(intClass, intInit, val));
    };

    putInt("id",          e.id);
    putStr("word",        e.word);
    putStr("phonetic",    e.phonetic);
    putStr("pos",         e.partOfSpeech);
    putStr("category",    e.category);
    putStr("definition",  e.definition);
    putStr("example",     e.exampleSentence);
    putStr("asl_desc",    e.aslDescription);
    putStr("asl_video",   e.aslVideoPath);
    putStr("asl_handshape", e.aslHandshape);
    putStr("motion",      e.motionDescription);
    putStr("braille_g1",  e.brailleGrade1);
    putStr("tts_text",    e.ttsText);

    // Synonyms as comma-separated string
    std::string syns;
    for (size_t i = 0; i < e.synonyms.size(); ++i) {
        if (i) syns += ",";
        syns += e.synonyms[i];
    }
    putStr("synonyms", syns);

    return map;
}

// ═════════════════════════════════════════════════════════════════════════════
// JNI exports — package: com.specialwords
// ═════════════════════════════════════════════════════════════════════════════
extern "C" {

// ─── Initialize ───────────────────────────────────────────────────────────────
JNIEXPORT jboolean JNICALL
Java_com_specialneedsdictionary_NativeEngine_initialize(
        JNIEnv* env, jobject /*thiz*/,
        jstring jsonData) {
    gDictEngine = std::make_unique<DictionaryEngine>();
    gBraille    = std::make_unique<BrailleTranslator>();
    gMotion     = std::make_unique<MotionProcessor>();
    gAudio      = std::make_unique<AudioProcessor>();
    gASL        = std::make_unique<ASLMapper>();

    std::string json = jstr(env, jsonData);
    bool ok = gDictEngine->initialize(json);
    LOGI("Engine initialized: %s, words: %d", ok ? "OK" : "FAIL", gDictEngine->wordCount());
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jint JNICALL
Java_com_specialneedsdictionary_NativeEngine_getWordCount(
        JNIEnv* /*env*/, jobject /*thiz*/) {
    return gDictEngine ? gDictEngine->wordCount() : 0;
}

// ─── Search ───────────────────────────────────────────────────────────────────
JNIEXPORT jobjectArray JNICALL
Java_com_specialneedsdictionary_NativeEngine_searchWords(
        JNIEnv* env, jobject /*thiz*/,
        jstring query, jint maxResults) {
    if (!gDictEngine) return nullptr;
    auto results = gDictEngine->searchFullText(jstr(env, query),
                                               static_cast<int>(maxResults));
    jclass mapClass = env->FindClass("java/util/HashMap");
    jobjectArray arr = env->NewObjectArray(
            static_cast<jsize>(results.size()), mapClass, nullptr);
    for (size_t i = 0; i < results.size(); ++i) {
        env->SetObjectArrayElement(arr, static_cast<jsize>(i),
                                   wordEntryToMap(env, results[i]));
    }
    return arr;
}

JNIEXPORT jobjectArray JNICALL
Java_com_specialneedsdictionary_NativeEngine_searchPrefix(
        JNIEnv* env, jobject /*thiz*/,
        jstring prefix, jint maxResults) {
    if (!gDictEngine) return nullptr;
    auto results = gDictEngine->searchByPrefix(jstr(env, prefix),
                                               static_cast<int>(maxResults));
    jclass mapClass = env->FindClass("java/util/HashMap");
    jobjectArray arr = env->NewObjectArray(
            static_cast<jsize>(results.size()), mapClass, nullptr);
    for (size_t i = 0; i < results.size(); ++i)
        env->SetObjectArrayElement(arr, i, wordEntryToMap(env, results[i]));
    return arr;
}

JNIEXPORT jobjectArray JNICALL
Java_com_specialneedsdictionary_NativeEngine_fuzzySearch(
        JNIEnv* env, jobject /*thiz*/,
        jstring query, jint maxResults) {
    if (!gDictEngine) return nullptr;
    auto results = gDictEngine->fuzzySearch(jstr(env, query),
                                            static_cast<int>(maxResults));
    jclass mapClass = env->FindClass("java/util/HashMap");
    jobjectArray arr = env->NewObjectArray(
            static_cast<jsize>(results.size()), mapClass, nullptr);
    for (size_t i = 0; i < results.size(); ++i)
        env->SetObjectArrayElement(arr, i, wordEntryToMap(env, results[i]));
    return arr;
}

JNIEXPORT jobject JNICALL
Java_com_specialneedsdictionary_NativeEngine_findWord(
        JNIEnv* env, jobject /*thiz*/,
        jstring word) {
    if (!gDictEngine) return nullptr;
    const WordEntry* e = gDictEngine->findExact(jstr(env, word));
    return e ? wordEntryToMap(env, *e) : nullptr;
}

JNIEXPORT jobjectArray JNICALL
Java_com_specialneedsdictionary_NativeEngine_filterByCategory(
        JNIEnv* env, jobject /*thiz*/,
        jstring category) {
    if (!gDictEngine) return nullptr;
    auto results = gDictEngine->filterByCategory(jstr(env, category));
    jclass mapClass = env->FindClass("java/util/HashMap");
    jobjectArray arr = env->NewObjectArray(
            static_cast<jsize>(results.size()), mapClass, nullptr);
    for (size_t i = 0; i < results.size(); ++i)
        env->SetObjectArrayElement(arr, i, wordEntryToMap(env, results[i]));
    return arr;
}

// ─── Braille ──────────────────────────────────────────────────────────────────
JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_toBrailleUnicode(
        JNIEnv* env, jobject /*thiz*/,
        jstring text, jboolean grade2) {
    if (!gBraille) return toJstr(env, "");
    std::string result = gBraille->toUnicodeBraille(
            jstr(env, text), grade2 == JNI_TRUE);
    return toJstr(env, result);
}

JNIEXPORT jintArray JNICALL
Java_com_specialneedsdictionary_NativeEngine_toBrailleCells(
        JNIEnv* env, jobject /*thiz*/,
        jstring text) {
    if (!gBraille) return nullptr;
    auto cells = gBraille->toGrade1(jstr(env, text));
    jintArray arr = env->NewIntArray(static_cast<jsize>(cells.size()));
    std::vector<jint> jcells(cells.begin(), cells.end());
    env->SetIntArrayRegion(arr, 0, static_cast<jsize>(cells.size()), jcells.data());
    return arr;
}

JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_brailleCellToDots(
        JNIEnv* env, jobject /*thiz*/,
        jint cell) {
    std::string dots = BrailleTranslator::cellToDotString(
            static_cast<uint8_t>(cell));
    return toJstr(env, dots);
}

// ─── Motion / ASL ─────────────────────────────────────────────────────────────
JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_classifyHandGesture(
        JNIEnv* env, jobject /*thiz*/,
        jfloatArray landmarks, jfloat confidence) {
    if (!gMotion) return toJstr(env, "?");

    jsize len = env->GetArrayLength(landmarks);
    std::vector<float> raw(len);
    env->GetFloatArrayRegion(landmarks, 0, len, raw.data());

    HandResult result = gMotion->process(raw, confidence);
    HandLandmarkAnalyzer analyzer;
    std::string letter = analyzer.classify(result);
    return toJstr(env, letter);
}

JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_getASLDescription(
        JNIEnv* env, jobject /*thiz*/,
        jstring word) {
    if (!gASL) return toJstr(env, "");
    return toJstr(env, gASL->getSignDescription(jstr(env, word)));
}

JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_getASLVideoPath(
        JNIEnv* env, jobject /*thiz*/,
        jstring word) {
    if (!gASL) return toJstr(env, "");
    return toJstr(env, gASL->getVideoAssetPath(jstr(env, word)));
}

// ─── TTS helpers ──────────────────────────────────────────────────────────────
JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_buildTTSText(
        JNIEnv* env, jobject /*thiz*/,
        jstring word, jstring definition) {
    if (!gAudio) return definition;
    auto params = gAudio->prepareDefinition(
            jstr(env, word), jstr(env, definition));
    return toJstr(env, params.text);
}

JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_buildSpellingText(
        JNIEnv* env, jobject /*thiz*/,
        jstring word) {
    if (!gAudio) return word;
    auto params = gAudio->prepareSpelling(jstr(env, word));
    return toJstr(env, params.text);
}

JNIEXPORT jstring JNICALL
Java_com_specialneedsdictionary_NativeEngine_getLibraryVersion(
        JNIEnv* env, jobject /*thiz*/) {
    return toJstr(env, "SpecialWords NDK v1.0.0 — C++17");
}

} // extern "C"