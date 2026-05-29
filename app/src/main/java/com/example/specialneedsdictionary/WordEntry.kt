package com.example.specialneedsdictionary

import android.annotation.SuppressLint
import android.os.Parcelable
import kotlinx.parcelize.Parcelize



@Parcelize
data class WordEntry(
    val id: Int = 0,
    val word: String = "",
    val phonetic: String = "",
    val pos: String = "",
    val category: String = "",
    val definition: String = "",
    val example: String = "",
    val aslDesc: String = "",
    val aslVideo: String = "",
    val aslHandshape: String = "",
    val motionDesc: String = "",
    val brailleG1: String = "",
    val ttsText: String = "",
    val synonyms: List<String> = emptyList()
) : Parcelable {

    companion object {
        fun fromMap(map: Map<String, Any>?): WordEntry? {
            if (map == null) return null
            return WordEntry(
                id          = (map["id"] as? Int) ?: 0,
                word        = map["word"]       as? String ?: "",
                phonetic    = map["phonetic"]   as? String ?: "",
                pos         = map["pos"]        as? String ?: "",
                category    = map["category"]   as? String ?: "",
                definition  = map["definition"] as? String ?: "",
                example     = map["example"]    as? String ?: "",
                aslDesc     = map["asl_desc"]   as? String ?: "",
                aslVideo    = map["asl_video"]  as? String ?: "",
                aslHandshape = map["asl_handshape"] as? String ?: "",
                motionDesc  = map["motion"]     as? String ?: "",
                brailleG1   = map["braille_g1"] as? String ?: "",
                ttsText     = map["tts_text"]   as? String ?: "",
                synonyms    = (map["synonyms"] as? String)
                    ?.split(",")
                    ?.filter { it.isNotBlank() }
                    ?: emptyList()
            )
        }
    }
}