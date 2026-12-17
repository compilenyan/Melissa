//
//  MelissaWaveformControlComponent.h
//  Melissa
//
//  Copyright(c) 2020 Masaki Ono
//

#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "MelissaDataSource.h"
#include "MelissaLabel.h"
#include "MelissaLoopRangeComponent.h"
#include "MelissaMarkerListener.h"
#include "MelissaModel.h"
#include "MelissaWaveformMouseEventComponent.h"

class MelissaWaveformControlComponent : public juce::Component,
                                        public MelissaDataSourceListener,
                                        public MelissaWaveformMouseEventListener
{
public:
    MelissaWaveformControlComponent();
    virtual ~MelissaWaveformControlComponent();
    
    void resized() override;
    
    void setPlayPosition(float ratio);

    // Waveform zoom (g: out / h: in). The visible range follows the
    // playing position when it leaves the view.
    void zoomInImpl();
    void zoomOutImpl();
    static void zoomIn()  { if (activeInstance_ != nullptr) activeInstance_->zoomInImpl(); }
    static void zoomOut() { if (activeInstance_ != nullptr) activeInstance_->zoomOutImpl(); }
    void showTimeTooltip(float posRatio);
    void hideTimeTooltip();
    void setMarkerListener(MelissaMarkerListener* listener) { listener_ = listener; }
    std::function<void(float, float)> onViewRangeChanged_;
    
    // MelissaDataSourceListener
    void songChanged(const juce::String& filePath, size_t bufferLength, int32_t sampleRate) override;
    void markerUpdated() override;
    
    // MelissaWaveformMouseEventListener
    void mouseDown(float xRatio, bool isLeft) override;
    void mouseDrag(float xRatio) override;
    void mouseWheel(float deltaX, float deltaY, bool shiftDown, float xRatio) override;
    void mouseMagnify(float scaleFactor, float xRatio) override;
    
private:
    static MelissaWaveformControlComponent* activeInstance_;
    float viewStartRatio_ = 0.f;
    float viewSpanRatio_ = 1.f;
    float playingPosRatio_ = 0.f;
    // When the user scrolls the zoomed view manually, stop following the
    // playing position until the next seek / zoom / song change.
    bool followPlaying_ = true;
    // Playback state at the previous setPlayPosition() tick, used to tell
    // a seek while paused apart from manual scrolling while paused.
    bool wasPlaying_ = false;
    void applyViewRange();
    void scrollViewBy(float deltaRatio);
    void zoomAround(float xRatio, float spanFactor);
    float ratioToViewX(float ratio) const
    {
        return (ratio - viewStartRatio_) / viewSpanRatio_;
    }

    class WaveformView;
    std::unique_ptr<WaveformView> waveformView_;
    
    class Marker;
    std::unique_ptr<Component> markerBaseComponent_;
    std::vector<std::unique_ptr<Marker>> markers_;
    void arrangeMarkers() const;
    
    std::unique_ptr<MelissaLoopRangeComponent> loopRangeComponent_;
    std::unique_ptr<MelissaWaveformMouseEventComponent> mouseEventComponent_;
    
    std::vector<std::unique_ptr<juce::Label>> timeLabels_;
    void arrangeTimeLabels() const;
    
    std::unique_ptr<juce::Label> posTooltip_;
    float timeSec_;
    
    MelissaMarkerListener* listener_;
};
