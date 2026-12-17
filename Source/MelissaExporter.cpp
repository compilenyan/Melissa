/*
  ==============================================================================

    MelissaExporter.cpp
    Created: 21 May 2023 8:59:16am
    Author:  Masaki Ono

  ==============================================================================
*/

#include "MelissaAudioEngine.h"
#include "MelissaDataSource.h"
#include "MelissaExporter.h"
#include "signalsmith-stretch.h"
#include <cmath>

using namespace juce;

MelissaExporter::MelissaExporter()
{
    formatManager_.registerBasicFormats();
}

MelissaExporter::~MelissaExporter()
{
    
}

void MelissaExporter::addInputFile(std::vector<FileAndVolume> fileAndVolumes_, float pitch, float speed, float startRatio, float endRatio, bool eqSwitch, const std::array<float, kNumOfGraphicEqBands>& eqGains, uint32_t gapMSec, uint32_t fadeInMSec, uint32_t fadeOutMSec)
{
    auto input = std::make_unique<Input>();
    
    if (fileAndVolumes_.empty()) throw("No input files");
    
    for (auto&& fileAndVolume : fileAndVolumes_)
    {
        Input::ReaderAndVolume readerAndVolume;
        auto&& reader = readerAndVolume.first = std::unique_ptr<AudioFormatReader>(formatManager_.createReaderFor(fileAndVolume.first));
        if (reader == nullptr) throw("Cannot load this file");
        readerAndVolume.second = fileAndVolume.second;
        input->readerAndVolumes.emplace_back(std::move(readerAndVolume));
    }
    
    const auto& numOfSamples = input->readerAndVolumes[0].first->lengthInSamples;
    const auto& sampleRate   = input->readerAndVolumes[0].first->sampleRate;
    input->pitch = pitch;
    input->speed = speed;
    input->startSampleIndex  = numOfSamples * startRatio;
    input->endSampleIndex    = numOfSamples * endRatio;
    input->eqSwitch = eqSwitch;
    input->eqGains = eqGains;
    input->fadeInNumSamples  = fadeInMSec * sampleRate / 1000;
    input->fadeOutNumSamples = fadeOutMSec * sampleRate / 1000;
    input->gapMSec = gapMSec;
    
    if ((input->startSampleIndex - input->fadeInNumSamples) < 0) input->fadeInNumSamples = input->startSampleIndex;
    if (numOfSamples <= (input->endSampleIndex + input->fadeOutNumSamples)) input->fadeOutNumSamples = (numOfSamples - 1) - input->endSampleIndex;
    
    inputs_.emplace_back(std::move(input));
}

void MelissaExporter::exportToFile()
{
    if (inputs_.size() == 0) throw(TRANS("No input files"));
    
    constexpr int kNumChannels = 2;
    constexpr int kProcessBufferLength = 4096;
    
    float outputSampleRate = 48000;
    int outputBitsPerSample = 24;
    
    WavAudioFormat wavFormat;
    OggVorbisAudioFormat oggFormat;
    std::unique_ptr<AudioFormatWriter> writer;
    
    if (filePathToExport_.existsAsFile())
    {
        filePathToExport_.deleteFile();
    }
    
    switch (format_)
    {
        case kExportFormat_wav48000_24:
            outputSampleRate = 48000;
            outputBitsPerSample = 24;
            break;
        case kExportFormat_wav44100_16:
            outputSampleRate = 44100;
            outputBitsPerSample = 16;
            break;
        case kExportFormat_ogg48000:
            outputSampleRate = 48000;
            outputBitsPerSample = 24;
            break;
        case kExportFormat_ogg44100:
            outputSampleRate = 44100;
            outputBitsPerSample = 24;
            break;
        default:
            throw("Invalid file format");
            return;
    };
    
    if (format_ == kExportFormat_wav48000_24 || format_ == kExportFormat_wav44100_16)
    {
        writer.reset(wavFormat.createWriterFor(new FileOutputStream(filePathToExport_), outputSampleRate, kNumChannels, outputBitsPerSample, {}, 0));
    }
    else
    {
        writer.reset(oggFormat.createWriterFor(new FileOutputStream(filePathToExport_), outputSampleRate, kNumChannels, outputBitsPerSample, {}, 0));
    }
    
    if (writer == nullptr) throw("Cannot write to this file");
    
    std::vector<float> stretchInL(kProcessBufferLength), stretchInR(kProcessBufferLength);
    float volume[kProcessBufferLength];
    AudioBuffer<float> tempAudioBuffer(kNumChannels, kProcessBufferLength);
    AudioBuffer<float> stemAudioBuffer(kNumChannels, kProcessBufferLength);
    const float* readPointers[] = { tempAudioBuffer.getReadPointer(0), tempAudioBuffer.getReadPointer(1) };
    float* writePointers[] = { tempAudioBuffer.getWritePointer(0), tempAudioBuffer.getWritePointer(1) };
    
    for (auto&& input : inputs_)
    {
        const int inputSampleRate = input->readerAndVolumes[0].first->sampleRate;
        
        const auto fsConvPitch = inputSampleRate / static_cast<float>(outputSampleRate);
        // Signalsmith Stretch: input/output frame ratio carries both the
        // sample-rate conversion and the speed; pitch is a pure transpose.
        const double playbackRate = fsConvPitch * input->speed / 100.0;
        signalsmith::stretch::SignalsmithStretch<float> stretch;
        const int stretchWindowMs = clampStretchWindowMs(MelissaDataSource::getInstance()->global_.stretchWindowMs_);
        const int stretchIntervalMs = clampStretchIntervalMs(stretchWindowMs,
            MelissaDataSource::getInstance()->global_.stretchIntervalMs_);
        stretch.configure(kNumChannels,
                          static_cast<int>(outputSampleRate) * stretchWindowMs / 1000,
                          static_cast<int>(outputSampleRate) * stretchIntervalMs / 1000);
        stretch.setTransposeSemitones(input->pitch + 12.f * std::log2(fsConvPitch)); // SR-ratio pitch compensation
        double outputAccumulator = 0.0;
        
        const auto startIndex = input->startSampleIndex - input->fadeInNumSamples;
        const auto endIndex = input->endSampleIndex + input->fadeOutNumSamples;
        int64 readIndex = startIndex;
        bool isFlushed = false;
        bool primed = false;
        
        MelissaEqualizer eq;
        eq.setSampleRate(outputSampleRate);
        for (size_t band = 0; band < kNumOfGraphicEqBands; ++band)
        {
            eq.setFreq(band, graphicEqFreqs[band]);
            eq.setQ(band, kGraphicEqQ);
            eq.setGain(band, input->eqGains[band]);
        }
        eq.reset();
        
        while (true)
        {
            // read
            int64 numReadSamples = kProcessBufferLength;
            if (endIndex < (readIndex + numReadSamples)) numReadSamples = endIndex - readIndex;
            if (numReadSamples < 0) numReadSamples = 0;

            for (int index = 0; index < numReadSamples; ++index)
            {
                const int64 volumeIndex = readIndex + index;
                if (volumeIndex < input->startSampleIndex)
                {
                    // Fade in
                    volume[index] = (input->fadeInNumSamples > 0)
                        ? (volumeIndex - startIndex) / static_cast<float>(input->fadeInNumSamples) : 1.f;
                }
                else if (volumeIndex <= input->endSampleIndex)
                {
                    volume[index] = 1.f;
                }
                else
                {
                    // Fade out
                    volume[index] = (input->fadeOutNumSamples > 0)
                        ? 1.f - (volumeIndex - input->endSampleIndex) / static_cast<float>(input->fadeOutNumSamples) : 0.f;
                }
            }

            std::fill(stretchInL.begin(), stretchInL.end(), 0.f);
            std::fill(stretchInR.begin(), stretchInR.end(), 0.f);
            if (numReadSamples != 0)
            {
                for (auto&& readerAndVolume : input->readerAndVolumes)
                {
                    readerAndVolume.first->read(&tempAudioBuffer, 0, static_cast<int>(numReadSamples), readIndex, true, true);
                    tempAudioBuffer.applyGain(readerAndVolume.second);
                    for (int index = 0; index < numReadSamples; ++index)
                    {
                        stretchInL[index] += readPointers[0][index] * volume[index];
                        stretchInR[index] += readPointers[1][index] * volume[index];
                    }
                }
                readIndex += numReadSamples;
            }

            if (!primed)
            {
                // Prime with silence before the start so the first output is
                // aligned instead of fading in over the stretcher latency.
                const int seekLength = stretch.seekLength();
                std::vector<float> primeL(seekLength, 0.f), primeR(seekLength, 0.f);
                float* primeInputs[] = { primeL.data(), primeR.data() };
                stretch.seek(primeInputs, seekLength, playbackRate);
                primed = true;
            }

            int numOutputSamples = 0;
            std::vector<float> stretchOutL, stretchOutR;
            if (numReadSamples != 0)
            {
                outputAccumulator += numReadSamples / playbackRate;
                numOutputSamples = static_cast<int>(outputAccumulator);
                outputAccumulator -= numOutputSamples;
                stretchOutL.assign(numOutputSamples, 0.f);
                stretchOutR.assign(numOutputSamples, 0.f);
                float* stretchInputs[]  = { stretchInL.data(), stretchInR.data() };
                float* stretchOutputs[] = { stretchOutL.data(), stretchOutR.data() };
                stretch.process(stretchInputs, static_cast<int>(numReadSamples),
                                stretchOutputs, numOutputSamples);
            }
            else if (!isFlushed)
            {
                // Flush the tail (latency worth of output).
                numOutputSamples = stretch.outputLatency();
                stretchOutL.assign(numOutputSamples, 0.f);
                stretchOutR.assign(numOutputSamples, 0.f);
                float* stretchOutputs[] = { stretchOutL.data(), stretchOutR.data() };
                stretch.flush(stretchOutputs, numOutputSamples, static_cast<float>(playbackRate));
                isFlushed = true;
            }
            else
            {
                break;
            }

            // Write in chunks that fit the temp buffer.
            int written = 0;
            while (written < numOutputSamples)
            {
                const int chunk = std::min(kProcessBufferLength, numOutputSamples - written);
                for (int index = 0; index < chunk; ++index)
                {
                    float eqBuffer[] = { stretchOutL[written + index], stretchOutR[written + index] };
                    if (input->eqSwitch) eq.process(eqBuffer, eqBuffer);
                    writePointers[0][index] = eqBuffer[0];
                    writePointers[1][index] = eqBuffer[1];
                }
                writer->writeFromAudioSampleBuffer(tempAudioBuffer, 0, chunk);
                written += chunk;
            }
        }

        {
            // add gap
            const auto numGapSamples = input->gapMSec * outputSampleRate / 1000;
            AudioBuffer<float> blankAudioBuffer(kNumChannels, numGapSamples);
            blankAudioBuffer.clear();
            writer->writeFromAudioSampleBuffer(blankAudioBuffer, 0, numGapSamples);
        }
    }
    
    writer->flush();
}
