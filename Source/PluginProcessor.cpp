#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout DragonProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto f = [&l](const char* id, const char* name, float lo, float hi, float def, float step = 1.0f) {
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, U(name),
              juce::NormalisableRange<float>(lo, hi, step), def));
    };
    auto b = [&l](const char* id, const char* name, bool def) {
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, U(name), def));
    };
    b("power","Encendido",true);
    f("position","Posición 3D",0,100,50); f("depth","Depth",0,100,50);
    b("front","Frente",false); b("back","Atrás",false);
    juce::StringArray dist { "Cerca", "Medio", "Lejos" };
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "distance", 1 }, "Distancia", dist, 1));
    f("pan","Posición L/R",-100,100,0); f("width","Width",0,200,100); b("monoSafe","Mono seguro",true);
    f("air","Air",0,100,50); f("body","Body",0,100,50); f("sat","Densidad",0,100,0);
    f("presence","Presencia",0,100,50); f("separation","Separación",0,100,0);
    b("ambOn","Ambiente On",true); f("level","Ambiente Nivel",0,100,25);
    juce::StringArray rooms { "Room", "Studio", "Hall", "Plate", "Ambient" };
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "roomType", 1 }, "Tipo de ambiente", rooms, 1));
    f("size","Tamaño",0,100,30); f("time","Tiempo",0.2f,10,0.8f,0.1f); f("diffusion","Difusión",0,100,60);
    f("ambWidth","Anchura ambiente",0,100,80); f("preDelay","Pre Delay",0,120,20);
    b("posOn","Posición On",true); b("widthOn","Width On",true); b("airOn","Air On",true);
    b("bodyOn","Body On",true); b("stereoOn","Stereo Depth On",true);
    f("outGain","Output Gain",-60,12,0,0.1f);
    return l;
}

DragonProcessor::DragonProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "DragonToBack", layout()), presets(apvts) {
    startTimerHz(20);
}

bool DragonProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo();
    return (in == mono && (out == mono || out == st)) || (in == st && out == st);
}

dt::Settings DragonProcessor::read() {
    auto v = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    auto pc = [&v](const char* id) { return v(id) * 0.01f; };
    dt::Settings s;
    s.power = v("power") > 0.5f; s.front = v("front") > 0.5f; s.back = v("back") > 0.5f;
    s.ambOn = v("ambOn") > 0.5f; s.monoSafe = v("monoSafe") > 0.5f; s.distance = (int) v("distance");
    s.posOn = v("posOn") > 0.5f; s.widthOn = v("widthOn") > 0.5f; s.airOn = v("airOn") > 0.5f;
    s.bodyOn = v("bodyOn") > 0.5f; s.stereoOn = v("stereoOn") > 0.5f;
    s.position = pc("position"); s.depth = pc("depth"); s.pan = pc("pan"); s.width = pc("width");
    s.air = pc("air"); s.body = pc("body"); s.sat = pc("sat"); s.presence = pc("presence");
    s.separation = pc("separation"); s.level = pc("level"); s.outGain = v("outGain");
    // Cada tipo de ambiente ajusta graves/agudos, amortiguación y reflexiones tempranas.
    struct Type { float damp, early, lo, hi; };
    static const Type types[5] = { {0.55f,0.6f,150,8000}, {0.45f,0.45f,200,9000}, {0.4f,0.3f,180,8500},
                                   {0.3f,0.15f,250,12000}, {0.35f,0.1f,250,10000} };
    const auto& t = types[juce::jlimit(0, 4, (int) v("roomType"))];
    s.verb = { pc("size"), v("time"), t.damp, v("preDelay"), pc("ambWidth"), t.early, t.lo, t.hi, 0, pc("diffusion") };
    return s;
}

void DragonProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples(), nIn = getTotalNumInputChannels(), nOut = getTotalNumOutputChannels();
    if (n == 0 || nIn == 0) return;
    auto s = read();
    float* L = buf.getWritePointer(0);
    float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
    const float slow = dt::msCoef(400.0f, (float) rate);
    float peak[2] {}, inPeak[2] {}, inSq[2] {}, outSq[2] {};
    for (int i = 0; i < n; ++i) {
        float l = L[i], r = (nIn > 1 && R != nullptr) ? R[i] : l;
        inPeak[0] = juce::jmax(inPeak[0], std::abs(l)); inPeak[1] = juce::jmax(inPeak[1], std::abs(r));
        inSq[0] += l * l; inSq[1] += r * r;
        inSlow = slow * inSlow + (1 - slow) * (l * l + r * r);
        s.abGain = 1.0f;   // Comparar con nivel aproximado igualado (máximo ±9 dB).
        if (comparing.load() && outSlow > 1.0e-8f && inSlow > 1.0e-8f)
            s.abGain = juce::jlimit(0.355f, 2.82f, refRatio / std::sqrt(outSlow / inSlow));
        engine.process(l, r, s);
        outSlow = slow * outSlow + (1 - slow) * (l * l + r * r) / (s.abGain * s.abGain);
        if (R != nullptr && nOut > 1) { L[i] = l; R[i] = r; }
        else { l = r = 0.5f * (l + r); L[i] = l; }
        peak[0] = juce::jmax(peak[0], std::abs(l)); peak[1] = juce::jmax(peak[1], std::abs(r));
        outSq[0] += l * l; outSq[1] += r * r;
    }
    if (! comparing.load() && inSlow > 1.0e-6f) refRatio = std::sqrt(outSlow / inSlow);
    for (int c = 0; c < 2; ++c) {
        input.peak[c] = juce::jmax(input.peak[c].load(), inPeak[c]); input.rms[c] = std::sqrt(inSq[c] / (float) n);
        output.peak[c] = juce::jmax(output.peak[c].load(), peak[c]); output.rms[c] = std::sqrt(outSq[c] / (float) n);
    }
    if (juce::jmax(inPeak[0], inPeak[1]) >= 0.999f) input.clip = true;
    if (juce::jmax(peak[0], peak[1]) >= 0.98f) output.clip = true;
}

void DragonProcessor::toggleCompare() {
    if (comparing.load()) { endCompare(); return; }
    modified = presets.capture();
    comparing = true;
    presets.revert();           // A = preset tal como se cargó o guardó
}

void DragonProcessor::endCompare() {
    if (! comparing.load()) return;
    presets.apply(modified);    // B = tus cambios
    comparing = false;
}

void DragonProcessor::getStateInformation(juce::MemoryBlock& out) {
    endCompare();
    auto tree = apvts.copyState();
    tree.setProperty("preset", presets.current, nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary(*xml, out);
}

void DragonProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) {
            comparing = false;
            auto tree = juce::ValueTree::fromXml(*xml);
            presets.current = tree.getProperty("preset", presets.current).toString();
            apvts.replaceState(tree);
            presets.markSaved();
        }
}

juce::AudioProcessorEditor* DragonProcessor::createEditor() { return new DragonEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DragonProcessor(); }
