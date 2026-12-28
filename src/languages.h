/* The languages that are built into the plugin. Each one is its file in crumple-lang, put in here as it is when the plugin is
 * built, so a change to a file only needs a new build. A new language needs its file there, and its two places here. */
#pragma once

/* #embed is new in C23; clang 19 and newer (Zig 0.14) know it in C11 too */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
static const uint8_t LANG_DE[] = {
#embed "../crumple-lang/de.txt"
};
static const uint8_t LANG_ES[] = {
#embed "../crumple-lang/es.txt"
};
static const uint8_t LANG_FR[] = {
#embed "../crumple-lang/fr.txt"
};
static const uint8_t LANG_IT[] = {
#embed "../crumple-lang/it.txt"
};
static const uint8_t LANG_JA[] = {
#embed "../crumple-lang/ja.txt"
};
static const uint8_t LANG_KO[] = {
#embed "../crumple-lang/ko.txt"
};
static const uint8_t LANG_PL[] = {
#embed "../crumple-lang/pl.txt"
};
static const uint8_t LANG_PT_BR[] = {
#embed "../crumple-lang/pt-BR.txt"
};
static const uint8_t LANG_RU[] = {
#embed "../crumple-lang/ru.txt"
};
static const uint8_t LANG_TR[] = {
#embed "../crumple-lang/tr.txt"
};
static const uint8_t LANG_ZH_CN[] = {
#embed "../crumple-lang/zh-CN.txt"
};
static const uint8_t LANG_ZH_TW[] = {
#embed "../crumple-lang/zh-TW.txt"
};
#pragma clang diagnostic pop

#define LANGUAGE(code, file) {code, file, sizeof file}
static const struct { const char* code; const uint8_t* file; size_t size; } LANGUAGES[] = {
    LANGUAGE("de", LANG_DE), LANGUAGE("es", LANG_ES), LANGUAGE("fr", LANG_FR), LANGUAGE("it", LANG_IT), LANGUAGE("ja", LANG_JA),
    LANGUAGE("ko", LANG_KO), LANGUAGE("pl", LANG_PL), LANGUAGE("pt-BR", LANG_PT_BR), LANGUAGE("ru", LANG_RU),
    LANGUAGE("tr", LANG_TR), LANGUAGE("zh-CN", LANG_ZH_CN), LANGUAGE("zh-TW", LANG_ZH_TW),
};
#undef LANGUAGE
