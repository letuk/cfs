#include "dialogs/analysis_dialog.h"
#include "dialogs/dialog_fields.h"
#include "module/imports.h"
#include "recorder/recorder.h"

#define IDD_FLIGHT_ANALYSIS 0x1405

// Largest index of the choices for resolution and depth of the course
#define LAST_COURSE_CHOICE 2

// AnalysisDialog::kind
typedef enum AnalysisKind {
    KIND_LANDING = 0,
    KIND_MANEUVER = 1,
    KIND_COURSE = 2
} AnalysisKind;

typedef struct AnalysisDialog {
    int result;
    int (*validate)(void* dialog);
    DialogValue enabled;
    DialogValue kind; // +0x10, AnalysisKind
    DialogValue clearCourse; // +0x18
    DialogValue recordCourse; // +0x20
    DialogValue displayCourse; // +0x28
    DialogValue depth; // +0x30
    DialogValue resolution; // +0x38
} AnalysisDialog;
typedef char CheckAnalysisDialog[sizeof(AnalysisDialog) == 0x40 ? 1 : -1];

int WriteAnalysisDialog(void);
int ReadAnalysisDialog(void);
int ValidateAnalysisDialog(void* dialog);
int TransferAnalysis(void* control, AnalysisDialog* dialog, DialogFieldAction action);
void ShowAnalysis(AnalysisDialog* dialog);
int CheckAnalysis(AnalysisDialog* dialog);
int StoreAnalysis(AnalysisDialog* dialog);

// GLOBAL: ANALYSIS 0x206941a0
AnalysisDialog g_analysisDialog = { 0, ValidateAnalysisDialog };

// GLOBAL: ANALYSIS 0x206941e0
DialogField g_analysisFields[] = {
    { DIALOG_FLAG, offsetof(AnalysisDialog, enabled), DIALOG_CALLBACK, TransferAnalysis, 0 },
    { DIALOG_CHOICE, offsetof(AnalysisDialog, depth), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, analysis_course_depth), 1 },
    { DIALOG_CHOICE, offsetof(AnalysisDialog, resolution), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, analysis_course_resolution), 1 }
};

// GLOBAL: ANALYSIS 0x20694224
int g_lastKind = KIND_LANDING;

// Shows the dialog that selects one of the analyses.
// Original: ANALYSIS.DLL 0x20692ce0
// FUNCTION: ANALYSIS 0x20692ce0
int SelectAnalysis(void)
{
    int error = WriteAnalysisDialog();

    if (!error) {
        error = ImportTable.api.link->dialog_show(IDD_FLIGHT_ANALYSIS, &g_analysisDialog);
        if (!error && g_analysisDialog.result == 1)
            error = ReadAnalysisDialog();
    }
    return error;
}

// Original: ANALYSIS.DLL 0x20692d20
// FUNCTION: ANALYSIS 0x20692d20
int WriteAnalysisDialog(void)
{
    ImportTable.utility.link->writeDialogFields(g_analysisFields, 3, &g_analysisDialog);
    return 0;
}

// Original: ANALYSIS.DLL 0x20692d40
// FUNCTION: ANALYSIS 0x20692d40
int ReadAnalysisDialog(void)
{
    int error = 0;

    if (g_analysisDialog.result == 1)
        error = ImportTable.utility.link->readDialogFields(g_analysisFields, 3, &g_analysisDialog, 0);
    return error == 1 ? -1 : 0;
}

// Original: ANALYSIS.DLL 0x20692d70
// FUNCTION: ANALYSIS 0x20692d70
int ValidateAnalysisDialog(void* dialog)
{
    return ImportTable.utility.link->readDialogFields(g_analysisFields, 3, dialog, 1);
}

// Field callback for all controls that are not a plain choice.
// Original: ANALYSIS.DLL 0x20692d90
// FUNCTION: ANALYSIS 0x20692d90
int TransferAnalysis(void* control, AnalysisDialog* dialog, DialogFieldAction action)
{
    int error = 0;

    switch (action) {
    case DIALOG_FIELD_CHECK:
        error = CheckAnalysis(dialog);
        break;
    case DIALOG_FIELD_STORE:
        error = StoreAnalysis(dialog);
        break;
    case DIALOG_FIELD_SHOW:
        ShowAnalysis(dialog);
        break;
    }
    return error;
}

// Original: ANALYSIS.DLL 0x20692de0
// FUNCTION: ANALYSIS 0x20692de0
void ShowAnalysis(AnalysisDialog* dialog)
{
    switch (ImportTable.global.state->analysis_mode) {
    case ANALYSIS_OFF:
        dialog->enabled.value = 0;
        dialog->kind.value = g_lastKind;
        break;
    case ANALYSIS_LANDING:
        dialog->enabled.value = 1;
        dialog->kind.value = KIND_LANDING;
        break;
    case ANALYSIS_MANEUVER:
        dialog->enabled.value = 1;
        dialog->kind.value = KIND_MANEUVER;
        break;
    case ANALYSIS_COURSE:
        dialog->enabled.value = 1;
        dialog->kind.value = KIND_COURSE;
        break;
    }
    dialog->clearCourse.value = 0;
    dialog->recordCourse.value = ImportTable.global.state->analysis_course_record;
    dialog->displayCourse.value = ImportTable.global.state->analysis_course_display;
    dialog->enabled.status = 0;
    dialog->kind.status = 0;
    dialog->clearCourse.status = 0;
    dialog->recordCourse.status = 0;
    dialog->displayCourse.status = 0;
    dialog->depth.status = 0;
    dialog->resolution.status = 0;
}

// Original: ANALYSIS.DLL 0x20692e80
// FUNCTION: ANALYSIS 0x20692e80
int CheckAnalysis(AnalysisDialog* dialog)
{
    int error = 0;

    if (dialog->resolution.value > LAST_COURSE_CHOICE) {
        dialog->resolution.status = DIALOG_ERROR_MAXIMUM;
        error = 1;
    }
    if (dialog->depth.value > LAST_COURSE_CHOICE) {
        dialog->depth.status = DIALOG_ERROR_MAXIMUM;
        error = 1;
    }
    return error;
}

// Retail evaluates the kind even if the analysis is switched off. The mode then stays on
// unless the dialog reports no kind.
// Original: ANALYSIS.DLL 0x20692eb0
// FUNCTION: ANALYSIS 0x20692eb0
int StoreAnalysis(AnalysisDialog* dialog)
{
    int error = 0;

    if (!dialog->enabled.value) {
        ImportTable.global.state->analysis_mode = ANALYSIS_OFF;
        ImportTable.global.state->sysmode_bitmap &= ~SYSMODE_ANALYSIS;
    }
    switch (dialog->kind.value) {
    default:
        error = 1;
        break;
    case KIND_COURSE:
        ImportTable.global.state->analysis_mode = ANALYSIS_COURSE;
        ImportTable.global.state->sysmode_bitmap |= SYSMODE_ANALYSIS;
        ImportTable.global.state->analysis_course_record = dialog->recordCourse.value;
        ImportTable.global.state->analysis_course_display = dialog->displayCourse.value;
        break;
    case KIND_MANEUVER:
        ImportTable.global.state->analysis_mode = ANALYSIS_MANEUVER;
        ImportTable.global.state->sysmode_bitmap |= SYSMODE_ANALYSIS;
        break;
    case KIND_LANDING:
        ImportTable.global.state->analysis_mode = ANALYSIS_LANDING;
        ImportTable.global.state->sysmode_bitmap |= SYSMODE_ANALYSIS;
        break;
    }
    if (!error)
        ImportTable.global.state->analysis_course_clear = dialog->clearCourse.value;
    g_lastKind = dialog->kind.value;
    return error;
}
