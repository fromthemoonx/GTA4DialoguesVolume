// GTA4DialoguesVolume - adds a dialogue volume slider to the Audio menu of GTA IV.
// Target: GTA IV 1.0.4.0, 1.0.7.0 and 1.0.8.0, and The Complete Edition 1.2.0.x (32-bit .asi plugin).
// SPDX-License-Identifier: GPL-3.0-only

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <share.h>
#include <string>
#include <vector>

namespace {

// ---------------------------------------------------------------- log

std::string g_basePath; // full path of this plugin, without the extension

void Log(const char* format, ...)
{
    static FILE* file = nullptr;
    if (!file && !(file = _fsopen((g_basePath + ".log").c_str(), "w", _SH_DENYWR))) // readable while the game runs
        return;
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
    fputc('\n', file);
    fflush(file);
}

// ---------------------------------------------------------------- settings

constexpr int kSteps = 11; // the game's own volume sliders go from 0 to 10

std::atomic<int> g_volume;
float g_extraGain;
bool g_cutscenes;
char g_label[16]; // as long as the game allows

std::string IniPath() { return g_basePath + ".ini"; }

void LoadSettings()
{
    g_volume = std::clamp(static_cast<int>(GetPrivateProfileIntA("Main", "Volume", 9, IniPath().c_str())), 0, kSteps - 1);

    char text[64];
    GetPrivateProfileStringA("Main", "ExtraDecibels", "0", text, sizeof(text), IniPath().c_str());
    float decibels = strtof(text, nullptr);
    g_extraGain = std::isfinite(decibels) ? std::pow(10.0f, std::clamp(decibels, -20.0f, 20.0f) / 20.0f) : 1.0f;

    g_cutscenes = GetPrivateProfileIntA("Main", "Cutscenes", 1, IniPath().c_str()) != 0;
    GetPrivateProfileStringA("Main", "Label", "", g_label, sizeof(g_label), IniPath().c_str());
    if (!g_label[0])
        strcpy_s(g_label, "Dialogue Level");
}

// ---------------------------------------------------------------- patching

HMODULE g_game; // the game's executable

// Finds every place in the executable's code that matches, "?" being any byte.
std::vector<uint8_t*> FindPattern(const char* pattern)
{
    std::vector<int> bytes;
    for (const char* p = pattern; *p;)
    {
        if (*p == ' ') { ++p; continue; }
        if (*p == '?') { bytes.push_back(-1); ++p; continue; }
        char* end;
        bytes.push_back(static_cast<int>(strtoul(p, &end, 16)));
        p = end;
    }

    auto base = reinterpret_cast<uint8_t*>(g_game);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto text = IMAGE_FIRST_SECTION(nt);
    uint8_t* begin = base + text->VirtualAddress;
    uint8_t* last = begin + text->Misc.VirtualSize - bytes.size();

    std::vector<uint8_t*> found;
    for (uint8_t* at = begin; at <= last; ++at)
    {
        size_t i = 0;
        while (i < bytes.size() && (bytes[i] < 0 || at[i] == bytes[i]))
            ++i;
        if (i == bytes.size())
            found.push_back(at);
    }
    return found;
}

template <typename T>
T Read(const uint8_t* at) { T value; memcpy(&value, at, sizeof(value)); return value; }

uint8_t* JumpTarget(uint8_t* instruction) { return instruction + 5 + Read<int32_t>(instruction + 1); }

void WriteJump(uint8_t* at, uint8_t opcode, const void* target)
{
    uint8_t code[5] = { opcode };
    auto distance = static_cast<int32_t>(reinterpret_cast<uintptr_t>(target) - reinterpret_cast<uintptr_t>(at + 5));
    memcpy(code + 1, &distance, 4);
    DWORD old;
    VirtualProtect(at, sizeof(code), PAGE_EXECUTE_READWRITE, &old);
    memcpy(at, code, sizeof(code));
    VirtualProtect(at, sizeof(code), old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, sizeof(code));
}

// Makes a function jump to ours. Returns what runs the original one: its first instructions, which take "size" bytes and
// do not depend on their address, followed by a jump to the rest.
void* Detour(uint8_t* function, size_t size, const void* ours)
{
    auto original = static_cast<uint8_t*>(VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!original)
        return nullptr;
    memcpy(original, function, size);
    WriteJump(original + size, 0xE9, function + size);
    WriteJump(function, 0xE9, ours);
    return original;
}

// ---------------------------------------------------------------- game data

struct Option // a row of a menu page
{
    uint8_t action;
    char label[16];
    uint8_t pad;
    int16_t preference;
    uint8_t steps;
    uint8_t display;
};
static_assert(sizeof(Option) == 0x16);

struct OptionArray
{
    Option* items;
    uint16_t count;
    uint16_t capacity;
};

struct Screen
{
    char header[16];
    OptionArray options;
};
static_assert(sizeof(Screen) == 0x18);

constexpr int kScreenCount = 73;
constexpr int kPreference = 0x1C; // PREF_BASS: the game names it, but no code or menu row uses it

constexpr size_t kCategoryCount = 0x48; // in the audio controller
constexpr size_t kCategoryTable = 0x4C; // null until the categories are loaded

struct Category
{
    uint8_t other[0x50];
    int16_t parent; // -1: none
    int16_t index;
    uint8_t more[0x1C];
};
static_assert(sizeof(Category) == 0x70);

struct Voice // what the game mixes a sound from
{
    uint8_t other[0xA8];
    float decibels;
    uint8_t more[0x24];
    int16_t category;
    uint8_t rest[5];
    uint8_t output; // 1: music. The others, for sounds in the world and in the interface, go through the SFX volume
};
static_assert(offsetof(Voice, category) == 0xD0 && offsetof(Voice, output) == 0xD7);

using GetCategory = Category*(__thiscall*)(void* categories, uint32_t hash);
using SetSfxGain = void(__thiscall*)(void* audio, float gain);
using ResolveCategories = void(__thiscall*)(void* categories);
using FillMenu = int(__cdecl*)(int menu);
using MixVoice = void(__thiscall*)(void* mixer, Voice* voice);
using AppendOption = Option*(__thiscall*)(OptionArray* array, int unknown);

uint8_t* g_audio;
GetCategory g_getCategory;
SetSfxGain g_setSfxGain;
ResolveCategories g_resolveCategories;
FillMenu g_fillMenu;
MixVoice g_mixVoice;
AppendOption g_appendOption; // null in the old versions
void* g_appendOptionOld;
void* g_loadOptionsOld;
int* g_currentScreen;
Screen* g_screens;
int* g_preferences;
uint8_t* g_stepsLookup; // instruction that reads the number of steps of a preference

constexpr uint32_t Hash(const char* text)
{
    uint32_t hash = 0;
    for (; *text; ++text)
    {
        hash += static_cast<uint8_t>(*text >= 'A' && *text <= 'Z' ? *text + 32 : *text);
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    return hash + (hash << 15);
}

// ---------------------------------------------------------------- volume

// The game plays dialogue through the SFX volume, and a voice cannot be raised above its normal level to make up for it.
// So that volume is set to the higher of the two sliders, and each sound is lowered to the one it belongs to.
std::atomic<float> g_sfxGain = 1.0f;      // what the SFX slider asks for
std::atomic<float> g_dialogueShift = 0.0f; // decibels
std::atomic<float> g_sfxShift = 0.0f;

constexpr int kMaxCategories = 512;
std::array<std::atomic<bool>, kMaxCategories> g_isDialogue;

float Decibels(float gain) { return gain > 0.00001f ? 20.0f * std::log10(gain) : -100.0f; }

void __fastcall OnSetSfxGain(void* audio, void*, float gain)
{
    float dialogue = static_cast<float>(g_volume) / kSteps * g_extraGain;
    float output = std::max(gain, dialogue);
    g_sfxGain = gain;
    g_dialogueShift = output > 0.0f ? Decibels(dialogue / output) : 0.0f;
    g_sfxShift = output > 0.0f ? Decibels(gain / output) : 0.0f;
    g_setSfxGain(audio, output);
}

void __fastcall OnMixVoice(void* mixer, void*, Voice* voice)
{
    if (voice->output != 1)
    {
        bool dialogue = voice->category >= 0 && voice->category < kMaxCategories && g_isDialogue[voice->category];
        voice->decibels += dialogue ? g_dialogueShift : g_sfxShift;
    }
    g_mixVoice(mixer, voice);
}

// Marks the speech categories and everything under them.
void FindDialogueCategories()
{
    static Category* known = nullptr;
    if (!Read<void*>(g_audio + kCategoryTable))
        return;
    Category* speech = g_getCategory(g_audio, Hash("SPEECH"));
    if (!speech || speech == known)
        return;
    known = speech;

    Category* all = speech - speech->index;
    const Category* roots[] = { speech, g_getCategory(g_audio, Hash("GLOBAL_SPEECH")),
                                g_cutscenes ? g_getCategory(g_audio, Hash("CUTSCENES")) : nullptr };
    int count = std::min(Read<int>(g_audio + kCategoryCount), kMaxCategories);
    int marked = 0;
    for (int i = 0; i < count; ++i)
    {
        bool dialogue = false;
        for (int at = i, depth = 0; at >= 0 && at < count && depth < 16; at = all[at].parent, ++depth)
            dialogue = dialogue || std::find(std::begin(roots), std::end(roots), &all[at]) != std::end(roots);
        g_isDialogue[i] = dialogue;
        marked += dialogue;
    }
    Log("Dialogue categories: %d of %d. Dialogue at %d, SFX gain %.2f", marked, count, g_volume.load(), g_sfxGain.load());
}

// ---------------------------------------------------------------- menu

Option* FindOption(OptionArray& options, const char* label)
{
    for (int i = 0; options.items && i < options.count; ++i)
        if (strncmp(options.items[i].label, label, sizeof(Option::label)) == 0)
            return &options.items[i];
    return nullptr;
}

Option* FindSlider(OptionArray& options)
{
    for (int i = 0; options.items && i < options.count; ++i)
        if (options.items[i].action == 1 && options.items[i].preference == kPreference)
            return &options.items[i];
    return nullptr;
}

void Append(OptionArray* array)
{
    if (g_appendOption)
    {
        g_appendOption(array, 0);
        return;
    }
    __asm
    {
        mov esi, array // the old versions take it in this register
        call g_appendOptionOld
    }
}

// Adds the slider after the music one, as a copy of the SFX one. The pages are read again when the episode changes.
void AddSlider(OptionArray& options)
{
    if (!FindOption(options, "MO_SFX") || FindSlider(options))
        return;
    Append(&options); // may move the array

    Option slider = *FindOption(options, "MO_SFX");
    memcpy(slider.label, g_label, sizeof(slider.label)); // the menu shows a name it has no text for as it is
    slider.preference = kPreference;
    slider.steps = kSteps;

    Option* after = FindOption(options, "MO_MUS");
    if (!after)
        after = FindOption(options, "MO_SFX");
    Option* place = after + 1;
    Option* last = options.items + options.count - 1; // the new, still empty one
    memmove(place + 1, place, (last - place) * sizeof(Option));
    *place = slider;

    // Read from the instruction: FusionFix moves this table.
    Read<int*>(g_stepsLookup + 7)[kPreference] = kSteps;
    Log("Slider added");
}

Screen* CurrentScreen()
{
    int screen = *g_currentScreen;
    return screen >= 0 && screen < kScreenCount ? &g_screens[screen] : nullptr;
}

std::atomic<int> g_shownScreen = -1; // the page the menu was last filled with

// Takes the value from the slider while its page is open.
void ReadSlider()
{
    Screen* screen = CurrentScreen();
    if (!screen || *g_currentScreen != g_shownScreen || !FindSlider(screen->options))
        return;
    int volume = std::clamp(g_preferences[kPreference], 0, kSteps - 1);
    if (g_volume.exchange(volume) == volume)
        return;
    WritePrivateProfileStringA("Main", "Volume", std::to_string(volume).c_str(), IniPath().c_str());
    Log("Dialogue at %d, SFX gain %.2f", volume, g_sfxGain.load());
}

int __cdecl OnFillMenu(int menu)
{
    ReadSlider();
    if (Screen* screen = CurrentScreen())
        AddSlider(screen->options);
    g_preferences[kPreference] = g_volume;
    g_shownScreen = *g_currentScreen;
    return g_fillMenu(menu);
}

void __cdecl OnOptionsLoaded(Screen* screen) { AddSlider(screen->options); }

// The old versions have no function that fills every page, so the slider is added when the game reads the menu file.
// The function that reads a page takes the page in ecx and the rest on the stack, which the caller cleans up.
__declspec(naked) void OnLoadOptionsOld()
{
    __asm
    {
        push ecx
        push dword ptr [esp + 8]
        call g_loadOptionsOld
        add esp, 4
        xchg eax, [esp] // the page in eax, the result in its place
        pushad
        push eax
        call OnOptionsLoaded
        add esp, 4
        popad
        pop eax
        ret
    }
}

// In the old versions: keeps the preference at our value until the page is opened, and takes it from there while it is.
void SyncSliderOld()
{
    Screen* screen = CurrentScreen();
    if (screen && FindSlider(screen->options))
    {
        g_shownScreen = *g_currentScreen;
        ReadSlider();
    }
    else
        g_preferences[kPreference] = g_volume;
}

void __fastcall OnAudioFrame(void* categories)
{
    if (g_loadOptionsOld)
        SyncSliderOld();
    else
        ReadSlider();
    FindDialogueCategories();
    g_resolveCategories(categories);
}

// ---------------------------------------------------------------- install

std::vector<uint8_t*> FindCalls(const uint8_t* function)
{
    std::vector<uint8_t*> found;
    for (uint8_t* at : FindPattern("E8 ? ? ? ?"))
        if (JumpTarget(at) == function)
            found.push_back(at);
    return found;
}

// 1.0.4.0, 1.0.7.0 and 1.0.8.0
bool InstallOld()
{
    auto category = FindPattern("A1 ? ? ? ? 50 B9 ? ? ? ? E8 ? ? ? ? 85 C0 74 ? 8B C8 E8");
    auto sfx = FindPattern("56 8B F1 6A 07 8D 8E AC 00 00 00 E8 ? ? ? ? 85 C0 74 ? D9 44 24 08");
    auto resolve = FindPattern("A1 ? ? ? ? 85 C0 74 ? 0F B7 49 62 51 8B C8 E8");
    auto append = FindPattern("0F B7 46 06 66 39 46 04 0F 85 ? ? ? ? 83 C0 10 66 89 46 06 64 8B 0D 2C 00 00 00 8B 11 8B 4A 08 8B 11 0F B7 C0 6B C0 16");
    auto load = FindPattern("83 EC 20 A1 ? ? ? ? 33 C4 89 44 24 1C 8B 44 24 24 53 55 33 DB 3B C3 56 57 89 4C 24 10 0F 84 ? ? ? ? 8B 68 1C");
    auto mix = FindPattern("C0 E8 06 88 8C 24 36 01 00 00 8B 0D ? ? ? ? 52 88 84 24 3B 01 00 00 E8 ? ? ? ? 80 7C 24 13 00");
    auto steps = FindPattern("8B 44 24 04 8B 04 85 ? ? ? ? 85 C0 7F 05 B8 01 00 00 00 C3");

    // The page shown, the pages and the preferences: 1.0.7.0 and 1.0.8.0 use them in other places than 1.0.4.0
    int screenAt = 4, countAt = 17, preferencesAt = 5;
    auto screens = FindPattern("83 EC 40 A1 ? ? ? ? 53 8D 04 40 55 0F B7 2C C5 ? ? ? ? 33 C9 8B C5 BA 84 00 00 00");
    auto preferences = FindPattern("F3 0F 2A 0C 85 ? ? ? ? F3 0F 59 C1");
    if (screens.empty())
    {
        screenAt = 2, countAt = 13, preferencesAt = 7;
        screens = FindPattern("8B 0D ? ? ? ? 8D 0C 49 0F B7 0C CD ? ? ? ? 0F B7 F1 3B D6");
        preferences = FindPattern("0F BF 49 12 8B 0C 8D ? ? ? ?");
    }

    auto sfxCalls = sfx.size() == 1 ? FindCalls(sfx[0]) : sfx;
    auto resolveCalls = resolve.size() == 1 ? FindCalls(resolve[0]) : resolve;
    auto loadCalls = load.size() == 1 ? FindCalls(load[0]) : load;

    Log("Found (old version): category %zu, sfx %zu/%zu, resolve %zu/%zu, menu %zu/%zu, append %zu, mix %zu, steps %zu, screens %zu, preferences %zu",
        category.size(), sfx.size(), sfxCalls.size(), resolve.size(), resolveCalls.size(), load.size(), loadCalls.size(),
        append.size(), mix.size(), steps.size(), screens.size(), preferences.size());
    if (category.size() != 1 || sfxCalls.size() != 1 || resolveCalls.size() != 1 || loadCalls.size() != 1 || append.size() != 1 ||
        mix.size() != 1 || steps.size() != 1 || screens.size() != 1 || preferences.size() != 1)
        return false;

    g_audio = Read<uint8_t*>(category[0] + 7);
    g_getCategory = reinterpret_cast<GetCategory>(JumpTarget(category[0] + 11));
    g_resolveCategories = reinterpret_cast<ResolveCategories>(resolve[0]);
    g_setSfxGain = reinterpret_cast<SetSfxGain>(sfx[0]);
    g_currentScreen = Read<int*>(screens[0] + screenAt);
    g_screens = reinterpret_cast<Screen*>(Read<uint8_t*>(screens[0] + countAt) - offsetof(Screen, options) - offsetof(OptionArray, count));
    g_appendOptionOld = append[0];
    g_loadOptionsOld = load[0];
    g_stepsLookup = steps[0];
    g_preferences = Read<int*>(preferences[0] + preferencesAt);

    g_mixVoice = reinterpret_cast<MixVoice>(JumpTarget(mix[0] + 24));
    WriteJump(mix[0] + 24, 0xE8, &OnMixVoice);
    WriteJump(sfxCalls[0], 0xE8, &OnSetSfxGain);
    WriteJump(resolveCalls[0], 0xE8, &OnAudioFrame);
    WriteJump(loadCalls[0], 0xE8, &OnLoadOptionsOld);
    return true;
}

bool Install()
{
    // Everything is found before anything is changed, so an unknown game version is left as it is.
    auto category = FindPattern("A1 ? ? ? ? 50 B9 ? ? ? ? E8 ? ? ? ? 85 C0 74 ? 8B C8 E8");
    auto sfx = FindPattern("56 8B F1 6A 07 8D 8E AC 00 00 00 E8 ? ? ? ? F3 0F 10 44 24 08 85 C0 74 ? 6A 00 51 8B C8 F3 0F 11 04 24 E8 ? ? ? ? "
                           "F3 0F 10 44 24 08 F3 0F 11 86 3C 05 00 00 5E C2 04 00");
    auto resolve = FindPattern("8B C1 8B 0D ? ? ? ? 85 C9 74 ? 0F B7 40 62 50 E8");
    auto fill = FindPattern("55 8B EC 83 E4 F8 83 EC 4C A1 ? ? ? ? 33 C9 8D 04 40 BA 84 00 00 00 0F B7 04 C5");
    auto append = FindPattern("56 8B F1 0F B7 46 06 66 39 46 04 75 ? 83 C0 10 0F B7 D0 53 6B D2 16");
    auto mix = FindPattern("8D 84 24 90 00 00 00 50 E8 ? ? ? ? 80 7C 24 13 00");
    auto steps = FindPattern("8B 44 24 04 8B 0C 85 ? ? ? ? B8 01 00 00 00 85 C9 0F 4F C1 C3");
    auto preferences = FindPattern("66 0F 6E 04 85 ? ? ? ? 0F 5B C0 F3 0F 59 C8");

    std::vector<uint8_t*> resolveCalls, sfxCalls;
    if (resolve.size() == 1 && sfx.size() == 1)
        for (uint8_t* at : FindPattern("E8 ? ? ? ?"))
            if (JumpTarget(at) == resolve[0])
                resolveCalls.push_back(at);
            else if (JumpTarget(at) == sfx[0])
                sfxCalls.push_back(at);

    Log("Found: category %zu, sfx %zu/%zu, resolve %zu/%zu, menu %zu, append %zu, mix %zu, steps %zu, preferences %zu",
        category.size(), sfx.size(), sfxCalls.size(), resolve.size(), resolveCalls.size(), fill.size(), append.size(), mix.size(), steps.size(),
        preferences.size());
    if (category.size() != 1 || sfxCalls.size() != 1 || resolveCalls.size() != 1 || fill.size() != 1 || append.size() != 1 ||
        mix.size() != 1 || steps.size() != 1 || preferences.size() != 1)
        return false;

    g_audio = Read<uint8_t*>(category[0] + 7);
    g_getCategory = reinterpret_cast<GetCategory>(JumpTarget(category[0] + 11));
    g_resolveCategories = reinterpret_cast<ResolveCategories>(resolve[0]);
    g_setSfxGain = reinterpret_cast<SetSfxGain>(sfx[0]);
    g_currentScreen = Read<int*>(fill[0] + 10);
    g_screens = reinterpret_cast<Screen*>(Read<uint8_t*>(fill[0] + 28) - offsetof(Screen, options) - offsetof(OptionArray, count));
    g_appendOption = reinterpret_cast<AppendOption>(append[0]);
    g_stepsLookup = steps[0];
    g_preferences = Read<int*>(preferences[0] + 5);

    g_fillMenu = reinterpret_cast<FillMenu>(Detour(fill[0], 6, &OnFillMenu));
    if (!g_fillMenu)
        return false;
    g_mixVoice = reinterpret_cast<MixVoice>(JumpTarget(mix[0] + 8));
    WriteJump(mix[0] + 8, 0xE8, &OnMixVoice);
    WriteJump(sfxCalls[0], 0xE8, &OnSetSfxGain);
    WriteJump(resolveCalls[0], 0xE8, &OnAudioFrame);
    return true;
}

} // namespace

#ifndef TEST
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, void*)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(module);
        char path[MAX_PATH] = {};
        GetModuleFileNameA(module, path, MAX_PATH);
        g_basePath = path;
        g_basePath.resize(g_basePath.find_last_of('.'));

        g_game = GetModuleHandleA(nullptr);
        LoadSettings();
        Log(Install() || InstallOld() ? "Ready" : "This game version is not supported: the plugin stays off");
    }
    return TRUE;
}
#endif
