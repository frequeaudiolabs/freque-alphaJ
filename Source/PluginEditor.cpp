#include "PluginEditor.h"
// 日本語の文字列は、必ず U8("…") で包む（包まないと JUCE が UTF-8 として読まず、文字化けする）
static inline juce::String U8(const char* s) { return juce::String::fromUTF8(s); }

namespace { constexpr int kCell = 66, kKnobH = 80, kComboH = 46, kPad = 10, kHead = 22, kCols = 4, kTop = 64, kWidth = 4 * (4 * kCell + 2 * kPad + 8) + 24; }

AJEditor::AJEditor(AJProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&laf);
    laf.setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xff161616));
    const juce::Colour accent(0xfff0a030);
    laf.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2a2a));
    std::map<juce::String, Group*> byName;
    auto colourOf = [](const juce::String& g) { return g == "LFO" ? juce::Colour(0xff2fb7c9) : g == "DCO" ? juce::Colour(0xfff0a030) : g == "VCF" ? juce::Colour(0xffe8392b) : g == "ENV" ? juce::Colour(0xff8bc34a) : juce::Colour(0xffa98bff); };
    for (auto& d : aj::defs()) {
        if (!byName.count(d.group)) {
            auto g = std::make_unique<Group>(); g->name = d.group; g->col = colourOf(d.group); g->box.setText(d.group);
            g->box.setColour(juce::GroupComponent::outlineColourId, g->col.withAlpha(0.6f)); g->box.setColour(juce::GroupComponent::textColourId, g->col);
            addAndMakeVisible(g->box); byName[d.group] = g.get(); groups.push_back(std::move(g));
        }
        auto* g = byName[d.group];
        auto c = std::make_unique<Ctl>(); c->d = &d; c->label.setText(d.label, juce::dontSendNotification);
        c->label.setJustificationType(juce::Justification::centred); c->label.setFont(juce::FontOptions(10.5f)); addAndMakeVisible(c->label);
        if (d.choices.empty()) {
            c->s = std::make_unique<juce::Slider>(juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow);
            c->s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 46, 14); c->s->setNumDecimalPlacesToDisplay(0);
            c->s->setColour(juce::Slider::rotarySliderFillColourId, g->col); c->s->setColour(juce::Slider::thumbColourId, g->col);
            addAndMakeVisible(*c->s); c->sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, d.id, *c->s); g->knobs.push_back(c.get());
        } else {
            c->c = std::make_unique<juce::ComboBox>(); for (size_t i = 0; i < d.choices.size(); ++i) c->c->addItem(d.choices[i], (int) i + 1);
            addAndMakeVisible(*c->c); c->ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, d.id, *c->c); g->combos.push_back(c.get());
        }
        ctls.push_back(std::move(c));
    }
    for (auto& g : groups) {
        const int rows = ((int) g->knobs.size() + kCols - 1) / kCols, crow = ((int) g->combos.size() + 1) / 2;
        g->w = kCols * kCell + 2 * kPad; g->h = kHead + rows * kKnobH + crow * kComboH + kPad;
    }
    nameBox.setInputRestrictions(10, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -"); nameBox.setFont(juce::FontOptions(18.f)); nameBox.setColour(juce::TextEditor::textColourId, accent);
    nameBox.onTextChange = [this] { proc.setToneName(nameBox.getText()); };
    for (auto* c : std::initializer_list<juce::Component*>{ &nameBox, &bankBox, &prev, &next, &load, &save, &saveBank, &master, &masterLab, &status }) addAndMakeVisible(c);
    master.setSliderStyle(juce::Slider::LinearHorizontal); master.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    masterA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "MASTER", master);
    status.setFont(juce::FontOptions(11.f)); status.setColour(juce::Label::textColourId, juce::Colours::grey);
    bankBox.onChange = [this] { choose(bankBox.getSelectedItemIndex()); };
    prev.onClick = [this] { if (!proc.bank.empty()) choose((proc.bankIndex + (int) proc.bank.size() - 1) % (int) proc.bank.size()); };
    next.onClick = [this] { if (!proc.bank.empty()) choose((proc.bankIndex + 1) % (int) proc.bank.size()); };
    load.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser>(U8("alpha Juno / JUNE-21 の .syx を選ぶ"), juce::File(), "*.syx;*.SYX");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (!f.existsAsFile()) return;
            const int n = proc.loadSyx(f);
            if (!n) { status.setText(U8("音色が見つかりませんでした（alpha Juno の syx か、FM-1 の AJ6 形式を選んでください）"), juce::dontSendNotification); return; }
            refreshBank(); status.setText(juce::String(n) + U8(" 音を読み込みました"), juce::dontSendNotification); choose(0);
        });
    };
    save.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser>(U8("いまの音を .syx で保存"), juce::File(proc.currentName().trim() + ".syx"), "*.syx");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (f == juce::File()) return;
            auto bytes = aj::buildApr(proc.currentTone()); f.withFileExtension("syx").replaceWithData(bytes.data(), bytes.size()); status.setText(U8("保存しました"), juce::dontSendNotification);
        });
    };
    saveBank.onClick = [this] {
        if (proc.bank.empty()) { status.setText(U8("音色の一覧がありません（先に Load .syx で読み込んでください）"), juce::dontSendNotification); return; }
        chooser = std::make_unique<juce::FileChooser>(U8("音色の一覧をまとめて .syx で保存"), juce::File("bank.syx"), "*.syx");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (f == juce::File()) return;
            auto tones = proc.bank; if (proc.bankIndex >= 0 && proc.bankIndex < (int) tones.size()) tones[(size_t) proc.bankIndex] = proc.currentTone();
            auto bytes = aj::buildSyx(tones); f.withFileExtension("syx").replaceWithData(bytes.data(), bytes.size()); status.setText(juce::String((int) tones.size()) + U8(" 音を保存しました"), juce::dontSendNotification);
        });
    };
    proc.onToneChanged = [this] { refreshName(); };
    refreshBank(); refreshName();
    setSize(kWidth, kTop + 12 + flow(false) + 16);
}
AJEditor::~AJEditor() { proc.onToneChanged = nullptr; setLookAndFeel(nullptr); }
void AJEditor::refreshBank() {
    bankBox.clear(juce::dontSendNotification);
    for (size_t i = 0; i < proc.bank.size(); ++i) bankBox.addItem(juce::String((int) (i >> 3) + 1) + juce::String((int) (i & 7) + 1) + "  " + proc.bank[i].name(), (int) i + 1);
    if (proc.bankIndex >= 0) bankBox.setSelectedItemIndex(proc.bankIndex, juce::dontSendNotification);
}
void AJEditor::refreshName() { nameBox.setText(proc.currentName(), false); if (proc.bankIndex >= 0 && proc.bankIndex < (int) proc.bank.size()) bankBox.setSelectedItemIndex(proc.bankIndex, juce::dontSendNotification); }
void AJEditor::choose(int i) { if (i < 0 || i >= (int) proc.bank.size()) return; proc.bankIndex = i; proc.applyTone(proc.bank[(size_t) i]); }
void AJEditor::paint(juce::Graphics& g) { g.fillAll(juce::Colour(0xff161616)); g.setColour(juce::Colour(0xfff0a030)); g.fillRect(0, 0, getWidth(), 4); }
int AJEditor::flow(bool place) {
    // 4つの列に並べる: [LFO + VCA/CHORUS] [DCO] [VCF] [ENV]
    const std::vector<std::vector<int>> cols = { { 0, 4 }, { 1 }, { 2 }, { 3 } };
    int x = 10, tallest = 0;
    for (auto& col : cols) {
        int y = 0;
        for (int gi : col) {
            if (gi >= (int) groups.size()) continue;
            auto& g = groups[(size_t) gi];
            if (place) {
                const int top = kTop + 12 + y; g->box.setBounds(x, top, g->w, g->h);
                int cx = x + kPad, cy = top + kHead;
                for (size_t i = 0; i < g->knobs.size(); ++i) {
                    const int c = (int) i % kCols, r = (int) i / kCols; auto* k = g->knobs[i]; const int bx = cx + c * kCell, by = cy + r * kKnobH;
                    k->label.setBounds(bx, by, kCell, 12); k->s->setBounds(bx + 2, by + 12, kCell - 4, kKnobH - 14);
                }
                cy += ((int) g->knobs.size() + kCols - 1) / kCols * kKnobH;
                for (size_t i = 0; i < g->combos.size(); ++i) {
                    auto* k = g->combos[i]; const int bx = cx + ((int) i % 2) * (2 * kCell), by = cy + ((int) i / 2) * kComboH;
                    k->label.setBounds(bx, by, 2 * kCell - 4, 12); k->c->setBounds(bx, by + 14, 2 * kCell - 4, 24);
                }
            }
            y += g->h + 8;
        }
        tallest = std::max(tallest, y - 8); x += 4 * kCell + 2 * kPad + 8;
    }
    return tallest;
}
void AJEditor::resized() {
    auto r = getLocalBounds().reduced(10); r.removeFromTop(4);
    auto top = r.removeFromTop(kTop - 14);
    nameBox.setBounds(top.removeFromLeft(200).withHeight(30)); top.removeFromLeft(6);
    prev.setBounds(top.removeFromLeft(30).withHeight(30)); bankBox.setBounds(top.removeFromLeft(240).withHeight(30)); next.setBounds(top.removeFromLeft(30).withHeight(30)); top.removeFromLeft(8);
    load.setBounds(top.removeFromLeft(90).withHeight(30)); top.removeFromLeft(4); save.setBounds(top.removeFromLeft(90).withHeight(30)); top.removeFromLeft(4); saveBank.setBounds(top.removeFromLeft(90).withHeight(30)); top.removeFromLeft(14);
    masterLab.setBounds(top.removeFromLeft(60).withHeight(30)); master.setBounds(top.removeFromLeft(130).withHeight(30));
    status.setBounds(10, kTop - 6, getWidth() - 20, 14);
    flow(true);
}
