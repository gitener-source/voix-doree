#pragma once
#include "PluginProcessor.h"

namespace ui
{
inline const juce::Colour bg { 0xff17172c }, panelLine { 0xff3a3d55 }, field { 0xff10101f }, track { 0xff263238 },
                          gold { 0xffe8a03c }, cream { 0xfff0dcae }, ink { 0xff14142a }, lilac { 0xffc9c6e8 };
constexpr int W = 1104, H = 840, Top = 84, ColW = 132, RowH = 148, Margin = 24;
}

class VocalChainEditor : public juce::AudioProcessorEditor
{
public:
    explicit VocalChainEditor (VocalChainProcessor&);
    ~VocalChainEditor() override;
    void resized() override;
    void parentHierarchyChanged() override;

private:
    struct Content;
    std::unique_ptr<Content> content;
    bool d2dTried = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalChainEditor)
};
