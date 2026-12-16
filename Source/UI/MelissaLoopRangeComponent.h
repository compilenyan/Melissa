//
//  MelissaLoopRangeComponent.h
//  Melissa
//
//  Copyright(c) 2020 Masaki Ono
//

#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "MelissaLookAndFeel.h"
#include "MelissaModel.h"
#include "MelissaModelListener.h"
#include "MelissaUISettings.h"
#include "MelissaWaveformMouseEventComponent.h"

class MelissaLoopRangeComponent : public juce::Component,
                                  public MelissaModelListener,
                                  public MelissaWaveformMouseEventListener
{
public:
    MelissaLoopRangeComponent();

    void setViewRange(float startRatio, float spanRatio)
    {
        viewStartRatio_ = startRatio;
        viewSpanRatio_ = spanRatio;
        repaint();
    }

private:
    // Component
    void paint(juce::Graphics& g) override;
    
    // MelissaModelListener
    void loopPosChanged(float aTimeMSec, float aRatio, float bTimeMSec, float bRatio) override;
    
    // MelissaWaveformMouseEventListener
    void mouseDown(float xRatio, bool isLeft = true) override;
    void mouseUp(float xRatio) override;
    void mouseMove(float xRatio) override;
    void mouseDrag(float xRatio) override;
    
    juce::Rectangle<float> getLoopStartEdgeRect() const;
    juce::Rectangle<float> getLoopEndEdgeRect() const;
    
    MelissaModel* model_;
    float aRatio_, bRatio_;
    float viewStartRatio_ = 0.f;
    float viewSpanRatio_ = 1.f;
    float ratioToX(float ratio) const { return (ratio - viewStartRatio_) / viewSpanRatio_ * getWidth(); }
    float mouseClickXRatio_;
    bool mouseOnLoopStartEdge_, mouseOnLoopEndEdge_;
    bool draggingLoopStart_;
    
    enum MouseStatus
    {
        kMouseStatus_None,
        kMouseStatus_Range,
        kMouseStatus_DraggingStart,
        kMouseStatus_DraggingEnd,
    };
    MouseStatus mouseStatus_;
};
