; Shared declarations for the assembler object of ANALYSIS.DLL.

.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc
INCLUDE module\services.inc

EXTERNDEF C ImportTable:AnalysisImports
ShowLandingAnalysis PROTO
ShowCourseAnalysis PROTO
