#ifndef ANALYSIS_LINKAGE_H
#define ANALYSIS_LINKAGE_H

#include "recorder/recorder.h"
#include "module/imports.h"

typedef struct AnalysisLinkage {
    FS6LINK header;
    void (*unused18)(void); // +0x18
    void (*getSample)(unsigned index, FlightSample* sample); // +0x1c
    void (*getSamplePosition)(unsigned index, LATLONALT* position); // +0x20
    void (*getSampleStatus)(unsigned index, unsigned char* status); // +0x24
    void (*setSample)(unsigned index, const FlightSample* sample); // +0x28
    unsigned (*getSampleCount)(void); // +0x2c
    void (*setSampleCount)(unsigned count); // +0x30
    int (*selectAnalysis)(void); // +0x34
    int (*showLandingAnalysis)(void); // +0x38
    int (*showCourseAnalysis)(void); // +0x3c
} AnalysisLinkage;
typedef char CheckAnalysisLinkage[sizeof(AnalysisLinkage) == 0x40 ? 1 : -1];

extern __declspec(dllexport) AnalysisLinkage Linkage;

#endif
