//
//  MelissaWaveformMouseEventComponent.h
//  Melissa
//
//  Copyright(c) 2020 Masaki Ono
//

#pragma once

#include <vector>
#include "../JuceLibraryCode/JuceHeader.h"

class MelissaWaveformMouseEventListener
{
public:
    virtual ~MelissaWaveformMouseEventListener() {}
    
    virtual void mouseDown(float xRatio, bool isLeft = true) {};
    virtual void mouseUp(float xRatio) {};
    virtual void mouseMove(float xRatio) {}
    virtual void mouseDrag(float xRatio) {}
    virtual void mouseEnter(float xRatio) {}
    virtual void mouseExit(float xRatio) {}
    virtual void mouseWheel(float /*deltaX*/, float /*deltaY*/, bool /*shiftDown*/, float /*xRatio*/) {}
    virtual void mouseMagnify(float /*scaleFactor*/, float /*xRatio*/) {}
};

class MelissaWaveformMouseEventComponent : public juce::Component
{
public:
    MelissaWaveformMouseEventComponent() {}
    
    void addListener(MelissaWaveformMouseEventListener* listener);
    void removeListener(MelissaWaveformMouseEventListener* listener);

    // Visible range of the song (ratios). Mouse x is converted to a song
    // ratio before being delivered to listeners.
    void setViewRange(float startRatio, float spanRatio)
    {
        viewStartRatio_ = startRatio;
        viewSpanRatio_ = spanRatio;
    }
    
    // Component
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    void mouseMagnify(const juce::MouseEvent& event, float scaleFactor) override;
    
private:
    float toSongRatio(float xRatio) const
    {
        const float r = viewStartRatio_ + xRatio * viewSpanRatio_;
        return r < 0.f ? 0.f : (r > 1.f ? 1.f : r);
    }
    float viewStartRatio_ = 0.f;
    float viewSpanRatio_ = 1.f;
    std::vector<MelissaWaveformMouseEventListener*> listeners_;
};
