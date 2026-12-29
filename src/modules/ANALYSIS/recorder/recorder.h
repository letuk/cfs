#ifndef ANALYSIS_RECORDER_H
#define ANALYSIS_RECORDER_H

#include <fs6/global.h>

// Values of GLOBAL::analysis_mode.
#define ANALYSIS_OFF 0
#define ANALYSIS_LANDING 1
#define ANALYSIS_COURSE 2
#define ANALYSIS_MANEUVER 3

// Bit of GLOBAL::sysmode_bitmap that is set while an analysis runs.
#define SYSMODE_ANALYSIS 0x200

#define SAMPLE_CAPACITY 1000

// FlightSample::status
#define SAMPLE_AIRBORNE 0x81
#define SAMPLE_ON_GROUND 0x83

// Recorded position of the user's aircraft.
typedef struct FlightSample {
    unsigned char status;
    LATLONALT position; // +4
} FlightSample;
typedef char CheckFlightSample[sizeof(FlightSample) == 0x1c ? 1 : -1];

// Assembler, recorder/flight_recorder.asm. The functions ignore an index beyond the capacity.
void ModuleInit(void); // 0x20691020
void ModuleDeinit(void); // 0x2069108e
void Unused18(void); // 0x206911b2, empty
void GetSample(unsigned index, FlightSample* sample); // 0x206911b9
void GetSamplePosition(unsigned index, LATLONALT* position); // 0x206911e2
void GetSampleStatus(unsigned index, unsigned char* status); // 0x20691207
void SetSample(unsigned index, const FlightSample* sample); // 0x2069122c
unsigned GetSampleCount(void); // 0x2069124d
void SetSampleCount(unsigned count); // 0x20691259

#endif
