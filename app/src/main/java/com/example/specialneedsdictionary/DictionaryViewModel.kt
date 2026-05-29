package com.example.specialneedsdictionary

import android.app.Application
import android.speech.tts.TextToSpeech
import android.speech.tts.UtteranceProgressListener
import android.util.Log
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.LiveData
import androidx.lifecycle.MutableLiveData
import androidx.lifecycle.viewModelScope
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import java.util.Locale

class DictionaryViewModel(app: Application) : AndroidViewModel(app) {

    companion object {
        private const val TAG = "DictionaryViewModel"
    }

    private val repo = DictionaryRepository(app)

    // ── State ─────────────────────────────────────────────────────────────────
    private val _wordList    = MutableLiveData<List<WordEntry>>(emptyList())
    val wordList: LiveData<List<WordEntry>> = _wordList

    private val _selectedWord = MutableLiveData<WordEntry?>()
    val selectedWord: LiveData<WordEntry?> = _selectedWord

    private val _brailleCells = MutableLiveData<IntArray>()
    val brailleCells: LiveData<IntArray> = _brailleCells

    private val _brailleUnicode = MutableLiveData<String>()
    val brailleUnicode: LiveData<String> = _brailleUnicode

    private val _isSpeaking    = MutableLiveData(false)
    val isSpeaking: LiveData<Boolean> = _isSpeaking

    private val _isListening   = MutableLiveData(false)
    val isListening: LiveData<Boolean> = _isListening

    private val _isMotionActive = MutableLiveData(false)
    val isMotionActive: LiveData<Boolean> = _isMotionActive

    private val _gestureResult  = MutableLiveData<String>()
    val gestureResult: LiveData<String> = _gestureResult

    private val _statusMessage  = MutableLiveData<String>()
    val statusMessage: LiveData<String> = _statusMessage

    private val _initialized   = MutableLiveData(false)
    val initialized: LiveData<Boolean> = _initialized

    private val _activeCategory = MutableLiveData("all")
    val activeCategory: LiveData<String> = _activeCategory

    // ── TTS ───────────────────────────────────────────────────────────────────
    private var tts: TextToSpeech? = null
    private var ttsReady = false

    init {
        initEngine()
        initTTS()
    }

    // ─── Init ─────────────────────────────────────────────────────────────────
    private fun initEngine() {
        viewModelScope.launch {
            val ok = repo.initialize()
            _initialized.postValue(ok)
            if (ok) {
                loadAllWords()
                _statusMessage.postValue("${repo.getWordCount()} words ready · ${repo.getEngineVersion()}")
            } else {
                _statusMessage.postValue("Failed to load dictionary")
            }
        }
    }

    private fun initTTS() {
        tts = TextToSpeech(getApplication()) { status ->
            if (status == TextToSpeech.SUCCESS) {
                tts?.language = Locale.US
                tts?.setSpeechRate(0.85f)
                tts?.setPitch(1.0f)
                ttsReady = true
                tts?.setOnUtteranceProgressListener(object : UtteranceProgressListener() {
                    override fun onStart(utteranceId: String?) {
                        _isSpeaking.postValue(true)
                    }
                    override fun onDone(utteranceId: String?) {
                        _isSpeaking.postValue(false)
                    }
                    override fun onError(utteranceId: String?) {
                        _isSpeaking.postValue(false)
                    }
                })
                Log.i(TAG, "TTS initialized")
            }
        }
    }

    // ─── Word list ────────────────────────────────────────────────────────────
    private var searchJob: Job? = null

    fun search(query: String) {
        searchJob?.cancel()
        searchJob = viewModelScope.launch {
            delay(200) // debounce
            val results = if (query.isBlank()) {
                loadForCategory(_activeCategory.value ?: "all")
            } else {
                repo.searchWords(query)
            }
            _wordList.postValue(results)
        }
    }

    private suspend fun loadForCategory(cat: String): List<WordEntry> =
        if (cat == "all") repo.filterByCategory("") // returns all via empty
        else repo.filterByCategory(cat)

    private fun loadAllWords() {
        viewModelScope.launch {
            val words = repo.searchWords("") // empty returns all
            _wordList.postValue(words)
        }
    }

    fun filterByCategory(category: String) {
        _activeCategory.value = category
        viewModelScope.launch {
            val results = if (category == "all") {
                repo.searchWords("")
            } else {
                repo.filterByCategory(category)
            }
            _wordList.postValue(results)
        }
    }

    // ─── Word detail ──────────────────────────────────────────────────────────
    fun selectWord(entry: WordEntry) {
        _selectedWord.value = entry
        loadBraille(entry.word)
    }

    fun selectWordByName(word: String) {
        viewModelScope.launch {
            val entry = repo.findWord(word) ?: return@launch
            _selectedWord.postValue(entry)
            loadBraille(entry.word)
        }
    }

    private fun loadBraille(word: String) {
        viewModelScope.launch {
            val cells   = repo.getBrailleCells(word)
            val unicode = repo.toBrailleUnicode(word)
            _brailleCells.postValue(cells)
            _brailleUnicode.postValue(unicode)
        }
    }

    // ─── TTS ──────────────────────────────────────────────────────────────────
    fun speakDefinition() {
        val entry = _selectedWord.value ?: return
        viewModelScope.launch {
            val text = repo.buildTTSText(entry.word, entry.definition)
            speak(text)
        }
    }

    fun speakWord() {
        val entry = _selectedWord.value ?: return
        viewModelScope.launch {
            val text = repo.buildSpellingText(entry.word)
            speak(text, rate = 0.6f)
        }
    }

    fun speakExample() {
        val entry = _selectedWord.value ?: return
        speak(entry.example)
    }

    fun stopSpeaking() {
        tts?.stop()
        _isSpeaking.value = false
    }

    private fun speak(text: String, rate: Float = 0.85f, pitch: Float = 1.0f) {
        if (!ttsReady) {
            _statusMessage.postValue("TTS not ready yet")
            return
        }
        tts?.setSpeechRate(rate)
        tts?.setPitch(pitch)
        tts?.speak(text, TextToSpeech.QUEUE_FLUSH, null, "SW_UTT_${System.currentTimeMillis()}")
    }

    // ─── Gesture / Motion ─────────────────────────────────────────────────────
    fun processGestureLandmarks(landmarks: FloatArray, confidence: Float) {
        viewModelScope.launch {
            val letter = repo.classifyGesture(landmarks, confidence)
            _gestureResult.postValue(letter)
            if (letter != "?" && letter.length == 1) {
                // Try to find a word starting with this letter
                val words = repo.searchPrefix(letter, 5)
                if (words.isNotEmpty()) {
                    _statusMessage.postValue("Gesture: $letter → showing words")
                    _wordList.postValue(words)
                }
            }
        }
    }

    fun setMotionActive(active: Boolean) {
        _isMotionActive.value = active
        if (active) _statusMessage.postValue("Motion capture active — show your hand")
        else _statusMessage.postValue("Motion capture stopped")
    }

    // ─── Cleanup ──────────────────────────────────────────────────────────────
    override fun onCleared() {
        super.onCleared()
        tts?.shutdown()
    }
}