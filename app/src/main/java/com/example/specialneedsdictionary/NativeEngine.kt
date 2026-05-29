package com.example.specialneedsdictionary

/**
 * Kotlin wrapper around the C++ NDK engine.
 * All calls are synchronous — invoke from a background coroutine.
 */
object NativeEngine {

    init {
        System.loadLibrary("specialwords")
    }

    // ── Lifecycle ──────────────────────────────────────────────────────────────
    external fun initialize(jsonData: String): Boolean
    external fun getWordCount(): Int
    external fun getLibraryVersion(): String

    // ── Search ─────────────────────────────────────────────────────────────────
    external fun searchWords(query: String, maxResults: Int = 30): Array<Map<String, Any>>
    external fun searchPrefix(prefix: String, maxResults: Int = 20): Array<Map<String, Any>>
    external fun fuzzySearch(query: String, maxResults: Int = 10): Array<Map<String, Any>>
    external fun findWord(word: String): Map<String, Any>?
    external fun filterByCategory(category: String): Array<Map<String, Any>>

    // ── Braille ────────────────────────────────────────────────────────────────
    external fun toBrailleUnicode(text: String, grade2: Boolean = false): String
    external fun toBrailleCells(text: String): IntArray
    external fun brailleCellToDots(cell: Int): String

    // ── Motion / ASL ───────────────────────────────────────────────────────────
    external fun classifyHandGesture(landmarks: FloatArray, confidence: Float): String
    external fun getASLDescription(word: String): String
    external fun getASLVideoPath(word: String): String

    // ── TTS helpers ────────────────────────────────────────────────────────────
    external fun buildTTSText(word: String, definition: String): String
    external fun buildSpellingText(word: String): String
}