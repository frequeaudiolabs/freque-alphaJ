#pragma once
#include "PluginProcessor.h"
class AJEditor : public juce::AudioProcessorEditor {
public:
    explicit AJEditor(AJProcessor&);
    ~AJEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    struct Ctl {
        const aj::PDef* d = nullptr; juce::Label label;
        std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::ComboBox> c;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
    };
    struct Group { juce::String name; juce::Colour col; juce::GroupComponent box; std::vector<Ctl*> knobs, combos; int w = 0, h = 0; };
    int flow(bool place);                              // 並べる（place=falseなら高さだけ計算）
    void refreshBank(); void refreshName(); void choose(int i);
    AJProcessor& proc; juce::LookAndFeel_V4 laf;
    std::vector<std::unique_ptr<Ctl>> ctls; std::vector<std::unique_ptr<Group>> groups;
    juce::TextEditor nameBox; juce::ComboBox bankBox;
    juce::TextButton prev{ "<" }, next{ ">" }, load{ "Load .syx" }, save{ "Save tone" }, saveBank{ "Save bank" };
    juce::Slider master; juce::Label masterLab{ {}, "MASTER" }, status;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterA;
    std::unique_ptr<juce::FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AJEditor)
};
