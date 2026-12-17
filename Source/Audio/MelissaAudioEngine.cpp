//
//  MelissaAudioEngine.cpp
//  Melissa
//
//  Copyright(c) 2020 Masaki Ono
//

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits.h>
#include <sstream>
#include "MelissaAudioEngine.h"
#include "MelissaDataSource.h"
#include "MelissaModel.h"
#include "MelissaUtility.h"

using std::make_unique;

class MelissaAudioEngine::SampleIndexStretcher
{
public:
    SampleIndexStretcher() :
    readIndex_(0.f),
    speed_(1.f)
    {
    }
    
    void reset()
    {
        std::lock_guard<std::mutex> lock(queMutex_);
        readIndex_ = 0;
        que_.clear();
    }
    
    void setSpeed(float speed)
    {
        std::lock_guard<std::mutex> lock(queMutex_);
        speed_ = speed;
        readIndex_ = 0;
        que_.clear();
    }
    
    void putSampleIndex(size_t sampleIndex)
    {
        std::lock_guard<std::mutex> lock(queMutex_);
        que_.push_back(sampleIndex);
    }
    
    bool isStretchedSampleIndicesPrepared(size_t length) //const
    {
        assert(0.f <= readIndex_);
        prevReadIndex_ = readIndex_;
        prevSpeed_ = speed_;
        prevLength_ = length;
        prevQueSize_ = que_.size();
        return (readIndex_ + length * speed_) < que_.size();
    }
    
    float getNextSampleIndex()
    {
        return que_[static_cast<size_t>(readIndex_)];
    }
    
    void getStretchedSampleIndices(size_t length, std::deque<float>& stretchedSampleIndex)
    {
        std::lock_guard<std::mutex> lock(queMutex_);

        stretchedSampleIndex.clear();
        
        for (size_t index = 0; index < length; ++index)
        {
            stretchedSampleIndex.push_back(que_[static_cast<size_t>(readIndex_)]);
            readIndex_ += speed_;
        }
        
        const int numOfSamplesToDelete = static_cast<int>(readIndex_) - 1;
        if (0 < numOfSamplesToDelete)
        {
            que_.erase(que_.begin(), que_.begin() + numOfSamplesToDelete);
            readIndex_ -= numOfSamplesToDelete;
        }
    }
    
private:
    std::mutex queMutex_;
    std::deque<size_t> que_;
    float readIndex_;
    float speed_;

    float prevReadIndex_;
    float prevSpeed_;
    size_t prevLength_;
    size_t prevQueSize_;
};


MelissaEqualizer::MelissaEqualizer() :
sampleRate_(48000.f)
{
    for (size_t band = 0; band < kNumOfGraphicEqBands; ++band)
    {
        bands_[band].freq = graphicEqFreqs[band];
        bands_[band].gainDb = 0.f;
        bands_[band].q = kGraphicEqQ;
    }
    reset();
}

void MelissaEqualizer::reset()
{
    for (auto& band : bands_)
    {
        band.x1[0] = band.x1[1] = band.x2[0] = band.x2[1] = 0.f;
        band.y1[0] = band.y1[1] = band.y2[0] = band.y2[1] = 0.f;
    }
}

void MelissaEqualizer::updateCoefs(size_t bandIndex)
{
    auto& band = bands_[bandIndex];

    const float maxFreq = sampleRate_ * 0.45f;
    const float freq = (band.freq < 10.f) ? 10.f : ((maxFreq < band.freq) ? maxFreq : band.freq);
    const float omega = 2.f * static_cast<float>(M_PI) * freq / sampleRate_;
    const float cosOmega = cosf(omega);
    const float sinOmega = sinf(omega);
    const float A = powf(10.f, band.gainDb / 40.f);

    float b0, b1, b2, a0, a1, a2;

    if (bandIndex == 0)
    {
        // Low shelf (S = 1)
        const float alpha = sinOmega * 0.5f * sqrtf(2.f);
        const float twoSqrtAAlpha = 2.f * sqrtf(A) * alpha;
        b0 = A * ((A + 1.f) - (A - 1.f) * cosOmega + twoSqrtAAlpha);
        b1 = 2.f * A * ((A - 1.f) - (A + 1.f) * cosOmega);
        b2 = A * ((A + 1.f) - (A - 1.f) * cosOmega - twoSqrtAAlpha);
        a0 = (A + 1.f) + (A - 1.f) * cosOmega + twoSqrtAAlpha;
        a1 = -2.f * ((A - 1.f) + (A + 1.f) * cosOmega);
        a2 = (A + 1.f) + (A - 1.f) * cosOmega - twoSqrtAAlpha;
    }
    else if (bandIndex == kNumOfGraphicEqBands - 1)
    {
        // High shelf (S = 1)
        const float alpha = sinOmega * 0.5f * sqrtf(2.f);
        const float twoSqrtAAlpha = 2.f * sqrtf(A) * alpha;
        b0 = A * ((A + 1.f) + (A - 1.f) * cosOmega + twoSqrtAAlpha);
        b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * cosOmega);
        b2 = A * ((A + 1.f) + (A - 1.f) * cosOmega - twoSqrtAAlpha);
        a0 = (A + 1.f) - (A - 1.f) * cosOmega + twoSqrtAAlpha;
        a1 = 2.f * ((A - 1.f) - (A + 1.f) * cosOmega);
        a2 = (A + 1.f) - (A - 1.f) * cosOmega - twoSqrtAAlpha;
    }
    else
    {
        // Peaking
        const float alpha = sinOmega / (2.f * band.q);
        b0 = 1.f + alpha * A;
        b1 = -2.f * cosOmega;
        b2 = 1.f - alpha * A;
        a0 = 1.f + alpha / A;
        a1 = -2.f * cosOmega;
        a2 = 1.f - alpha / A;
    }

    band.b0 = b0 / a0;
    band.b1 = b1 / a0;
    band.b2 = b2 / a0;
    band.a1 = a1 / a0;
    band.a2 = a2 / a0;
    band.shouldUpdateCoefs = false;
}

void MelissaEqualizer::process(float* inBuffer, float* outBuffer)
{
    float signal[2] = { inBuffer[0], inBuffer[1] };

    for (size_t bandIndex = 0; bandIndex < kNumOfGraphicEqBands; ++bandIndex)
    {
        auto& band = bands_[bandIndex];
        if (band.shouldUpdateCoefs) updateCoefs(bandIndex);

        for (size_t ch = 0; ch < 2; ++ch)
        {
            const float in = signal[ch];
            const float out = band.b0 * in + band.b1 * band.x1[ch] + band.b2 * band.x2[ch]
                            - band.a1 * band.y1[ch] - band.a2 * band.y2[ch];
            band.x2[ch] = band.x1[ch];
            band.x1[ch] = in;
            band.y2[ch] = band.y1[ch];
            band.y1[ch] = out;
            signal[ch] = out;
        }
    }

    // Light soft clipping after the EQ so large boosts do not clip harshly.
    for (size_t ch = 0; ch < 2; ++ch)
    {
        const float x = signal[ch];
        const float ax = std::abs(x);
        if (ax > 0.8f)
        {
            const float sign = (x < 0.f) ? -1.f : 1.f;
            signal[ch] = sign * (0.8f + 0.2f * std::tanh((ax - 0.8f) / 0.2f));
        }
    }

    outBuffer[0] = signal[0];
    outBuffer[1] = signal[1];
}

void MelissaEqualizer::setSampleRate(float sampleRate)
{
    sampleRate_ = sampleRate;
    for (auto& band : bands_) band.shouldUpdateCoefs = true;
}

void MelissaEqualizer::setFreq(size_t band, float freq)
{
    if (band >= kNumOfGraphicEqBands) return;
    bands_[band].freq = freq;
    bands_[band].shouldUpdateCoefs = true;
}

void MelissaEqualizer::setGain(size_t band, float gainDb)
{
    if (band >= kNumOfGraphicEqBands) return;
    bands_[band].gainDb = gainDb;
    bands_[band].shouldUpdateCoefs = true;
}

void MelissaEqualizer::setQ(size_t band, float q)
{
    if (band >= kNumOfGraphicEqBands) return;
    bands_[band].q = q;
    bands_[band].shouldUpdateCoefs = true;
}

MelissaAudioEngine::MelissaAudioEngine() :
model_(MelissaModel::getInstance()), dataSource_(MelissaDataSource::getInstance()), stretch_(make_unique<signalsmith::stretch::SignalsmithStretch<float>>()), playbackStatus_(kPlaybackStatus_Stop), playbackMode_(kPlaybackMode_LoopOneSong), originalSampleRate_(48000), originalBufferLength_(0), outputSampleRate_(48000),
aIndex_(0), bIndex_(0), processStartIndex_(0), readIndex_(0), playingPosMSec_(0.f), speed_(100), processingSpeed_(1.f), semitone_(0), volume_(1.f), needToReset_(true), loop_(true), shouldProcess_(true),
#if defined(ENABLE_SPEED_TRAINING)
count_(0), speedMode_(kSpeedMode_Basic), speedIncStart_(100), speedIncPer_(10), speedIncValue_(1), speedIncGoal_(100),
#endif
currentSpeed_(100), volumeBalance_(0.5f), eqSwitch_(false), playPart_(kPlayPart_All), enableCountIn_(false), previousRenderedPosMSec_(0.f), countInSampleIndex_(0), forcePreCountOn_(false)
{
    sampleIndexStretcher_ = std::make_unique<SampleIndexStretcher>();
    eq_ = std::make_unique<MelissaEqualizer>();
}

MelissaAudioEngine::~MelissaAudioEngine() {}

void MelissaAudioEngine::updateBuffer()
{
    reset();
    
    originalSampleRate_ = dataSource_->getSampleRate();
    originalBufferLength_ = dataSource_->getBufferLength();
    
    processStartIndex_ = 0;
    
    model_->setLoopPosRatio(0.f, 1.f);
    model_->setPitch(0);
    model_->setSpeed(100);
   
    needToReset_ = true;
}

void MelissaAudioEngine::setOutputSampleRate(int32_t sampleRate)
{
    if (outputSampleRate_ == sampleRate) return;
    
    outputSampleRate_ = sampleRate;
    eq_->setSampleRate(sampleRate);
    beepGen_.setOutputSampleRate(sampleRate);
    needToReset_ = true;
}

float MelissaAudioEngine::getPlayingPosMSec() const
{
    return playingPosMSec_;
}

float MelissaAudioEngine::getPlayingPosRatio() const
{
    return static_cast<float>(getPlayingPosMSec()) / 1000.f / (static_cast<float>(originalBufferLength_) / originalSampleRate_);
}

void MelissaAudioEngine::render(float* bufferToRender[], size_t numOfChannels, std::vector<float>& timeIndicesMSec, size_t bufferLength)
{
    if (status_ != kStatus_Playing) return;
    jassert(1 <= numOfChannels && numOfChannels <= 2);
    
    mutex_.lock();
    if (processedBufferQue_.size() <= bufferLength || !sampleIndexStretcher_->isStretchedSampleIndicesPrepared(bufferLength))
    {
        if (!shouldProcess_) status_ = kStatus_RequestingForNextSong;
        mutex_.unlock();
        return;
    }
    mutex_.unlock();
    
    for (int sampleIndex = 0; sampleIndex < bufferLength; ++sampleIndex)
    {
        if (enableCountIn_ && 0 < countInSampleIndex_)
        {
            // Pre-count metronome
            if (countInSampleIndex_ % static_cast<int>(60.f / model_->getBpm() * outputSampleRate_) == 0) beepGen_.trigger(880);
            
            bufferToRender[0][sampleIndex] = beepGen_.render();
            if (1 < numOfChannels) bufferToRender[1][sampleIndex] = bufferToRender[0][sampleIndex];
            countInSampleIndex_--;
            if (countInSampleIndex_ == 0)
            {
                previousRenderedPosMSec_ = static_cast<float>(sampleIndexStretcher_->getNextSampleIndex()) / originalSampleRate_ * 1000.f;
            }
        }
        else
        {
            const float currentPlaybackPosMSec = static_cast<float>(sampleIndexStretcher_->getNextSampleIndex()) / originalSampleRate_ * 1000.f;
            const bool looped = static_cast<int>(currentPlaybackPosMSec)   == static_cast<int>(model_->getLoopAPosMSec()) && static_cast<int>(previousRenderedPosMSec_) == static_cast<int>(model_->getLoopBPosMSec());
            if (enableCountIn_ && (looped || forcePreCountOn_))
            {
                const auto bpm = model_->getBpm();
                const auto accent = model_->getAccent();
                countInSampleIndex_ = static_cast<size_t>(60.f / bpm * accent * outputSampleRate_);
                forcePreCountOn_ = false;
            }
            else
            {
                mutex_.lock();
                if (processedBufferQue_.size() > 0)
                {
                    previousRenderedPosMSec_ = timeIndicesMSec[sampleIndex] = playingPosMSec_ = currentPlaybackPosMSec;
                    sampleIndexStretcher_->getStretchedSampleIndices(1, timeQue_);
                    
                    float buffer[] = { processedBufferQue_[0], processedBufferQue_[1] };
                    
                    if (eqSwitch_) eq_->process(buffer, buffer);
                    buffer[0] *= volume_;
                    buffer[1] *= volume_;
                    
                    if (outputMode_ == kOutputMode_LL)
                    {
                        buffer[1] = buffer[0];
                    }
                    else if (outputMode_ == kOutputMode_RR)
                    {
                        buffer[0] = buffer[1];
                    }
                    else if (outputMode_ == kOutputMode_CenterCancel)
                    {
                        const auto lrDiff = buffer[0] - buffer[1];
                        buffer[0] = buffer[1] = lrDiff;
                    }
                    
                    if (numOfChannels == 1)
                    {
                        // mono
                        bufferToRender[0][sampleIndex] = (buffer[0] + buffer[1]) * volumeBalance_;
                    }
                    else
                    {
                        // stereo
                        bufferToRender[0][sampleIndex] = buffer[0] * volumeBalance_;
                        bufferToRender[1][sampleIndex] = buffer[1] * volumeBalance_;
                    }

                    processedBufferQue_.erase(processedBufferQue_.begin(), processedBufferQue_.begin() + 2);
                }
                mutex_.unlock();
            }
        }
    }
    
    model_->updatePlayingPosMSecFromDsp(playingPosMSec_);
}

void MelissaAudioEngine::process()
{
    if (dataSource_->getBufferLength() == 0 || sampleIndexStretcher_ == nullptr) return;
    if (needToReset_) resetProcessedBuffer();

    // Signalsmith Stretch is push-type: the input/output frame ratio is the
    // playback rate (sample-rate conversion x speed). A fractional
    // accumulator keeps the average ratio exact.
    stretchInputAccumulator_ += static_cast<double>(processLength_) * processingSpeed_;
    int numInputFrames = static_cast<int>(stretchInputAccumulator_);
    stretchInputAccumulator_ -= numInputFrames;
    if (numInputFrames < 1) numInputFrames = 1;

    stretchInL_.assign(numInputFrames, 0.f);
    stretchInR_.assign(numInputFrames, 0.f);

    int filled = 0;
    while (filled < numInputFrames)
    {
        if (readIndex_ > bIndex_)
        {
            if (loop_)
            {
                readIndex_ = aIndex_;
#if defined(ENABLE_SPEED_TRAINING)
                ++count_;
                if (speedMode_ == kSpeedMode_Training && speedIncPer_ != 0)
                {
                    currentSpeed_ = speed_ + (count_ / speedIncPer_) * speedIncValue_;
                    if (currentSpeed_ > speedIncGoal_) currentSpeed_ = speedIncGoal_;
                    processingSpeed_ = static_cast<float>(originalSampleRate_) / outputSampleRate_ * (currentSpeed_ / 100.f);
                }
#endif
            }
            else
            {
                shouldProcess_ = false;
                // Pad the rest with silence; the position stays at the end.
                mutex_.lock();
                for (int i = filled; i < numInputFrames; ++i)
                {
                    sampleIndexStretcher_->putSampleIndex(bIndex_);
                }
                mutex_.unlock();
                filled = numInputFrames;
                break;
            }
        }

        const size_t segment = std::min<size_t>(static_cast<size_t>(numInputFrames - filled),
                                                 (bIndex_ - readIndex_) + 1);
        float* readAudio[] = { stretchInL_.data() + filled, stretchInR_.data() + filled };
        dataSource_->readBuffer(MelissaDataSource::kReader_Playback, readIndex_, static_cast<int>(segment), playPart_, readAudio);

        mutex_.lock();
        for (size_t i = 0; i < segment; ++i)
        {
            sampleIndexStretcher_->putSampleIndex(readIndex_ + i);
        }
        mutex_.unlock();

        readIndex_ += segment;
        filled += static_cast<int>(segment);
    }

    stretchOutL_.assign(processLength_, 0.f);
    stretchOutR_.assign(processLength_, 0.f);
    float* stretchInputs[]  = { stretchInL_.data(), stretchInR_.data() };
    float* stretchOutputs[] = { stretchOutL_.data(), stretchOutR_.data() };
    stretch_->process(stretchInputs, numInputFrames, stretchOutputs, static_cast<int>(processLength_));

    mutex_.lock();
    for (size_t iSample = 0; iSample < processLength_; ++iSample)
    {
        processedBufferQue_.emplace_back(stretchOutL_[iSample]);
        processedBufferQue_.emplace_back(stretchOutR_[iSample]);
    }
    mutex_.unlock();
}

bool MelissaAudioEngine::needToProcess() const
{
    return needToReset_ || (shouldProcess_ && (processedBufferQue_.size() < queLength_));
}

bool MelissaAudioEngine::isBufferSet() const
{
    return originalBufferLength_ != 0;
}

void MelissaAudioEngine::reset()
{
    needToReset_ = true;
}

void MelissaAudioEngine::stretchSettingsChanged()
{
    processStartIndex_ = playingPosMSec_ * originalSampleRate_ / 1000.f;
    needToReset_ = true;
}

void MelissaAudioEngine::resetProcessedBuffer()
{
    mutex_.lock();

    processingSpeed_ = static_cast<float>(originalSampleRate_) / outputSampleRate_ * (currentSpeed_ / 100.f);
    sampleIndexStretcher_->setSpeed(processingSpeed_);
    stretchInputAccumulator_ = 0.0;

    // Configure for the output sample rate. The input/output frame ratio
    // carries the sample-rate conversion for duration, but the stretcher
    // interprets input samples at the output rate, so pitch must also be
    // compensated by the SR ratio (as the original SoundTouch code did with
    // setPitch(fsConvPitch * ...)). Without this, a 44.1kHz file played at
    // 48kHz sounds ~1.5 semitones sharp even at Original pitch.
    const int stretchWindowMs = clampStretchWindowMs(dataSource_->global_.stretchWindowMs_);
    const int stretchIntervalMs = clampStretchIntervalMs(stretchWindowMs, dataSource_->global_.stretchIntervalMs_);
    stretch_->configure(2,
                        outputSampleRate_ * stretchWindowMs / 1000,
                        outputSampleRate_ * stretchIntervalMs / 1000);
    const float fsConvPitch = static_cast<float>(originalSampleRate_) / outputSampleRate_;
    stretch_->setTransposeSemitones(semitone_ + 12.f * std::log2(fsConvPitch));

    processedBufferQue_.clear();
    timeQue_.clear();

    playingPosMSec_ = static_cast<float>(processStartIndex_) / originalSampleRate_ * 1000.f;
    if (processStartIndex_ < aIndex_ || bIndex_ < processStartIndex_) processStartIndex_ = aIndex_;
    readIndex_ = processStartIndex_;
    needToReset_ = false;
    shouldProcess_ = true;

    if (playbackMode_ == kPlaybackMode_LoopOneSong)
    {
        loop_ = true;
    }
    else if (playbackMode_ == kPlaybackMode_LoopPlaylistSongs)
    {
        const bool loopRangeWholeSong = (aIndex_ == 0 && bIndex_ == originalBufferLength_);
        loop_ = !loopRangeWholeSong;
    }
    status_ = kStatus_Playing;

#if defined(ENABLE_SPEED_TRAINING)
    count_ = 0;
#endif

    // Prime the stretcher with the audio just before the start position so
    // the first output is already aligned (no long fade-in at slow speeds).
    // When looping from A, the preceding audio wraps around from B.
    if (originalBufferLength_ > 0)
    {
        const int seekLength = stretch_->seekLength();
        std::vector<float> primeL(seekLength, 0.f), primeR(seekLength, 0.f);
        int remaining = seekLength;
        size_t primeEnd = processStartIndex_; // exclusive
        while (remaining > 0)
        {
            size_t segStart;
            size_t segLength;
            if (primeEnd > aIndex_)
            {
                segLength = std::min<size_t>(static_cast<size_t>(remaining), primeEnd - aIndex_);
                segStart = primeEnd - segLength;
            }
            else if (loop_ && bIndex_ > aIndex_)
            {
                segLength = std::min<size_t>(static_cast<size_t>(remaining), (bIndex_ - aIndex_) + 1);
                segStart = (bIndex_ + 1) - segLength;
            }
            else
            {
                break; // leave the rest as silence padding
            }
            const int offset = remaining - static_cast<int>(segLength);
            float* primeAudio[] = { primeL.data() + offset, primeR.data() + offset };
            dataSource_->readBuffer(MelissaDataSource::kReader_Playback, segStart, static_cast<int>(segLength), playPart_, primeAudio);
            remaining -= static_cast<int>(segLength);
            primeEnd = segStart;
            if (!loop_ && primeEnd <= aIndex_) break;
        }
        float* primeInputs[] = { primeL.data(), primeR.data() };
        stretch_->seek(primeInputs, seekLength, processingSpeed_);
    }

    mutex_.unlock();
}

MelissaAudioEngine::Status MelissaAudioEngine::getStatus() const
{
    return status_;
}

void MelissaAudioEngine::setStatus(Status status)
{
    status_ = status;
}

void MelissaAudioEngine::playbackStatusChanged(PlaybackStatus status)
{
    playbackStatus_ = status;
    setupPreCountIfNeeded();
}

void MelissaAudioEngine::playbackModeChanged(PlaybackMode mode)
{
    if (playbackMode_ == mode) return;
    playbackMode_ = mode;
    
    processStartIndex_ =  playingPosMSec_ * originalSampleRate_ / 1000.f;
    needToReset_ = true;
}

void MelissaAudioEngine::musicVolumeChanged(float volume)
{
    volume_ = volume;
}

void MelissaAudioEngine::pitchChanged(float semitone)
{
    semitone_ = semitone;
    processStartIndex_ =  playingPosMSec_ * originalSampleRate_ / 1000.f;
    needToReset_ = true;
}

void MelissaAudioEngine::speedChanged(int speed)
{
    speed_ = speed;
#if defined(ENABLE_SPEED_TRAINING)
    if (speedMode_ == kSpeedMode_Basic) currentSpeed_ = speed_;
#else
    currentSpeed_ = speed_;
#endif
    processStartIndex_ =  playingPosMSec_ * originalSampleRate_ / 1000.f;
    needToReset_ = true;
}

#if defined(ENABLE_SPEED_TRAINING)
void MelissaAudioEngine::speedModeChanged(SpeedMode mode)
{
    if (mode == kSpeedMode_Basic)
    {
        speed_ = model_->getSpeed();
        currentSpeed_  = speed_;
        speedIncValue_ = 1;
        speedIncPer_   = 10;
        speedIncGoal_  = speed_;
    }
    else
    {
        speed_         = model_->getSpeedIncStart();
        currentSpeed_  = model_->getSpeedIncStart();
        speedIncValue_ = model_->getSpeedIncValue();
        speedIncPer_   = model_->getSpeedIncPer();
        speedIncGoal_  = model_->getSpeedIncGoal();
    }
    
    speedMode_ = mode;
    count_ = 0;
    processStartIndex_ =  playingPosMSec_ * originalSampleRate_ / 1000.f;
    needToReset_ = true;
}

void MelissaAudioEngine::speedIncStartChanged(int speedIncStart)
{
    speedIncStart_ = speedIncStart;
    if (speedMode_ == kSpeedMode_Training) currentSpeed_  = speedIncStart_;
    count_ = 0;
}

void MelissaAudioEngine::speedIncValueChanged(int speedIncValue)
{
    speedIncValue_ = speedIncValue;
    if (speedMode_ == kSpeedMode_Training) currentSpeed_  = speedIncStart_;
    count_ = 0;
}

void MelissaAudioEngine::speedIncPerChanged(int speedIncPer)
{
    speedIncPer_ = speedIncPer;
    if (speedMode_ == kSpeedMode_Training) currentSpeed_  = speedIncStart_;
    count_ = 0;
}

void MelissaAudioEngine::speedIncGoalChanged(int speedIncGoal)
{
    speedIncGoal_ = speedIncGoal;
    if (speedMode_ == kSpeedMode_Training) currentSpeed_ = speedIncStart_;
    count_ = 0;
}
#endif

void MelissaAudioEngine::loopPosChanged(float aTimeMSec, float aRatio, float bTimeMSec, float bRatio)
{
    if (!(0 <= aRatio && aRatio < bRatio && bRatio <= 1.f)) return;
    
    aIndex_ = static_cast<int32_t>(aRatio * originalBufferLength_);
    bIndex_ = static_cast<int32_t>(bRatio * originalBufferLength_);
    if (readIndex_ < aIndex_ || bIndex_ < readIndex_)
    {
        readIndex_ = aIndex_;
    }
    updateLoopParameters();
}

void MelissaAudioEngine::playingPosChanged(float time, float ratio)
{
    processStartIndex_ = static_cast<size_t>((originalBufferLength_ - 1) * ratio);
    if (processStartIndex_ < aIndex_)
    {
        setupPreCountIfNeeded();
        processStartIndex_ = aIndex_;
    }
    if (bIndex_ < processStartIndex_) processStartIndex_ = bIndex_;
    needToReset_ = true;
}

void MelissaAudioEngine::musicMetronomeBalanceChanged(float balance)
{
    if (balance < 0.5f)
    {
        volumeBalance_ = 1.f;
    }
    else
    {
        volumeBalance_ = cos(M_PI / 2.f * (balance - 0.5f) * 2.f);
    }
}

void MelissaAudioEngine::outputModeChanged(OutputMode outputMode)
{
    outputMode_ = outputMode;
}

void MelissaAudioEngine::eqSwitchChanged(bool on)
{
    eqSwitch_ = on;
}

void MelissaAudioEngine::eqFreqChanged(size_t band, float freq)
{
    eq_->setFreq(band, freq);
}

void MelissaAudioEngine::eqGainChanged(size_t band, float gain)
{
    eq_->setGain(band, gain);
}

void MelissaAudioEngine::eqQChanged(size_t band, float q)
{
    eq_->setQ(band, q);
}

void MelissaAudioEngine::playPartChanged(PlayPart playPart)
{
    playPart_ = playPart;
}

void MelissaAudioEngine::preCountSwitchChanged(bool preCountSwitch)
{
#if defined(ENABLE_PRECOUNT)
    enableCountIn_ = preCountSwitch;
#endif
}

void MelissaAudioEngine::updateLoopParameters()
{
    if (playbackMode_ == kPlaybackMode_LoopOneSong)
    {
        loop_ = true;
    }
    else if (playbackMode_ == kPlaybackMode_LoopPlaylistSongs)
    {
        const bool loopRangeWholeSong = (aIndex_ == 0 && bIndex_ == originalBufferLength_);
        loop_ = !loopRangeWholeSong;
    }
}

void MelissaAudioEngine::setupPreCountIfNeeded()
{
    if (enableCountIn_ && playbackStatus_ == kPlaybackStatus_Playing)
    {
#if defined(ENABLE_PRECOUNT)
        forcePreCountOn_ = true;
#endif
        processStartIndex_ = aIndex_;
        needToReset_ = true;
    }
}
