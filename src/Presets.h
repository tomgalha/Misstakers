// Presets de fabrica y los que guarda cada uno (un archivo .xml por preset en la carpeta del usuario).
#pragma once
#include <juce_core/juce_core.h>
#include <map>
#include <vector>

struct Preset { juce::String name; std::map<juce::String, float> values; juce::String nam; bool user = false; };

inline const std::vector<Preset>& factoryPresets()
{
    auto p = [] (const char* n, float br, float ro, float db, float lj, float ci, float ch) { return Preset { juce::String::fromUTF8 (n), { { "brillo", br }, { "roto", ro }, { "doble", db }, { "lejos", lj }, { "cinta", ci }, { "chorus", ch } }, {}, false }; };
    static const std::vector<Preset> v {
        p ("inicial",            5.0f, 2.5f, 4.0f, 3.0f, 0.0f, 0), p ("arpegio limpio",  4.0f, 1.0f, 3.0f, 3.0f, 0.0f, 0),
        p ("tapping",            8.5f, 3.0f, 5.0f, 2.5f, 0.0f, 0), p ("dos guitarras",   5.0f, 2.5f, 9.0f, 3.0f, 0.0f, 0),
        p ("octubre",            5.0f, 2.0f, 4.0f, 5.0f, 2.0f, 1), p ("estribillo roto", 3.0f, 7.5f, 9.0f, 2.0f, 0.0f, 0),
        p ("cassette de verano", 5.0f, 1.5f, 3.0f, 3.5f, 4.5f, 1), p ("ruta de noche",   6.0f, 2.0f, 5.0f, 7.5f, 2.0f, 2) };
    return v;
}
inline juce::File presetFolder() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Misstakers").getChildFile ("Presets"); }
inline juce::File presetFile (const juce::String& name) { return presetFolder().getChildFile (juce::File::createLegalFileName (name) + ".xml"); }
inline std::vector<Preset> userPresets()
{
    std::vector<Preset> out; auto files = presetFolder().findChildFiles (juce::File::findFiles, false, "*.xml"); files.sort();
    for (auto& f : files) if (auto x = juce::parseXML (f); x != nullptr && x->hasTagName ("MisstakersPreset"))
    {
        Preset p { x->getStringAttribute ("nombre", f.getFileNameWithoutExtension()), {}, x->getStringAttribute ("nam"), true };
        for (auto* v : x->getChildIterator()) p.values[v->getStringAttribute ("id")] = (float) v->getDoubleAttribute ("valor");
        out.push_back (std::move (p));
    }
    return out;
}
inline bool savePreset (const Preset& p)
{
    if (presetFolder().createDirectory().failed()) return false;
    juce::XmlElement x ("MisstakersPreset"); x.setAttribute ("nombre", p.name); if (p.nam.isNotEmpty()) x.setAttribute ("nam", p.nam);
    for (auto& [id, v] : p.values) { auto* e = x.createNewChildElement ("Param"); e->setAttribute ("id", id); e->setAttribute ("valor", (double) v); }
    return x.writeTo (presetFile (p.name));
}
