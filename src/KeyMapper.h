#pragma once
#include <juce_core/juce_core.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <optional>
#include <algorithm>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#pragma comment(lib, "User32.lib")
#endif

struct NoteBinding
{
    int midiNote = 0;
    juce::String keyName;
    bool sustain = false;
};

class KeyMapper
{
public:
    void setBindings(const std::vector<NoteBinding>& v)
    {
        slots = v;
        buildLookup();
        onSilence();
    }

    const std::vector<NoteBinding>& getBindings() const { return slots; }

    void onDetectedNote(int midiNote)
    {
#ifdef _WIN32
        auto it = noteToKeys.find(midiNote);
        const auto& vec = (it != noteToKeys.end()) ? it->second : emptyVec;

        // split into sustain vs tap
        std::vector<int> sustainVKs;
        std::vector<int> tapVKs;
        sustainVKs.reserve(vec.size());
        tapVKs.reserve(vec.size());
        for (const auto& m : vec)
            (m.sustain ? sustainVKs : tapVKs).push_back(m.vk);

   
        std::unordered_set<int> newHeld;
        for (int vk : sustainVKs)
        {
            newHeld.insert(vk);
            if (heldVKs.find(vk) == heldVKs.end())
                sendKeyDown(vk);
        }
        for (int vk : heldVKs)
            if (newHeld.find(vk) == newHeld.end())
                sendKeyUp(vk);
        heldVKs.swap(newHeld);

   
        const int64_t t = nowMs();
        constexpr int debounceMs = 80;
        if (midiNote != lastTriggeredNote || (t - lastTriggerMs) >= debounceMs)
        {
            for (int vk : tapVKs)
            {
                sendKeyDown(vk);
                sendKeyUp(vk);
            }
            lastTriggeredNote = midiNote;
            lastTriggerMs = t;
        }

#if JUCE_DEBUG
        if (!tapVKs.empty() || !sustainVKs.empty())
        {
            juce::String taps;  for (auto v : tapVKs)     taps << v << " ";
            juce::String holds; for (auto v : sustainVKs) holds << v << " ";
            DBG("onDetectedNote(" << midiNote << ") taps:[" << taps << "] holds:[" << holds << "]");
        }
#endif
#endif
        heldNote = midiNote;
    }

    void onSilence()
    {
#ifdef _WIN32
        for (int vk : heldVKs) sendKeyUp(vk);
        heldVKs.clear();
#endif
        heldNote = -1;
        lastTriggeredNote = -1;
        lastTriggerMs = 0;
    }

    static int midiFromFreq(double freqHz)
    {
        if (freqHz <= 0.0) return -1;
        const double m = 69.0 + 12.0 * std::log2(freqHz / 440.0);
        return (int)std::floor(m + 0.5);
    }

    static juce::String noteName(int midi)
    {
        static const char* names[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
        if (midi < 0) return "-";
        int pc = midi % 12; if (pc < 0) pc += 12;
        int octave = (midi / 12) - 1;
        return juce::String(names[pc]) + juce::String(octave);
    }

    static int parseNoteName(juce::String txt)  
    {
   
        txt = txt.trim().toUpperCase().removeCharacters(" ");
        if (txt.isEmpty()) return -1;

        if (txt.containsOnly("-0123456789"))
            return txt.getIntValue();

       
        if (txt.length() < 2) return -1;
        const juce::juce_wchar n = txt[0];
        int base;
        switch (n)
        {
        case 'C': base = 0;  break;
        case 'D': base = 2;  break;
        case 'E': base = 4;  break;
        case 'F': base = 5;  break;
        case 'G': base = 7;  break;
        case 'A': base = 9;  break;
        case 'B': base = 11; break;
        default:  return -1;
        }


        int idx = 1;
        int acc = 0;
        if (txt.length() >= 2)
        {
            const juce::juce_wchar a = txt[1];
            if (a == '#' || a == 0x266F) { acc = +1; idx = 2; }        
            else if (a == 'B' || a == 0x266D) { acc = -1; idx = 2; }  
        }

        const int pc = (base + acc + 12) % 12;

        const juce::String rest = txt.substring(idx);
        if (rest.isEmpty() || !rest.containsOnly("-0123456789"))
            return -1;

        const int octave = rest.getIntValue();
        return (octave + 1) * 12 + pc;
    }


    static bool isValidKeyName(const juce::String& s)
    {
#ifdef _WIN32
        return keyNameToVK(s) > 0;
#else
        juce::ignoreUnused(s);
        return false;
#endif
    }

private:
#ifdef _WIN32
    static int64_t nowMs() { return (int64_t)GetTickCount64(); }

    static int keyNameToVK(juce::String s)
    {
        s = s.trim().toUpperCase();

        if (s.length() == 1)
        {
            juce::juce_wchar c = s[0];
            if (c >= 'A' && c <= 'Z') return 'A' + (int)(c - 'A');
            if (c >= '0' && c <= '9') return '0' + (int)(c - '0');
        }

        if (s.startsWith("F"))
        {
            auto n = s.substring(1).getIntValue();
            if (n >= 1 && n <= 24) return VK_F1 + (n - 1);
        }

        if (s == "NUM0" || s == "NUMPAD0") return VK_NUMPAD0;
        if (s == "NUM1" || s == "NUMPAD1") return VK_NUMPAD1;
        if (s == "NUM2" || s == "NUMPAD2") return VK_NUMPAD2;
        if (s == "NUM3" || s == "NUMPAD3") return VK_NUMPAD3;
        if (s == "NUM4" || s == "NUMPAD4") return VK_NUMPAD4;
        if (s == "NUM5" || s == "NUMPAD5") return VK_NUMPAD5;
        if (s == "NUM6" || s == "NUMPAD6") return VK_NUMPAD6;
        if (s == "NUM7" || s == "NUMPAD7") return VK_NUMPAD7;
        if (s == "NUM8" || s == "NUMPAD8") return VK_NUMPAD8;
        if (s == "NUM9" || s == "NUMPAD9") return VK_NUMPAD9;
        if (s == "NUM*" || s == "NUMSTAR" || s == "NUMMULTIPLY") return VK_MULTIPLY;
        if (s == "NUM+" || s == "NUMPLUS" || s == "ADD") return VK_ADD;
        if (s == "NUM-" || s == "NUMMINUS" || s == "SUBTRACT") return VK_SUBTRACT;
        if (s == "NUM." || s == "NUMDOT" || s == "NUMDECIMAL") return VK_DECIMAL;
        if (s == "NUM/" || s == "NUMSLASH" || s == "NUMDIVIDE") return VK_DIVIDE;

        if (s == "SPACE") return VK_SPACE;
        if (s == "ENTER" || s == "RETURN") return VK_RETURN;
        if (s == "TAB")   return VK_TAB;
        if (s == "ESC" || s == "ESCAPE") return VK_ESCAPE;
        if (s == "UP")    return VK_UP;
        if (s == "DOWN")  return VK_DOWN;
        if (s == "LEFT")  return VK_LEFT;
        if (s == "RIGHT") return VK_RIGHT;
        if (s == "HOME")  return VK_HOME;
        if (s == "END")   return VK_END;
        if (s == "PGUP" || s == "PAGEUP") return VK_PRIOR;
        if (s == "PGDN" || s == "PAGEDOWN") return VK_NEXT;
        if (s == "INSERT" || s == "INS") return VK_INSERT;
        if (s == "DELETE" || s == "DEL") return VK_DELETE;
        if (s == "BACKSPACE" || s == "BKSP" || s == "BS") return VK_BACK;
        if (s == "SHIFT") return VK_SHIFT;
        if (s == "CTRL" || s == "CONTROL") return VK_CONTROL;
        if (s == "ALT")   return VK_MENU;
        if (s == "LWIN" || s == "WIN" || s == "META") return VK_LWIN;
        if (s == "RWIN") return VK_RWIN;
        if (s == "APPS" || s == "MENU") return VK_APPS;

        if (s == "OEM_MINUS" || s == "-" || s == "HYPHEN") return VK_OEM_MINUS;
        if (s == "OEM_PLUS" || s == "=") return VK_OEM_PLUS;
        if (s == "OEM_LBRACKET" || s == "[") return VK_OEM_4;
        if (s == "OEM_RBRACKET" || s == "]") return VK_OEM_6;
        if (s == "OEM_SEMICOLON" || s == ";") return VK_OEM_1;
        if (s == "OEM_QUOTE" || s == "'") return VK_OEM_7;
        if (s == "OEM_COMMA" || s == ",") return VK_OEM_COMMA;
        if (s == "OEM_PERIOD" || s == ".") return VK_OEM_PERIOD;
        if (s == "OEM_SLASH" || s == "/") return VK_OEM_2;
        if (s == "OEM_BACKSLASH" || s == "\\") return VK_OEM_5;
        if (s == "OEM_TILDE" || s == "`" || s == "~") return VK_OEM_3;

        return 0;
    }

    static void sendKeyDown(int vk)
    {
        INPUT in{}; in.type = INPUT_KEYBOARD;
        in.ki.wVk = (WORD)vk;
        SendInput(1, &in, sizeof(INPUT));
    }
    static void sendKeyUp(int vk)
    {
        INPUT in{}; in.type = INPUT_KEYBOARD;
        in.ki.wVk = (WORD)vk; in.ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &in, sizeof(INPUT));
    }
#endif

    struct VKMap { int vk; bool sustain; };

    std::unordered_map<int, std::vector<VKMap>> noteToKeys;
    std::vector<NoteBinding> slots;

    void buildLookup()
    {
        noteToKeys.clear();
#ifdef _WIN32
        for (auto& s : slots)
        {
            const int midi = s.midiNote;
            const int vk = keyNameToVK(s.keyName);

            if (midi < 0)
            {
#if JUCE_DEBUG
                DBG("KeyMapper: SKIP row: invalid note midi=" << midi << " key='" << s.keyName << "'");
#endif
                continue;
            }
            if (vk <= 0)
            {
#if JUCE_DEBUG
                DBG("KeyMapper: SKIP row: invalid key name '" << s.keyName << "'");
#endif
                continue;
            }

            auto& v = noteToKeys[midi];

        
            auto dup = std::find_if(v.begin(), v.end(),
                [&](const VKMap& m) { return m.vk == vk && m.sustain == s.sustain; });
            if (dup != v.end())
            {
#if JUCE_DEBUG
                DBG("KeyMapper: DUPLICATE ignored: note " << midi << " -> VK " << vk
                    << (s.sustain ? " (hold)" : " (tap)"));
#endif
                continue;
            }

            v.push_back(VKMap{ vk, s.sustain });

#if JUCE_DEBUG
            DBG("KeyMapper: note " << midi << " -> VK " << vk
                << (s.sustain ? " (hold)" : " (tap)"));
#endif
        }
#if JUCE_DEBUG
        DBG("KeyMapper: total notes mapped = " << (int)noteToKeys.size());
#endif
#endif
    }


    int heldNote = -1;

#ifdef _WIN32
    std::unordered_set<int> heldVKs;
    int  lastTriggeredNote = -1;
    int64_t lastTriggerMs = 0;
#endif

    static inline const std::vector<VKMap> emptyVec{};
};
