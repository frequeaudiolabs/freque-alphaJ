#pragma once
#include <atomic>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "AlphaJEngine.h"
#include "Syx.h"

class AJProcessor : public juce::AudioProcessor {
public:
    AJProcessor();
    ~AJProcessor() override = default;
    const juce::String getName() const override { return "Freque-alphaJ"; }
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // ---- 画面（メッセージスレッド）から使う
    juce::AudioProcessorValueTreeState apvts;
    std::vector<aj::Tone> bank;                        // 読み込んだ音色の一覧
    int bankIndex = -1;
    int loadSyx(const juce::File& f);                  // 読めた音数（0なら失敗）
    void applyTone(const aj::Tone& t);                 // 音色をまるごと切り替える
    void setToneName(const juce::String& n);
    aj::Tone currentTone();                            // いまのつまみの状態を音色として取り出す
    juce::String currentName() const { juce::SpinLock::ScopedLockType l(lock); return juce::String(nameCopy); }
    std::function<void()> onToneChanged;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    void setParamsFrom(const aj::Tone& t);

    aj::Engine engine; aj::Params lastParams; bool lastValid = false;
    aj::Tone fullTone = aj::blankTone(); std::string nameCopy = "J-21 Init";
    mutable juce::SpinLock lock;
    std::array<std::atomic<float>*, aj::NPARAM> prm{};
    std::atomic<float>* master = nullptr;
    juce::SmoothedValue<float> gainSm;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AJProcessor)
};
