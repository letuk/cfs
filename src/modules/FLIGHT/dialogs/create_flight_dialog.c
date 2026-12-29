#include "dialogs/dialogs.h"

// Parameter block of dialog 0x1101. The dialog module stores the result in the
// first member and calls back through the function pointers.
typedef struct CreateFlightDialog {
    int result;
    int (*initialize)(void* dialog);
    int (*save)(struct CreateFlightDialog* dialog);
    int (*selectAircraft)(struct CreateFlightDialog* dialog);
    int (*selectLocation)(struct CreateFlightDialog* dialog);
    int (*selectWeather)(struct CreateFlightDialog* dialog);
    int (*selectTime)(struct CreateFlightDialog* dialog);
    char* aircraft; // +0x1c
    char* location; // +0x20
    char* weather; // +0x24
    char* time; // +0x28
    int complete; // +0x2c, aircraft and location are selected.
    int aircraftSelected; // +0x30
    int locationSelected; // +0x34
} CreateFlightDialog;
typedef char CheckCreateFlightDialog[sizeof(CreateFlightDialog) == 0x38 ? 1 : -1];

// Texts allocated by FACILITIES.DLL.
typedef struct AirportSelection {
    char* region;
    char* country;
    char* state;
    char* city;
    char* airport;
    char* runway;
} AirportSelection;

#define VISIBILITY_UNLIMITED 40

// GLOBAL: FLIGHT 0x2075d880
AirportSelection g_airport;
// Never written. Retail passes it where a flight is saved without a description.
// GLOBAL: FLIGHT 0x2075d898
char g_emptyText[1];
// GLOBAL: FLIGHT 0x2075d9a8
char g_flightDescription[0x800];
// GLOBAL: FLIGHT 0x2075ee20
char g_weatherText[0x800];

void DescribeFlight(const CreateFlightDialog* dialog, char* text); // 0x20751310
int SelectFlightAircraft(CreateFlightDialog* dialog); // 0x207515b0
int SelectFlightLocation(CreateFlightDialog* dialog); // 0x20751630
int SelectFlightWeather(CreateFlightDialog* dialog); // 0x20751820
int SelectFlightTime(CreateFlightDialog* dialog); // 0x20751840
int SaveCreatedFlight(CreateFlightDialog* dialog); // 0x20751890
void DescribeWeather(void); // 0x207518b0

// The current flight is saved under a temporary name first and restored if the
// user cancels. Retail never initializes CreateFlightDialog::time, although
// SelectFlightTime and the cleanup below release it.
// Original: FLIGHT.DLL 0x20751040
// FUNCTION: FLIGHT 0x20751040
int ShowCreateFlightDialog(void)
{
    CreateFlightDialog dialog;
    FlightReference flight;
    char title[] = "Dialog Temporary";
    char currentPath[MAX_PATH];
    char lastTitle[256];
    char folder[MAX_PATH];

    ImportTable.api.link->resource_string_get(IDS_PILOTS_FOLDER, folder, sizeof(folder));
    ImportTable.api.link->file_path_make(flight.path, 0, folder, title);
    flight.type = TYPE_FLIGHT;
    ImportTable.api.link->string_copy(currentPath, g_currentFlight.path);
    SaveFlight(title, g_emptyText);

    dialog.result = 0;
    dialog.initialize = AcceptDialog;
    dialog.save = SaveCreatedFlight;
    dialog.selectAircraft = SelectFlightAircraft;
    dialog.selectLocation = SelectFlightLocation;
    dialog.selectWeather = SelectFlightWeather;
    dialog.selectTime = SelectFlightTime;
    ImportTable.api.link->resource_string_get_alloc(IDS_NO_AIRCRAFT, &dialog.aircraft);
    ImportTable.api.link->resource_string_get_alloc(IDS_NO_LOCATION, &dialog.location);
    dialog.weather = g_weatherText;
    DescribeWeather();
    dialog.complete = 0;
    dialog.aircraftSelected = 0;
    dialog.locationSelected = 0;
    ImportTable.api.link->dialog_show(DIALOG_CREATE_FLIGHT, &dialog);

    if (dialog.result) {
        DescribeFlight(&dialog, g_flightDescription);
        ImportTable.api.link->resource_string_get(IDS_LAST_CREATED_FLIGHT, lastTitle, sizeof(lastTitle));
        SaveFlight(lastTitle, g_flightDescription);
    } else {
        LoadFlight(&flight);
        ImportTable.global.state->desired_altitude_set = 0;
        ImportTable.global.state->desired_heading_set = 0;
        ImportTable.global.state->desired_heading = 0;
        ImportTable.global.state->desired_altitude.f = 0;
        ImportTable.global.state->desired_altitude.i = 0;
        ImportTable.api.link->string_copy(g_currentFlight.path, currentPath);
    }

    ImportTable.api.link->file_delete(flight.path, flight.type);
    g_flightDescription[0] = '\0';
    ImportTable.api.link->memory_free(&dialog.aircraft);
    ImportTable.api.link->memory_free(&dialog.location);
    ImportTable.api.link->memory_free(&dialog.time);
    if (g_airport.region)
        ImportTable.api.link->memory_free(&g_airport.region);
    if (g_airport.country)
        ImportTable.api.link->memory_free(&g_airport.country);
    if (g_airport.state)
        ImportTable.api.link->memory_free(&g_airport.state);
    if (g_airport.city)
        ImportTable.api.link->memory_free(&g_airport.city);
    if (g_airport.airport)
        ImportTable.api.link->memory_free(&g_airport.airport);
    if (g_airport.runway)
        ImportTable.api.link->memory_free(&g_airport.runway);
    return dialog.result;
}

// Original: FLIGHT.DLL 0x20751310
// FUNCTION: FLIGHT 0x20751310
void DescribeFlight(const CreateFlightDialog* dialog, char* text)
{
    char label[256];

    ImportTable.api.link->resource_string_get(IDS_CREATED_FLIGHT, text, sizeof(label));
    ImportTable.api.link->resource_string_get(IDS_AIRCRAFT, label, sizeof(label));
    ImportTable.api.link->string_concatenate(text, label);
    ImportTable.api.link->string_concatenate(text, dialog->aircraft);
    ImportTable.api.link->resource_string_get(IDS_LOCATION, label, sizeof(label));
    ImportTable.api.link->string_concatenate(text, label);
    if (g_airport.region) {
        ImportTable.api.link->resource_string_get(IDS_REGION, label, sizeof(label));
        ImportTable.api.link->string_concatenate(text, label);
        ImportTable.api.link->string_concatenate(text, g_airport.region);
    }
    if (g_airport.country) {
        ImportTable.api.link->resource_string_get(IDS_COUNTRY, label, sizeof(label));
        ImportTable.api.link->string_concatenate(text, label);
        ImportTable.api.link->string_concatenate(text, g_airport.country);
    }
    if (g_airport.state) {
        ImportTable.api.link->resource_string_get(IDS_STATE, label, sizeof(label));
        ImportTable.api.link->string_concatenate(text, label);
        ImportTable.api.link->string_concatenate(text, g_airport.state);
    }
    if (g_airport.city) {
        ImportTable.api.link->resource_string_get(IDS_CITY, label, sizeof(label));
        ImportTable.api.link->string_concatenate(text, label);
        ImportTable.api.link->string_concatenate(text, g_airport.city);
    }
    if (g_airport.airport) {
        ImportTable.api.link->resource_string_get(IDS_AIRPORT, label, sizeof(label));
        ImportTable.api.link->string_concatenate(text, label);
        ImportTable.api.link->string_concatenate(text, g_airport.airport);
    }
    ImportTable.api.link->resource_string_get(IDS_WEATHER, label, sizeof(label));
    ImportTable.api.link->string_concatenate(text, label);
    ImportTable.api.link->string_concatenate(text, dialog->weather);
    ImportTable.api.link->resource_string_get(IDS_TIME_OF_DAY, label, sizeof(label));
    ImportTable.api.link->string_concatenate(text, label);
    ImportTable.api.link->string_concatenate(text, dialog->time);
}

// Original: FLIGHT.DLL 0x207515a0
// FUNCTION: FLIGHT 0x207515a0
int AcceptDialog(void* dialog)
{
    return 0;
}

// Original: FLIGHT.DLL 0x207515b0
// FUNCTION: FLIGHT 0x207515b0
int SelectFlightAircraft(CreateFlightDialog* dialog)
{
    char name[MAX_PATH];

    if (ImportTable.main.link->selectAircraft()) {
        dialog->aircraftSelected = 1;
        dialog->complete = dialog->aircraftSelected && dialog->locationSelected;
        ImportTable.aircraft.link->getName(&ImportTable.global.state->acc_plane0, 1, name, sizeof(name));
        ImportTable.api.link->memory_free(&dialog->aircraft);
        dialog->aircraft = ImportTable.api.link->string_duplicate(name);
    }
    return 0;
}

// Original: FLIGHT.DLL 0x20751630
// FUNCTION: FLIGHT 0x20751630
int SelectFlightLocation(CreateFlightDialog* dialog)
{
    AirportSelection previous;
    char* text;
    int length;
    char position[36];

    previous.region = g_airport.region;
    previous.country = g_airport.country;
    previous.state = g_airport.state;
    previous.city = g_airport.city;
    previous.airport = g_airport.airport;
    previous.runway = g_airport.runway;
    if (ImportTable.facilityData.link->selectAirport(&g_airport, position)) {
        if (previous.region)
            ImportTable.api.link->memory_free(&previous.region);
        if (previous.country)
            ImportTable.api.link->memory_free(&previous.country);
        if (previous.state)
            ImportTable.api.link->memory_free(&previous.state);
        if (previous.city)
            ImportTable.api.link->memory_free(&previous.city);
        if (previous.airport)
            ImportTable.api.link->memory_free(&previous.airport);
        if (previous.runway)
            ImportTable.api.link->memory_free(&previous.runway);

        dialog->locationSelected = 1;
        dialog->complete = dialog->aircraftSelected && dialog->locationSelected;
        length = ImportTable.api.link->string_length(g_airport.airport);
        length += ImportTable.api.link->string_length(g_airport.runway);
        if (length) {
            ImportTable.api.link->memory_alloc(1, length + 6, &text, 1);
            if (g_airport.airport) {
                ImportTable.api.link->string_concatenate(text, g_airport.airport);
                ImportTable.api.link->string_concatenate(text, " ");
            }
            if (g_airport.runway)
                ImportTable.api.link->string_concatenate(text, g_airport.runway);
        } else {
            ImportTable.api.link->resource_string_get_alloc(IDS_NO_AIRPORT_INFORMATION, &text);
        }
        ImportTable.api.link->memory_free(&dialog->location);
        dialog->location = text;
        ImportTable.main.link->updateTimeZone(0, ImportTable.global.state->zulu_day);
    }
    return 0;
}

// Original: FLIGHT.DLL 0x20751820
// FUNCTION: FLIGHT 0x20751820
int SelectFlightWeather(CreateFlightDialog* dialog)
{
    if (ImportTable.main.link->showWeatherDialog())
        DescribeWeather();
    return 0;
}

// Original: FLIGHT.DLL 0x20751840
// FUNCTION: FLIGHT 0x20751840
int SelectFlightTime(CreateFlightDialog* dialog)
{
    if (ImportTable.main.link->showClockDialog()) {
        ImportTable.api.link->memory_free(&dialog->time);
        dialog->time = ImportTable.api.link->string_duplicate(ImportTable.main.link->formatClock());
    }
    return 0;
}

// Original: FLIGHT.DLL 0x20751890
// FUNCTION: FLIGHT 0x20751890
int SaveCreatedFlight(CreateFlightDialog* dialog)
{
    DescribeFlight(dialog, g_flightDescription);
    ShowSaveFlightDialog();
    return 0;
}

// Writes the surface wind and the visibility to g_weatherText.
// Original: FLIGHT.DLL 0x207518b0
// FUNCTION: FLIGHT 0x207518b0
void DescribeWeather(void)
{
    char* format;
    char velocity[12];
    char direction[12];
    char* text;
    unsigned miles;
    unsigned hundredths;
    unsigned fraction = 0;

    g_weatherText[0] = '\0';
    if (ImportTable.global.state->global_winds.wnd_surf_vel == 0) {
        ImportTable.api.link->resource_string_get(IDS_WIND_CALM, g_weatherText,
            sizeof(g_weatherText) - ImportTable.api.link->string_length(g_weatherText));
    } else if (ImportTable.global.state->global_winds.wnd_surf_vel <= 5) {
        ImportTable.api.link->resource_string_get(IDS_WIND_LIGHT, g_weatherText,
            sizeof(g_weatherText) - ImportTable.api.link->string_length(g_weatherText));
    } else {
        ImportTable.numeric.link->formatValue(&ImportTable.global.state->global_winds.wnd_surf_dir, NUMBER_MAGNETIC_COURSE, direction);
        ImportTable.numeric.link->formatValue(&ImportTable.global.state->global_winds.wnd_surf_vel, NUMBER_THREE_DIGITS, velocity);
        ImportTable.api.link->resource_string_get_alloc(IDS_WIND, &format);
        wsprintfA(g_weatherText, format, direction, velocity);
        ImportTable.api.link->memory_free(&format);
    }

    text = g_weatherText + ImportTable.api.link->string_length(g_weatherText);
    miles = ImportTable.global.state->global_visib.visib / 100;
    hundredths = ImportTable.global.state->global_visib.visib % 100;
    if (miles > VISIBILITY_UNLIMITED) {
        ImportTable.api.link->resource_string_get(IDS_VISIBILITY_UNLIMITED, text,
            sizeof(g_weatherText) - ImportTable.api.link->string_length(g_weatherText));
    } else if (miles > 3) {
        ImportTable.api.link->resource_string_get_alloc(IDS_VISIBILITY, &format);
        wsprintfA(text, format, miles);
    } else {
        // Round to quarters.
        if (hundredths >= 13) {
            if (hundredths < 38)
                fraction = 25;
            else if (hundredths < 63)
                fraction = 50;
            else if (hundredths < 88)
                fraction = 75;
            else
                ++miles;
        }
        ImportTable.api.link->resource_string_get_alloc(IDS_VISIBILITY_FRACTION, &format);
        wsprintfA(text, format, miles, fraction);
    }
}
