#include "PresetManager.h"

namespace {
struct Factory { const char* name; const char* values; };
// distance: 0 cerca, 1 medio, 2 lejos. roomType: 0 Room, 1 Studio, 2 Hall, 3 Plate, 4 Ambient.
const Factory factory[] = {
 {"Dragon Front","position=0 depth=60 distance=0 front=1 level=12"},
 {"Dragon Back","position=85 depth=65 distance=2 back=1 level=35"},
 {"Dragon Center","position=50 depth=50"},
 {"Dragon Depth","position=75 depth=85 level=35"},
 {"Dragon Wide","width=165 separation=35 depth=35"},
 {"Dragon Narrow","width=45 depth=35"},
 {"Dragon Left","pan=-60 depth=40"},
 {"Dragon Right","pan=60 depth=40"},
 {"Dragon Far","position=100 depth=90 distance=2 level=42 roomType=2 size=65 time=2.2"},
 {"Dragon Near","position=10 depth=70 distance=0 presence=65 level=8"},
 {"Dragon Studio","position=45 roomType=1 size=30 time=0.7 level=20"},
 {"Dragon Room","position=65 roomType=0 size=35 time=0.9 level=30"},
 {"Dragon Hall","position=75 depth=65 roomType=2 size=75 time=2.8 preDelay=35 level=30"},
 {"Dragon Ambient","position=70 depth=65 roomType=4 size=90 time=4.5 diffusion=85 level=30 ambWidth=100"},
 {"Dragon Plate","position=55 roomType=3 size=45 time=1.6 diffusion=95 level=30"},
 {"Dragon Stereo","width=140 separation=50"},
 {"Dragon Cinema","position=70 depth=70 width=150 roomType=2 size=80 time=3 preDelay=45 body=60"},
 {"Dragon Space","position=80 depth=80 width=160 roomType=4 size=95 time=5.5 level=38"},
 {"Dragon Air","air=82 position=35 presence=58"},
 {"Dragon Body","body=78 sat=20 position=35"},
 {"Dragon Position","position=60 depth=60 pan=-25"},
 {"Dragon Deep Mix","position=90 depth=80 width=75 air=42 level=32 roomType=1"},
 {"Dragon Front Vocal","position=15 depth=60 distance=0 presence=68 air=60 body=55 width=90 level=10 roomType=1"},
 {"Dragon Back Vocal","position=78 depth=60 width=130 air=45 level=32 roomType=3 preDelay=30"},
 {"Dragon Wide Vocal","width=175 separation=40 position=40 presence=55"},
 {"Dragon Front Synth","position=15 depth=55 air=62 sat=15 width=120"},
 {"Dragon Back Synth","position=82 depth=70 width=145 roomType=4 level=30 size=70 time=2.6"},
 {"Dragon Orchestra","position=68 depth=55 roomType=2 size=85 time=2.4 width=125 level=28 preDelay=28"},
 {"Dragon FX","position=100 depth=100 width=200 separation=80 level=55 roomType=4 size=100 time=7 sat=25"},
 {"Dragon To Back Default",""} };
}

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& s) : state(s) {
    for (auto* p : s.processor.getParameters())
        if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*>(p))
            if (w->paramID != "power") ids.add(w->paramID);
    folder().createDirectory();
    load(current);
    last = capture();
    history.clear();
}

juce::File PresetManager::folder() const {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Dragon Audio").getChildFile("Dragon To Back").getChildFile("Presets");
}

bool PresetManager::isFactory(const juce::String& n) const {
    for (auto& f : factory) if (n == f.name) return true;
    return false;
}

juce::StringArray PresetManager::names() const {
    juce::StringArray all, user;
    for (auto& f : factory) all.add(f.name);
    for (auto& f : folder().findChildFiles(juce::File::findFiles, false, "*.dtbpreset"))
        user.add(f.getFileNameWithoutExtension());
    user.sortNatural();
    all.addArray(user);
    return all;
}

void PresetManager::set(const juce::String& id, float value) {
    if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(value));
}

void PresetManager::applyOverrides(const juce::String& text) {
    for (auto& pair : juce::StringArray::fromTokens(text, " ", ""))
        set(pair.upToFirstOccurrenceOf("=", false, false), pair.fromFirstOccurrenceOf("=", false, false).getFloatValue());
}

PresetManager::Snapshot PresetManager::capture() const {
    Snapshot s;
    for (auto& id : ids) s.push_back(state.getParameter(id)->getValue());
    return s;
}

void PresetManager::apply(const Snapshot& s) {
    for (int i = 0; i < ids.size() && i < (int) s.size(); ++i)
        state.getParameter(ids[i])->setValueNotifyingHost(s[(size_t) i]);
}

void PresetManager::load(const juce::String& name) {
    const auto file = folder().getChildFile(name + ".dtbpreset");
    if (! isFactory(name) && ! file.existsAsFile()) return;
    for (auto& id : ids) { auto* p = state.getParameter(id); p->setValueNotifyingHost(p->getDefaultValue()); }
    if (isFactory(name)) {
        for (auto& f : factory) if (name == f.name) applyOverrides(f.values);
    } else if (auto xml = juce::parseXML(file)) {
        for (auto* e : xml->getChildIterator())
            if (ids.contains(e->getStringAttribute("id")))
                set(e->getStringAttribute("id"), (float) e->getDoubleAttribute("v"));
    }
    current = name;
    markSaved();
}

void PresetManager::step(int delta) {
    const auto all = names();
    const int i = juce::jmax(0, all.indexOf(current));
    load(all[(i + delta + all.size()) % all.size()]);
}

bool PresetManager::saveAs(const juce::String& name) {
    const auto clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty() || isFactory(clean)) return false;
    juce::XmlElement xml("DragonPreset");
    for (auto& id : ids) {
        auto* e = xml.createNewChildElement("p");
        e->setAttribute("id", id);
        e->setAttribute("v", (double) state.getRawParameterValue(id)->load());
    }
    if (! xml.writeTo(folder().getChildFile(clean + ".dtbpreset"))) return false;
    current = clean;
    markSaved();
    return true;
}

bool PresetManager::save() { return ! isFactory(current) && saveAs(current); }

bool PresetManager::importFile(const juce::File& f) {
    const auto name = f.getFileNameWithoutExtension();
    const auto target = folder().getChildFile(f.getFileName());
    if (isFactory(name) || (f != target && ! f.copyFileTo(target))) return false;
    load(name);
    return true;
}

bool PresetManager::remove() {
    if (isFactory(current) || ! folder().getChildFile(current + ".dtbpreset").deleteFile()) return false;
    load("Dragon To Back Default");
    return true;
}

void PresetManager::track(bool busy) {
    if (busy) return;
    auto now = capture();
    if (now == last) return;
    history.push_back(last);
    if (history.size() > 64) history.erase(history.begin());
    last = std::move(now);
}

void PresetManager::undo() {
    if (history.empty()) return;
    apply(history.back());
    history.pop_back();
    last = capture();
}
