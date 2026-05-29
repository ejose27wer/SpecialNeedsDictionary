package com.example.specialneedsdictionary

import android.content.Context
import android.util.Log
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

class DictionaryRepository(private val context: Context) {

    companion object {
        private const val TAG = "DictionaryRepository"
        private const val DICTIONARY_ASSET = "dictionary.json"
    }

    private val wordsList = mutableListOf<WordEntry>()

    private var initialized = false

    // ── Initialize native engine ───────────────────────────────────────────────
    suspend fun initialize(): Boolean = withContext(Dispatchers.IO) {
        if (initialized) return@withContext true
        try {
            val json = context.assets.open(DICTIONARY_ASSET)
                .bufferedReader()
                .use { it.readText() }
            val ok = NativeEngine.initialize(json)
            initialized = ok
            Log.i(TAG, "Native engine initialized: $ok, words: ${NativeEngine.getWordCount()}")
            ok
        } catch (e: Exception) {
            Log.e(TAG, "Failed to initialize", e)
            false
        }
    }

    // ── Search ─────────────────────────────────────────────────────────────────
    suspend fun searchWords(query: String): List<WordEntry> = withContext(Dispatchers.IO) {
        if (!initialized) return@withContext emptyList()
        NativeEngine.searchWords(query.trim(), 30)
            .mapNotNull { WordEntry.fromMap(it) }
    }

    fun searchPrefix(prefix: String, limit: Int = 5): List<WordEntry> {
        return wordsList
            .filter { it.word.startsWith(prefix, ignoreCase = true)}
            .take(limit)
    }

    suspend fun searchPrefix(prefix: String): List<WordEntry> = withContext(Dispatchers.IO) {
        if (!initialized) return@withContext emptyList()
        NativeEngine.searchPrefix(prefix.trim(), 20)
            .mapNotNull { WordEntry.fromMap(it) }
    }

    suspend fun fuzzySearch(query: String): List<WordEntry> = withContext(Dispatchers.IO) {
        if (!initialized) return@withContext emptyList()
        NativeEngine.fuzzySearch(query.trim(), 10)
            .mapNotNull { WordEntry.fromMap(it) }
    }

    suspend fun findWord(word: String): WordEntry? = withContext(Dispatchers.IO) {
        if (!initialized) return@withContext null
        WordEntry.fromMap(NativeEngine.findWord(word))
    }

    suspend fun filterByCategory(category: String): List<WordEntry> = withContext(Dispatchers.IO) {
        if (!initialized) return@withContext emptyList()
        NativeEngine.filterByCategory(category)
            .mapNotNull { WordEntry.fromMap(it) }
    }

    // ── Braille ────────────────────────────────────────────────────────────────
    suspend fun toBrailleUnicode(text: String, grade2: Boolean = false): String =
        withContext(Dispatchers.IO) {
            NativeEngine.toBrailleUnicode(text, grade2)
        }

    suspend fun getBrailleCells(text: String): IntArray =
        withContext(Dispatchers.IO) {
            NativeEngine.toBrailleCells(text)
        }

    fun cellToDotString(cell: Int): String =
        NativeEngine.brailleCellToDots(cell)

    // ── ASL ────────────────────────────────────────────────────────────────────
    suspend fun getASLDescription(word: String): String =
        withContext(Dispatchers.IO) { NativeEngine.getASLDescription(word) }

    suspend fun getASLVideoPath(word: String): String =
        withContext(Dispatchers.IO) { NativeEngine.getASLVideoPath(word) }

    // ── Motion ─────────────────────────────────────────────────────────────────
    suspend fun classifyGesture(landmarks: FloatArray, confidence: Float): String =
        withContext(Dispatchers.IO) {
            NativeEngine.classifyHandGesture(landmarks, confidence)
        }

    // ── TTS text ──────────────────────────────────────────────────────────────
    suspend fun buildTTSText(word: String, definition: String): String =
        withContext(Dispatchers.IO) {
            NativeEngine.buildTTSText(word, definition)
        }

    suspend fun buildSpellingText(word: String): String =
        withContext(Dispatchers.IO) {
            NativeEngine.buildSpellingText(word)
        }

    fun getWordCount() = NativeEngine.getWordCount()
    fun getEngineVersion() = NativeEngine.getLibraryVersion()
}

