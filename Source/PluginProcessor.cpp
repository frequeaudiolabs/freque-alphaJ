#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout AJProcessor::makeLayout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout L;
    for (auto& d : aj::defs()) {
        ParameterID pid{ d.id, 1 };
        if (!d.choices.empty()) { StringArray sa; for (auto& c : d.choices) sa.add(c); L.add(std::make_unique<AudioParameterChoice>(pid, d.label, sa, d.def)); }
        else L.add(std::make_unique<AudioParameterInt>(pid, d.label, 0, d.max, d.def));
    }
    L.add(std::make_unique<AudioParameterFloat>(ParameterID{ "MASTER", 1 }, "MASTER", NormalisableRange<float>(0.f, 1.f), 0.8f));
    return L;
}

AJProcessor::AJProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", makeLayout()) {
    for (auto& d : aj::defs()) prm[(size_t) d.idx] = apvts.getRawParameterValue(d.id);
    master = apvts.getRawParameterValue("MASTER");
    // 最初の音色 = HTML版の最初の値
    aj::Tone t; for (auto& d : aj::defs()) aj::putK(t.r, d.id, d.def); t.setName("J-21 Init"); fullTone = t; nameCopy = t.name();
    engine.prepare(44100);
}

void AJProcessor::prepareToPlay(double sr, int) {
    engine.prepare(sr); lastValid = false; gainSm.reset(sr, 0.02); gainSm.setCurrentAndTargetValue(master->load());
}

// ---- 音色の受け渡し
void AJProcessor::setParamsFrom(const aj::Tone& t) {
    for (auto& d : aj::defs()) {
        const int v = juce::jlimit(0, d.max, aj::getK(t.r, d.id));
        if (auto* par = apvts.getParameter(d.id)) par->setValueNotifyingHost(par->convertTo0to1((float) v));
    }
}
aj::Tone AJProcessor::currentTone() {                  // fullTone に、動かしたつまみだけを書き戻す（触っていない所は元のまま）
    aj::Tone t; { juce::SpinLock::ScopedLockType l(lock); t = fullTone; }
    for (auto& d : aj::defs()) {
        const int v = juce::roundToInt(prm[(size_t) d.idx]->load()), orig = aj::getK(t.r, d.id);
        if (juce::jlimit(0, d.max, orig) != v) aj::putK(t.r, d.id, v);
    }
    return t;
}
void AJProcessor::applyTone(const aj::Tone& t) {
    setParamsFrom(t);
    { juce::SpinLock::ScopedLockType l(lock); fullTone = t; nameCopy = t.name(); }
    if (onToneChanged) onToneChanged();
}
int AJProcessor::loadSyx(const juce::File& f) {
    juce::MemoryBlock mb; if (!f.loadFileAsData(mb)) return 0;
    auto ts = aj::parseSyx((const uint8_t*) mb.getData(), mb.getSize(), f.getFileName().toStdString());
    if (ts.empty()) return 0;
    bank = std::move(ts); bankIndex = 0; return (int) bank.size();
}
void AJProcessor::setToneName(const juce::String& n) {
    juce::SpinLock::ScopedLockType l(lock); fullTone.setName(n.toStdString()); nameCopy = fullTone.name();
}

// ---- 音を作る
void AJProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd; buf.clear();
    const int N = buf.getNumSamples(); float* L = buf.getWritePointer(0); float* R = buf.getWritePointer(1);
    aj::Params p; for (auto& d : aj::defs()) p.v[(size_t) d.idx] = juce::jlimit(0, d.max, juce::roundToInt(prm[(size_t) d.idx]->load()));
    if (!lastValid || p.v != lastParams.v) { engine.setParams(p); lastParams = p; lastValid = true; }
    int pos = 0;
    auto run = [&](int to) { if (to > pos) { engine.process(L + pos, R + pos, to - pos); pos = to; } };
    for (const auto meta : midi) {
        run(juce::jlimit(0, N, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), (double) m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isController() && m.getControllerNumber() == 64) engine.sustain(m.getControllerValue() >= 64);
        else if (m.isAllNotesOff()) engine.allNotesOff();
        else if (m.isAllSoundOff()) engine.panic();
    }
    run(N);
    gainSm.setTargetValue(master->load());
    for (int i = 0; i < N; ++i) { const float g = gainSm.getNextValue(); L[i] *= g; R[i] *= g; }
}

// ---- 保存と復元（DAWのプロジェクトに入る）
void AJProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto st = apvts.copyState(); std::unique_ptr<juce::XmlElement> xml(st.createXml());
    auto t = currentTone(); xml->setAttribute("raw", juce::Base64::toBase64(t.r.data(), 32));
    copyXmlToBinary(*xml, dest);
}
void AJProcessor::setStateInformation(const void* data, int size) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml) return;
    aj::Tone t = fullTone;
    if (xml->hasAttribute("raw")) {
        juce::MemoryOutputStream mo; juce::Base64::convertFromBase64(mo, xml->getStringAttribute("raw"));
        if (mo.getDataSize() >= 32) std::memcpy(t.r.data(), mo.getData(), 32);
    }
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    { juce::SpinLock::ScopedLockType l(lock); fullTone = t; nameCopy = t.name(); }
    if (onToneChanged) onToneChanged();
}
juce::AudioProcessorEditor* AJProcessor::createEditor() { return new AJEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AJProcessor(); }
