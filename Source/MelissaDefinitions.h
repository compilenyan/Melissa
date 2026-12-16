//
//  MelissaDefinitions.h
//  Melissa
//
//  Copyright(c) 2020 Masaki Ono
//

#pragma once

static constexpr int kPitchMin = -24;
static constexpr int kPitchMax = 24;

static constexpr int kSpeedMin = 5;
static constexpr int kSpeedMax = 200;

static constexpr int kEqFreqMin = 20;
static constexpr int kEqFreqMax = 20000;

static constexpr int kEqGainMin = -20;
static constexpr int kEqGainMax = 20;

static constexpr float kEqQMin = 0.1;
static constexpr float kEqQMax = 2;

// 12-band graphic EQ (fixed frequencies, gain-only control)
static constexpr int kNumOfGraphicEqBands = 12;
static constexpr float kGraphicEqQ = 1.4f;
extern const float graphicEqFreqs[kNumOfGraphicEqBands];
extern const char* const graphicEqFreqLabels[kNumOfGraphicEqBands];

static constexpr int kBpmMin = 45;
static constexpr int kBpmMax = 300;
static constexpr int kBpmShouldMeasure = kBpmMin - 1;
static constexpr int kBpmMeasureFailed = kBpmShouldMeasure - 1;

static constexpr int kAccentMax = 16;

static constexpr float kMusicVolumeMax = 2.f;

enum { kNumOfSpeedPresets = 19 };
extern const int speedPresets[kNumOfSpeedPresets];

enum StemFile : int
{
    kStemFile_Instruments = 0,
    kStemFile_Vocals,
    kStemFile_Piano,
    kStemFile_Bass,
    kStemFile_Drums,
    kStemFile_Others,
    kNumStemFiles
};

enum { kNumStemSoloButtons = kStemFile_Others - kStemFile_Instruments + 1 };
