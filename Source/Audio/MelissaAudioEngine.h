//
//  MelissaAudioEngine.h
//  Melissa
//
//  Copyright(c) 2020 Masaki Ono
//

#pragma once

#include <deque>
#include <memory>
#include <mutex>
#include <vector>
#include "MelissaBeepGenerator.h"
#include "MelissaModelListener.h"
#include "signalsmith-stretch.h"

class MelissaDataSource;
class MelissaModel;

// 12-band graphic EQ: lowest band is a low shelf, highest band is a high
// shelf, the bands in between are peaking filters (RBJ biquads).
class MelissaEqualizer
{
public:
    MelissaEqualizer();
    void reset();
    void process(float* inBuffer, float* outBuffer);
    void setSampleRate(float sampleRate);
    void setFreq(size_t band, float freq);
    void setGain(size_t band, float gainDb);
    void setQ(size_t band, float q);

private:
    struct Band
    {
        float freq = 1000.f;
        float gainDb = 0.f;
        float q = kGraphicEqQ;
        float b0 = 1.f, b1 = 0.f, b2 = 0.f;
        float a1 = 0.f, a2 = 0.f;
        float x1[2] = { 0.f, 0.f }, x2[2] = { 0.f, 0.f };
        float y1[2] = { 0.f, 0.f }, y2[2] = { 0.f, 0.f };
        bool shouldUpdateCoefs = true;
    };

    void updateCoefs(size_t bandIndex);

    Band bands_[kNumOfGraphicEqBands];
    float sampleRate_;
};

class MelissaAudioEngine : public MelissaModelListener
{
public:
    MelissaAudioEngine();
    ~MelissaAudioEngine();
    
    void updateBuffer();
    void setOutputSampleRate(int32_t sampleRate);
    
    float getPlayingPosMSec() const;
    float getPlayingPosRatio() const;
    
    int32_t getPlayingSpeed() const { return currentSpeed_; }
    
    void render(float* bufferToRender[], size_t numOfChannels, std::vector<float>&  timeIndicesMSec, size_t bufferLength);
    
    void process();
    bool needToProcess() const;
    bool isBufferSet() const;
    
    void reset();
    void resetProcessedBuffer();
    // Re-configure the stretcher (window/interval settings changed) from the
    // current playing position, like a pitch/speed change.
    void stretchSettingsChanged();
    
    enum Status {
        kStatus_Playing,
        kStatus_RequestingForNextSong,
        kStatus_WaitingNextSongToLoad,
    };
    
    Status getStatus() const;
    void setStatus(Status status);
    
private:
    MelissaModel* model_;
    MelissaDataSource* dataSource_;
    static constexpr size_t processLength_ = 4096;
    static constexpr size_t queLength_ = 10 * processLength_ * 2 /* Stereo */;
    
    std::unique_ptr<signalsmith::stretch::SignalsmithStretch<float>> stretch_;
    double stretchInputAccumulator_ = 0.0;
    std::vector<float> stretchInL_, stretchInR_, stretchOutL_, stretchOutR_;
    
    PlaybackStatus playbackStatus_;
    PlaybackMode playbackMode_;
    
    int32_t originalSampleRate_;
    size_t originalBufferLength_;
    
    std::deque<float> processedBufferQue_;
    std::deque<float> timeQue_;
    int32_t outputSampleRate_;
    
    class SampleIndexStretcher;
    std::unique_ptr<SampleIndexStretcher> sampleIndexStretcher_;
    
    size_t aIndex_, bIndex_, processStartIndex_;
    size_t readIndex_; // from buffer_
    float playingPosMSec_;
    
    int32_t speed_;
    float   processingSpeed_;
    float   semitone_;
    float   volume_;
    
    bool needToReset_;
    bool loop_;
    bool shouldProcess_;
    std::mutex mutex_;
    
#if defined(ENABLE_SPEED_TRAINING)
    int32_t count_;
    SpeedMode speedMode_;
    int32_t speedIncStart_;
    int32_t speedIncPer_;
    int32_t speedIncValue_;
    int32_t speedIncGoal_;
#endif
    int32_t currentSpeed_;
    
    float volumeBalance_;
    OutputMode outputMode_;
    
    bool eqSwitch_;
    std::unique_ptr<MelissaEqualizer> eq_;
    
    PlayPart playPart_;
    
    Status status_;
    
    MelissaBeepGenerator beepGen_;
    bool enableCountIn_;
    float previousRenderedPosMSec_;
    size_t countInSampleIndex_;
    bool forcePreCountOn_;
    
    // MelissaModelListener
    void playbackStatusChanged(PlaybackStatus status) override;
    void playbackModeChanged(PlaybackMode mode) override;
    void musicVolumeChanged(float volume) override;
    void pitchChanged(float semitone) override;
    void speedChanged(int speed) override;
#if defined(ENABLE_SPEED_TRAINING)
    void speedModeChanged(SpeedMode mode) override;
    void speedIncStartChanged(int speedIncStart) override;
    void speedIncValueChanged(int speedIncValue) override;
    void speedIncPerChanged(int speedIncPer) override;
    void speedIncGoalChanged(int speedIncGoal) override;
#endif
    void loopPosChanged(float aTimeMSec, float aRatio, float bTimeMSec, float bRatio) override;
    void playingPosChanged(float time, float ratio) override;
    void musicMetronomeBalanceChanged(float balance) override;
    void outputModeChanged(OutputMode outputMode) override;
    void eqSwitchChanged(bool on) override;
    void eqFreqChanged(size_t band, float freq) override;
    void eqGainChanged(size_t band, float gain) override;
    void eqQChanged(size_t band, float q) override;
    void playPartChanged(PlayPart playPart) override;
    void preCountSwitchChanged(bool preCountSwitch) override;
    
    void updateLoopParameters();
    void setupPreCountIfNeeded();
};
