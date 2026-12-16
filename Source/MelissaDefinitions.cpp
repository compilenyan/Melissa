//
//  MelissaDefinitions.cpp
//  Melissa
//
//  Copyright(c) 2020 Masaki Ono
//

#include "MelissaDefinitions.h"

const int speedPresets[kNumOfSpeedPresets] = { 5, 10, 15, 20, 25, 30, 40, 50, 60, 70, 75, 80, 85, 90, 95, 100, 105, 150, 200 };

const float graphicEqFreqs[kNumOfGraphicEqBands] =
{
    31.f, 62.f, 125.f, 250.f, 500.f, 1000.f,
    2000.f, 4000.f, 6000.f, 8000.f, 12000.f, 16000.f
};

const char* const graphicEqFreqLabels[kNumOfGraphicEqBands] =
{
    "31", "62", "125", "250", "500", "1k",
    "2k", "4k", "6k", "8k", "12k", "16k"
};
