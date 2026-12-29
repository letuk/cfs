#include "module/linkage.h"
#include "landing/landing_analysis.h"
#include "course/course_analysis.h"
#include "dialogs/analysis_dialog.h"

// GLOBAL: ANALYSIS 0x20694088
__declspec(dllexport) AnalysisImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 13, 0 }, { 14, 0 }, { 17, 0 }, { 20, 0 }, { 0, 0 }
};

// GLOBAL: ANALYSIS 0x206940c8
__declspec(dllexport) AnalysisLinkage Linkage = {
    { 29, ModuleInit, ModuleDeinit, 0, 0, 0 },
    Unused18,
    GetSample,
    GetSamplePosition,
    GetSampleStatus,
    SetSample,
    GetSampleCount,
    SetSampleCount,
    SelectAnalysis,
    ShowLandingAnalysis,
    ShowCourseAnalysis
};
