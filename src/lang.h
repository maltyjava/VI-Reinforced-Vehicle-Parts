/* The mod's texts in the player's language.
 *
 * English is in crumple.c (TEXTS and MESSAGES). The other languages are the text files of crumple-lang, built into the plugin
 * (languages.h). A player can change them without a new build: a file in a folder crumple-lang beside this plugin, named by the
 * language's code (tr.txt, or pt-BR.txt for one country), replaces the built-in texts it has, and can also be a new language. A file
 * is UTF-8 with a line "name = text" for each text; lines that start with # are notes. Which language it is:
 *
 *   crumple-lang\language.txt    if it is there: the code in it, as tr. en is English
 *   the language of Windows      else: first with its country (es-MX), then without (es)
 *
 * What a player's file doesn't have, or has wrong, stays as built in, and what isn't built in stays English. So a file can never
 * leave a name in the shop blank. */
#pragma once
#include "languages.h"

/* VISE takes texts up to 255 bytes and the game's hint box too, and a message still gets the name of the log in it */
enum { LANG_TEXT = 240, LANG_FILE = 32 * 1024, LANG_PATH = 1024, LANG_CODE = 16 };

static const char* g_texts[TEXT_COUNT];                      /* what is shown for TEXTS and MESSAGES */
static const char* g_messages[MESSAGE_COUNT];

static char* trim(char* s) {
    while (*s == ' ' || *s == '\t' || *s == '\r') s++;
    char* end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) *--end = 0;
    return s;
}
static int goodText(const char* s) {
    const size_t n = strlen(s);
    if (!n || n > LANG_TEXT) return 0;
    for (size_t i = 0; i < n; i++) if ((uint8_t)s[i] < 0x20 || s[i] == 0x7F) return 0;
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0) > 0;
}
static const char** placeOf(const char* name) {
    for (int i = 0; i < TEXT_COUNT; i++) if (!strcmp(TEXTS[i].label, name)) return &g_texts[i];
    for (int i = 0; i < MESSAGE_COUNT; i++) if (!strcmp(MESSAGES[i].label, name)) return &g_messages[i];
    return NULL;
}
/* takes the texts out of a file that was read; they stay in it. BAD: lines that can't be used. Returns how many can */
static int takeTexts(char* file, int* bad) {
    int good = 0;
    *bad = 0;
    if (!strncmp(file, "\xEF\xBB\xBF", 3)) file += 3;        /* Notepad may put this at the start */
    for (char *line = file, *next; line; line = next) {
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        line = trim(line);
        if (!*line || *line == '#') continue;
        char* text = strchr(line, '=');
        if (!text) { ++*bad; continue; }
        *text++ = 0;
        const char** place = placeOf(trim(line));
        text = trim(text);
        if (place && !*text) continue;                       /* not translated yet */
        if (place && goodText(text)) { *place = text; good++; } else ++*bad;
    }
    return good;
}
static void useEnglish(void) {
    for (int i = 0; i < TEXT_COUNT; i++) g_texts[i] = TEXTS[i].text;
    for (int i = 0; i < MESSAGE_COUNT; i++) g_messages[i] = MESSAGES[i].text;
}
/* Is there a letter in the texts that is not a Latin one? (After U+024F, but not a sign like a dash, U+2000 to U+20FF.) The game has
 * one font file for the western languages and others beside it, and nobody has seen yet if it uses those when it is in English itself. */
static int otherLetters(void) {
    for (int i = 0; i < TEXT_COUNT; i++)
        for (const uint8_t* p = (const uint8_t*)g_texts[i]; *p; p++)
            if ((*p == 0xC9 && p[1] >= 0x90) || (*p == 0xE2 && p[1] > 0x83) || (*p > 0xC9 && *p != 0xE2)) return 1;
    return 0;
}

/* a whole text file; 0 when it isn't there, -1 when it is too big or isn't text */
static int readFile(const wchar_t* path, char* out, DWORD room) {
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    LARGE_INTEGER size; DWORD got = 0;
    if (file == INVALID_HANDLE_VALUE) return 0;
    const int ok = GetFileSizeEx(file, &size) && size.QuadPart < room && ReadFile(file, out, (DWORD)size.QuadPart, &got, NULL) && got == size.QuadPart;
    CloseHandle(file);
    out[ok ? got : 0] = 0;
    return ok && strlen(out) == got ? 1 : -1;                /* UTF-16 has zeros in it */
}
/* the folder crumple-lang, with a \ at its end. ViceHook runs a copy of this plugin from another folder, but answers with the real one */
static int langFolder(wchar_t* out) {
    static const wchar_t NAME[] = L"crumple-lang\\";
    DWORD n = GetModuleFileNameW(g_module, out, LANG_PATH);
    if (!n || n >= LANG_PATH) return 0;
    while (n && out[n - 1] != L'\\' && out[n - 1] != L'/') n--;
    if (!n || n + sizeof NAME / sizeof *NAME + LANG_CODE + 4 > LANG_PATH) return 0;   /* room for the code and .txt */
    memcpy(out + n, NAME, sizeof NAME);
    return 1;
}
static int readLanguage(const wchar_t* folder, const char* code, char* out, DWORD room) {
    wchar_t path[LANG_PATH];
    wcscpy(path, folder);
    wchar_t* end = path + wcslen(path);
    while (*code) *end++ = (wchar_t)*code++;
    wcscpy(end, L".txt");
    return readFile(path, out, room);
}
static int copyBuiltIn(const char* code, char* out) {
    for (size_t i = 0; i < sizeof LANGUAGES / sizeof *LANGUAGES; i++)
        if (!_stricmp(LANGUAGES[i].code, code) && LANGUAGES[i].size < LANG_FILE) {
            memcpy(out, LANGUAGES[i].file, LANGUAGES[i].size);
            out[LANGUAGES[i].size] = 0;
            return 1;
        }
    return 0;
}
/* the file for CODE, or else for CODE without its country (which it cuts off): from FOLDER, or a built-in one if that is NULL */
static int findLanguage(const wchar_t* folder, char* code, char* out) {
    for (;;) {
        const int found = folder ? readLanguage(folder, code, out, LANG_FILE) : copyBuiltIn(code, out);
        char* country = strrchr(code, '-');
        if (found || !country) return found;
        *country = 0;
    }
}
/* the code in language.txt; 0 when there is none. Only letters, digits and -, so it can't lead to another folder */
static int chosenCode(const wchar_t* folder, char code[LANG_CODE]) {
    char file[256];
    const int found = readLanguage(folder, "language", file, sizeof file);
    if (!found) return 0;
    char* s = trim(strncmp(file, "\xEF\xBB\xBF", 3) ? file : file + 3);
    s[strcspn(s, "\n")] = 0;
    s = trim(s);
    const size_t n = strlen(s);
    if (found < 0 || !n || n >= LANG_CODE || strspn(s, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-") != n) {
        say("durability: crumple-lang\\language.txt has no language code in it, so the language of Windows is used");
        return 0;
    }
    memcpy(code, s, n + 1);
    return 1;
}
static void loadLanguage(void) {
    static char builtIn[LANG_FILE], own[LANG_FILE];          /* the texts stay in here */
    wchar_t folder[LANG_PATH], locale[LOCALE_NAME_MAX_LENGTH];
    char code[LANG_CODE], ownCode[LANG_CODE];
    int bad = 0;
    useEnglish();
    const int hasFolder = langFolder(folder), chosen = hasFolder && chosenCode(folder, code);
    if (!chosen && (!LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), locale, LOCALE_NAME_MAX_LENGTH, 0)
        || !WideCharToMultiByte(CP_UTF8, 0, locale, -1, code, LANG_CODE, NULL, NULL))) return;
    memcpy(ownCode, code, sizeof code);
    const int isBuiltIn = findLanguage(NULL, code, builtIn), isOwn = hasFolder ? findLanguage(folder, ownCode, own) : 0;
    if (isOwn < 0) say("durability: crumple-lang\\%s.txt is not a UTF-8 text file or is too big, so it is not used", ownCode);
    if (isBuiltIn) {
        const int good = takeTexts(builtIn, &bad);
        if (!chosen && isOwn <= 0 && otherLetters()) {       /* names the game can't show are worse than English ones */
            useEnglish();
            say("durability: Windows is in %s, but the game may not have its letters, so the texts are English. To try it, write %s in crumple-lang\\language.txt beside crumple.asi", code, code);
            return;
        }
        say("durability: the texts are in %s, %d of %d", code, good, (int)TEXT_COUNT + (int)MESSAGE_COUNT);
        if (bad) say("durability: lines of the built-in %s that can't be used: %d", code, bad);
    }
    if (isOwn > 0) {
        const int good = takeTexts(own, &bad);
        say("durability: texts from crumple-lang\\%s.txt: %d", ownCode, good);
        if (bad) say("durability: lines of crumple-lang\\%s.txt that can't be used: %d. The name is unknown, or the text is not UTF-8 or longer than %d bytes", ownCode, bad, (int)LANG_TEXT);
    }
    else if (!isBuiltIn && chosen && _stricmp(code, "en")) say("durability: crumple-lang\\language.txt asks for %s, but it is not built in and there is no %s.txt, so the texts are English", code, code);
}

/* The language is looked up when a text is asked for the first time. That can be on the thread that makes the hooks or in the script. */
static BOOL CALLBACK loadOnce(PINIT_ONCE once, void* data, void** context) { (void)once; (void)data; (void)context; loadLanguage(); return TRUE; }
static void needLanguage(void) { static INIT_ONCE once = INIT_ONCE_STATIC_INIT; InitOnceExecuteOnce(&once, loadOnce, NULL, NULL); }
static const char* textOf(int i) { needLanguage(); return g_texts[i]; }
/* a message for the screen, with the name of the log where it says {log}. Not a format: the text comes from a file */
static void messageOf(int i, char* out, size_t size) {
    needLanguage();
    const char *text = g_messages[i], *gap = strstr(text, "{log}");
    if (gap) snprintf(out, size, "%.*s%s%s", (int)(gap - text), text, logName(), gap + 5);
    else snprintf(out, size, "%s", text);
}
