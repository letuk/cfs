#include "display/radio_dialog.h"

static int ValidateRadioDialog(RadioDialog* dialog);
static int CheckGaugeChoice(RadioDialog* dialog);
static int FormatAdfFrequency(DialogEdit* field, unsigned short frequency, unsigned short extension);
static int ParseAdfFrequency(DialogEdit* field, unsigned short* frequency, unsigned short* extension);
static int LoadVorStations(RadioDialog* dialog);
static int LoadNdbStation(RadioDialog* dialog);
static int LoadVorStation(unsigned short frequency, char* name, char* ident, char* latitude, char* longitude,
    unsigned short* signal, unsigned char* code);

enum { radioFieldCount = 14 };
enum { courseFieldCount = 2 };
enum { positionFieldCount = 6 };

// GLOBAL: MAIN 0x2094f420
char g_efisAltitudeText[8] = "00000";

// GLOBAL: MAIN 0x2094f428
char g_navMinimum[8] = "108.00";

// GLOBAL: MAIN 0x2094f430
char g_navMaximum[8] = "117.95";

// GLOBAL: MAIN 0x2094f438
char g_courseMinimum[4] = "1";

// GLOBAL: MAIN 0x2094f43c
char g_courseMaximum[4] = "360";

// GLOBAL: MAIN 0x2094f440
char g_adfMinimum[4] = "200";

// GLOBAL: MAIN 0x2094f444
char g_adfMaximum[4] = "999";

// Not referenced in the retail image. The limit of the 500 Hz ADF receiver.
// GLOBAL: MAIN 0x2094f448
char g_adfMaximum500Hz[8] = "1699.9";

// GLOBAL: MAIN 0x2094f450
char g_transponderMinimum[8] = "0000";

// GLOBAL: MAIN 0x2094f458
char g_transponderMaximum[8] = "7777";

// ADF frequency in the BCD format of GLOBAL.adf_freq and adf_ext_freq.
// GLOBAL: MAIN 0x2094f460
unsigned short g_adfFrequency = 0x8645;

// GLOBAL: MAIN 0x2094f464
unsigned short g_adfExtension = 0x0c86;

// Selects the gauge that is hidden when VOR 2 and ADF are both visible.
// GLOBAL: MAIN 0x20952688
static unsigned char g_keepAdfGauge = 0;

// GLOBAL: MAIN 0x20952690
static unsigned short g_nav1Course = 0;

// GLOBAL: MAIN 0x20952694
static unsigned char g_nav1Code = 0;

// GLOBAL: MAIN 0x2095269c
static unsigned short g_nav2Course = 0;

// GLOBAL: MAIN 0x209526a0
static unsigned short g_localizerConflict = 0;

// GLOBAL: MAIN 0x209526a8
static char g_nav1FrequencyText[8] = { 0 };

// GLOBAL: MAIN 0x209526b8
static char g_nav1CourseText[4] = { 0 };

// GLOBAL: MAIN 0x209526c0
static char g_nav1LatitudeText[21] = { 0 };

// GLOBAL: MAIN 0x209526d8
static char g_nav1LongitudeText[21] = { 0 };

// GLOBAL: MAIN 0x209526f0
static char g_nav2FrequencyText[8] = { 0 };

// GLOBAL: MAIN 0x20952700
static char g_nav2CourseText[4] = { 0 };

// GLOBAL: MAIN 0x20952708
static char g_nav2LatitudeText[21] = { 0 };

// GLOBAL: MAIN 0x20952720
static char g_nav2LongitudeText[21] = { 0 };

// GLOBAL: MAIN 0x20952738
static char g_transponderText[6] = { 0 };

// GLOBAL: MAIN 0x20952740
static char g_adfFrequencyText[7] = { 0 };

// GLOBAL: MAIN 0x20952748
static char g_adfLatitudeText[21] = { 0 };

// GLOBAL: MAIN 0x20952760
static char g_adfLongitudeText[21] = { 0 };

// GLOBAL: MAIN 0x20952778
static LATLONALT g_nav1Position = { 0 };

// GLOBAL: MAIN 0x20952790
static LATLONALT g_nav2Position = { 0 };

// GLOBAL: MAIN 0x209527a8
static LATLONALT g_adfPosition = { 0 };

// GLOBAL: MAIN 0x2094f468
RadioDialog g_radioDialog = {
    0,
    ValidateRadioDialog,
    0,
    1,
    { 0, 1, 1, 1, 1, 1 },
    { 0, g_nav1FrequencyText, sizeof(g_nav1FrequencyText), g_navMinimum, g_navMaximum },
    0,
    { 0, g_nav1CourseText, sizeof(g_nav1CourseText), g_courseMinimum, g_courseMaximum },
    "",
    "",
    { 0, g_nav1LatitudeText, sizeof(g_nav1LatitudeText) },
    { 0, g_nav1LongitudeText, sizeof(g_nav1LongitudeText) },
    0,
    0,
    { 0, 0 }, // localizer
    { 0, g_nav2FrequencyText, sizeof(g_nav2FrequencyText), g_navMinimum, g_navMaximum },
    0,
    { 0, g_nav2CourseText, sizeof(g_nav2CourseText), g_courseMinimum, g_courseMaximum },
    "",
    "",
    { 0, g_nav2LatitudeText, sizeof(g_nav2LatitudeText) },
    { 0, g_nav2LongitudeText, sizeof(g_nav2LongitudeText) },
    { 0, 1 }, // vor2Visible
    { 0 },
    "",
    "",
    { 0, g_transponderText, sizeof(g_transponderText), g_transponderMinimum, g_transponderMaximum },
    { 0, g_adfFrequencyText, sizeof(g_adfFrequencyText), g_adfMinimum, g_adfMaximum },
    3,
    0,
    { 0, g_adfLatitudeText, sizeof(g_adfLatitudeText) },
    { 0, g_adfLongitudeText, sizeof(g_adfLongitudeText) },
    { 0, 0 }, // adfVisible
    0,
    { 0, 0 }, // efisActive
    { 0, 0 }, // efisLock
    { 0, 0 }, // efisType
    { 0, 0 }, // efisDensity
    { 0, 0 }, // efisDepth
    { 0, 4 }, // efisMode
    { 1, 1 },
    { 0, 0 }, // efisNavaid
    { 1, 1 },
    { 0, g_efisAltitudeText, 6 }
};

// GLOBAL: MAIN 0x2094f688
DialogField g_radioFields[radioFieldCount] = {
    { DIALOG_EDIT, offsetof(RadioDialog, nav1Frequency), DIALOG_NUMBER + NUMERIC_NAV_FREQUENCY, (void*)offsetof(GLOBAL, nav1_freq), 1 },
    { DIALOG_CHOICE, offsetof(RadioDialog, localizer), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, loc_select), 1 },
    { DIALOG_EDIT, offsetof(RadioDialog, nav2Frequency), DIALOG_NUMBER + NUMERIC_NAV_FREQUENCY, (void*)offsetof(GLOBAL, nav2_freq), 1 },
    { DIALOG_FLAG, offsetof(RadioDialog, vor2Visible), DIALOG_FLAG_CHAR, (void*)offsetof(GLOBAL, vor2_visible), 1 },
    { DIALOG_EDIT, offsetof(RadioDialog, transponder), DIALOG_NUMBER + NUMERIC_TRANSPONDER, (void*)offsetof(GLOBAL, transponder_code), 1 },
    { DIALOG_FLAG, offsetof(RadioDialog, adfVisible), DIALOG_FLAG_CHAR, (void*)offsetof(GLOBAL, adf_visible), 1 },
    { DIALOG_FLAG, offsetof(RadioDialog, efisActive), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, efis_active), 1 },
    { DIALOG_CHOICE, offsetof(RadioDialog, efisLock), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, efis_init_flag), 1 },
    { DIALOG_CHOICE, offsetof(RadioDialog, efisType), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, efis_type), 1 },
    { DIALOG_CHOICE, offsetof(RadioDialog, efisDensity), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, efis_density), 1 },
    { DIALOG_CHOICE, offsetof(RadioDialog, efisDepth), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, efis_depth), 1 },
    { DIALOG_CHOICE, offsetof(RadioDialog, efisMode), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, efis_mode), 1 },
    { DIALOG_CHOICE, offsetof(RadioDialog, efisNavaid), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, efis_navaid), 1 },
    { DIALOG_EDIT, offsetof(RadioDialog, efisAltitude), DIALOG_TRIMMED_NUMBER + NUMERIC_ALTITUDE, (void*)offsetof(GLOBAL, efis_altit), 1 }
};

// GLOBAL: MAIN 0x2094f7a0
DialogField g_courseFields[courseFieldCount] = {
    { DIALOG_EDIT, offsetof(RadioDialog, nav1Course), DIALOG_NUMBER + NUMERIC_COURSE, &g_nav1Course, 0 },
    { DIALOG_EDIT, offsetof(RadioDialog, nav2Course), DIALOG_NUMBER + NUMERIC_COURSE, &g_nav2Course, 0 }
};

// Not referenced in the retail image. The functions below write the positions.
// GLOBAL: MAIN 0x2094f7c8
DialogField g_positionFields[positionFieldCount] = {
    { DIALOG_EDIT, offsetof(RadioDialog, nav1Latitude), DIALOG_NUMBER + NUMERIC_LATITUDE, &g_nav1Position.lat, 0 },
    { DIALOG_EDIT, offsetof(RadioDialog, nav1Longitude), DIALOG_NUMBER + NUMERIC_LONGITUDE, &g_nav1Position.lon, 0 },
    { DIALOG_EDIT, offsetof(RadioDialog, nav2Latitude), DIALOG_NUMBER + NUMERIC_LATITUDE, &g_nav2Position.lat, 0 },
    { DIALOG_EDIT, offsetof(RadioDialog, nav2Longitude), DIALOG_NUMBER + NUMERIC_LONGITUDE, &g_nav2Position.lon, 0 },
    { DIALOG_EDIT, offsetof(RadioDialog, adfLatitude), DIALOG_NUMBER + NUMERIC_LATITUDE, &g_adfPosition.lat, 0 },
    { DIALOG_EDIT, offsetof(RadioDialog, adfLongitude), DIALOG_NUMBER + NUMERIC_LONGITUDE, &g_adfPosition.lon, 0 }
};

// Checks all controls, looks up the tuned stations and updates the controls that
// depend on them.
// Original: MAIN.DLL 0x20940da0
// FUNCTION: MAIN 0x20940da0
static int ValidateRadioDialog(RadioDialog* dialog)
{
    int error = ImportTable.utilities.link->readDialogFields(g_radioFields, radioFieldCount, dialog, 1);
    if (error == 0) {
        LoadVorStations(dialog);
        dialog->localizerConflict = g_localizerConflict;
        dialog->nav1Localizer = g_nav1Code & VOR_LOCALIZER;
        error = ParseAdfFrequency(&dialog->adfFrequency, &g_adfFrequency, &g_adfExtension);
        if (error == 0) {
            LoadNdbStation(dialog);
            if (ImportTable.global.state->adf_500_hz)
                FormatAdfFrequency(&dialog->adfFrequency, g_adfFrequency, g_adfExtension);
            error = CheckGaugeChoice(dialog);
            if (error == 0) {
                error = ImportTable.utilities.link->readDialogFields(g_courseFields, courseFieldCount, dialog, 0);
                if (error == 0) {
                    if (dialog->localizer.value >= 0 && dialog->localizer.value <= 2) {
                        if (dialog->efisLock.value >= 0 && dialog->efisLock.value <= 2) {
                            if (dialog->efisType.value >= 0 && dialog->efisType.value <= 2) {
                                if (dialog->efisDensity.value >= 0 && dialog->efisDensity.value <= 2) {
                                    if (dialog->efisDepth.value >= 0 && dialog->efisDepth.value <= 2) {
                                        if (dialog->efisMode.value != 2 && dialog->efisMode.value != 4) {
                                            dialog->efisMode.status = RADIO_ERROR_CHOICE;
                                            return -1;
                                        }
                                        if (dialog->efisNavaid.value >= 0 && dialog->efisNavaid.value <= 1) {
                                            if (g_radioDialog.efisNavaid.value == 0)
                                                g_radioDialog.efisMode.value = g_radioDialog.nav1Localizer ? 4 : 2;
                                            if (dialog->unknown1bc == 0) {
                                                if (dialog->nav1Localizer) {
                                                    dialog->efisModeEnabled[1] = 1;
                                                    dialog->efisModeEnabled[0] = 0;
                                                } else {
                                                    dialog->efisModeEnabled[0] = 1;
                                                    dialog->efisModeEnabled[1] = 0;
                                                }
                                                dialog->efisModeEnabled[0] = 1;
                                                if (dialog->nav1Signal > 0 && dialog->nav2Signal > 0) {
                                                    dialog->efisNavaidEnabled[0] = 1;
                                                    dialog->efisNavaidEnabled[1] = 1;
                                                } else if (dialog->nav1Signal > 0 && dialog->nav2Signal == 0) {
                                                    dialog->efisNavaidEnabled[0] = 1;
                                                    dialog->efisNavaidEnabled[1] = 0;
                                                } else if (dialog->nav1Signal == 0 && dialog->nav2Signal > 0) {
                                                    dialog->efisNavaidEnabled[0] = 0;
                                                    dialog->efisNavaidEnabled[1] = 1;
                                                } else {
                                                    dialog->efisModeEnabled[0] = 0;
                                                    dialog->efisNavaidEnabled[0] = 0;
                                                    dialog->efisNavaidEnabled[1] = 0;
                                                }
                                            }
                                            return 0;
                                        } else {
                                            dialog->efisType.status = RADIO_ERROR_CHOICE;
                                            return -1;
                                        }
                                    } else {
                                        dialog->efisDepth.status = RADIO_ERROR_CHOICE;
                                        return -1;
                                    }
                                } else {
                                    dialog->efisDensity.status = RADIO_ERROR_CHOICE;
                                    return -1;
                                }
                            } else {
                                dialog->efisType.status = RADIO_ERROR_CHOICE;
                                return -1;
                            }
                        } else {
                            dialog->efisLock.status = RADIO_ERROR_CHOICE;
                            return -1;
                        }
                    } else {
                        dialog->localizer.status = RADIO_ERROR_CHOICE;
                        return -1;
                    }
                }
            }
        }
    }
    return error;
}

// VOR 2 and ADF share one place on the panel.
// Original: MAIN.DLL 0x20941050
// FUNCTION: MAIN 0x20941050
static int CheckGaugeChoice(RadioDialog* dialog)
{
    int result = 0;

    if (dialog->hideSecondGauge == 0) {
        if (dialog->vor2Visible.value && dialog->adfVisible.value) {
            result = -1;
            dialog->vor2Visible.status = RADIO_ERROR_GAUGE;
            dialog->adfVisible.status = RADIO_ERROR_GAUGE;
        } else if (!dialog->vor2Visible.value && !dialog->adfVisible.value) {
            result = -1;
            dialog->vor2Visible.status = RADIO_ERROR_GAUGE;
            dialog->adfVisible.status = RADIO_ERROR_GAUGE;
        }
    } else if (dialog->hideSecondGauge == 1) {
        if (dialog->vor2Visible.value && dialog->adfVisible.value) {
            if (g_keepAdfGauge)
                dialog->vor2Visible.value = 0;
            else
                dialog->adfVisible.value = 0;
        }
    }
    return result;
}

// Writes an ADF frequency as text: "345", or "1345.5" with 500 Hz tuning. The
// extension holds the thousands in bits 8 to 11 and the tenths in bits 0 to 3.
// Original: MAIN.DLL 0x209410e0
// FUNCTION: MAIN 0x209410e0
static int FormatAdfFrequency(DialogEdit* field, unsigned short frequency, unsigned short extension)
{
    int result = 0;
    int position;
    int digit;

    if (ImportTable.global.state->adf_500_hz == 1) {
        digit = ((extension & 0xf00) | 0x3000) >> 8;
        if (digit < '0') {
            result = -1;
            field->status = RADIO_ERROR_INVALID;
        } else if (digit > '1') {
            result = -1;
            field->status = RADIO_ERROR_ABOVE_RANGE;
        }
        field->text[0] = (char)digit;
        position = 1;
    } else {
        position = 0;
    }
    if (result == 0) {
        int end = position + 3;
        int mask = 0xf00;
        int shift = 8;
        while (position < end) {
            digit = ((frequency & mask) >> shift) | '0';
            if (digit < '0' || digit > '9') {
                result = -1;
                field->status = RADIO_ERROR_INVALID;
                break;
            }
            field->text[position] = (char)digit;
            mask >>= 4;
            shift -= 4;
            ++position;
        }
        if (result == 0 && ImportTable.global.state->adf_500_hz == 1) {
            field->text[4] = '.';
            digit = (extension & 0xf) | '0';
            if (digit < '0' || digit > '9') {
                result = -1;
                field->status = RADIO_ERROR_INVALID;
            }
            field->text[5] = (char)digit;
            field->text[6] = '\0';
        } else if (result == 0) {
            field->text[3] = '\0';
        }
        if (result == 0)
            field->status = 0;
    }
    if (ImportTable.global.state->adf_500_hz == 1 && field->text[0] == '0')
        ImportTable.api.link->string_copy(field->text, field->text + 1);
    return result;
}

// Converts the text of an ADF frequency to BCD. Three digits are kHz. With 500 Hz
// tuning a leading 0 or 1 for the thousands and a decimal may be added.
// Original: MAIN.DLL 0x20941230
// FUNCTION: MAIN 0x20941230
static int ParseAdfFrequency(DialogEdit* field, unsigned short* frequency, unsigned short* extension)
{
    int point = -1;
    int start;
    int length;
    int first;
    int last;
    int i;
    unsigned char digit;

    for (i = 0; field->text[i]; ++i) {
        if (field->text[i] != ' ' && field->text[i] != '.' && field->text[i] != '\t'
            && (field->text[i] < '0' || field->text[i] > '9')) {
            field->status = RADIO_ERROR_INVALID;
            return -1;
        }
    }
    if (i == 0) {
        field->status = RADIO_ERROR_EMPTY;
        return -1;
    }
    for (i = 0; field->text[i] == ' ' || field->text[i] == '\t'; ++i)
        ;
    start = i;
    for (i = 0; field->text[start + i]; ++i) {
        if (field->text[start + i] == '.') {
            if (ImportTable.global.state->adf_500_hz != 1) {
                field->status = RADIO_ERROR_INVALID;
                return -1;
            }
            point = i;
        }
    }
    length = i;
    if (length < 3) {
        field->status = RADIO_ERROR_TOO_SHORT;
        return -1;
    }
    if (length > 6) {
        field->status = RADIO_ERROR_TOO_LONG;
        return -1;
    }
    if (point != -1) {
        if (point > 4 || point < 3) {
            field->status = RADIO_ERROR_POINT;
            return -1;
        }
    } else if (length > 4) {
        field->status = RADIO_ERROR_TOO_LONG;
        return -1;
    }
    if (point == 3 && length == 6) {
        field->status = RADIO_ERROR_POINT;
        return -1;
    }

    *frequency = 0;
    *extension = 0;
    if (ImportTable.global.state->adf_500_hz == 1) {
        if (point == 4 || (point == -1 && length == 4)) {
            first = start + 1;
            *extension = field->text[start] & 0xf;
            if (*extension > 1) {
                field->status = RADIO_ERROR_ABOVE_RANGE;
                return -1;
            }
            *extension <<= 8;
        } else {
            first = start;
        }
    } else {
        first = start;
    }
    if (point == -1)
        last = start + length;
    else
        last = start + point;
    for (i = first; i < last; ++i) {
        if (field->text[i] < '0' || field->text[i] > '9') {
            field->status = RADIO_ERROR_INVALID;
            return -1;
        }
        *frequency <<= 4;
        digit = field->text[i] & 0xf;
        *frequency += digit;
    }
    if (*extension == 0x100 && *frequency > 0x699) {
        field->status = RADIO_ERROR_MAXIMUM;
        return -1;
    }
    if (*extension == 0) {
        if (*frequency < 0x200) {
            field->status = RADIO_ERROR_MINIMUM;
            return -1;
        }
        if (*frequency > 0x999) {
            field->status = RADIO_ERROR_MAXIMUM;
            return -1;
        }
    }
    if (last == start + point) {
        for (i = start + point + 1; i < start + length; ++i) {
            if (field->text[i] < '0' || field->text[i] > '9') {
                field->status = RADIO_ERROR_INVALID;
                return -1;
            }
            digit = field->text[i] & 0xf;
            *extension += digit;
        }
    }
    field->status = 0;
    return 0;
}

// Shows the stations tuned on NAV 1 and NAV 2.
// Original: MAIN.DLL 0x20941510
// FUNCTION: MAIN 0x20941510
static int LoadVorStations(RadioDialog* dialog)
{
    unsigned short frequency;
    unsigned char code;

    ImportTable.numeric.link->parseValue(dialog->nav1Frequency.text, NUMERIC_NAV_FREQUENCY, &frequency);
    LoadVorStation(frequency, dialog->nav1Name, dialog->nav1Ident, dialog->nav1Latitude.text,
        dialog->nav1Longitude.text, &dialog->nav1Signal, &code);
    g_localizerConflict = (unsigned short)ImportTable.global.state->loc_conflict;
    g_nav1Code = code;
    ImportTable.numeric.link->parseValue(dialog->nav2Frequency.text, NUMERIC_NAV_FREQUENCY, &frequency);
    LoadVorStation(frequency, dialog->nav2Name, dialog->nav2Ident, dialog->nav2Latitude.text,
        dialog->nav2Longitude.text, &dialog->nav2Signal, &code);
    return 0;
}

// Shows the station tuned on the ADF.
// Original: MAIN.DLL 0x209415c0
// FUNCTION: MAIN 0x209415c0
static int LoadNdbStation(RadioDialog* dialog)
{
    ADF_INFO_STRUCTURE station;
    int error;

    error = FindNdbStation(g_adfFrequency, g_adfExtension, &ImportTable.global.state->plane0time.lla, &station);
    ImportTable.api.link->string_copy(dialog->adfName, station.name);
    ImportTable.api.link->string_copy(dialog->adfIdent, station.ident);
    dialog->adfSignal = station.signal_strength;
    if (error) {
        ImportTable.api.link->string_copy(dialog->adfLatitude.text, "");
        ImportTable.api.link->string_copy(dialog->adfLongitude.text, "");
    } else {
        ImportTable.numeric.link->formatValue(&station.lla.lat, NUMERIC_LATITUDE, dialog->adfLatitude.text);
        ImportTable.numeric.link->formatValue(&station.lla.lon, NUMERIC_LONGITUDE, dialog->adfLongitude.text);
    }
    return error;
}

// Looks up a VOR or ILS station. The copied values are undefined if there is none.
// Original: MAIN.DLL 0x209416a0
// FUNCTION: MAIN 0x209416a0
static int LoadVorStation(unsigned short frequency, char* name, char* ident, char* latitude, char* longitude,
    unsigned short* signal, unsigned char* code)
{
    VOR_INFO_STRUCTURE station;
    int error;

    ImportTable.global.state->loc_conflict = 0;
    error = FindVorStation(frequency, &ImportTable.global.state->plane0time.lla, &station);
    ImportTable.api.link->string_copy(name, station.vor_name);
    ImportTable.api.link->string_copy(ident, station.ident);
    *signal = station.signal_strength;
    *code = (unsigned char)station.code;
    if (error) {
        ImportTable.api.link->string_copy(latitude, "");
        ImportTable.api.link->string_copy(longitude, "");
    } else {
        ImportTable.numeric.link->formatValue(&station.lla.lat, NUMERIC_LATITUDE, latitude);
        ImportTable.numeric.link->formatValue(&station.lla.lon, NUMERIC_LONGITUDE, longitude);
    }
    return 0;
}
