// Routines in the headers of all gauges. They always process the elements of the first gauge
// of the module.

// Original: BF109e.gau 0x20b01a70
// Original: FW190a.gau 0x20cb1710
// Original: P47d.gau 0x20ec1b30
// Original: P51d.gau 0x20fc1af0
// FUNCTION: BF109E 0x20b01a70
// FUNCTION: FW190A 0x20cb1710
// FUNCTION: P47D 0x20ec1b30
// FUNCTION: P51D 0x20fc1af0
static void QueryGauge(void)
{
    element_list_query(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01a90
// Original: FW190a.gau 0x20cb1730
// Original: P47d.gau 0x20ec1b50
// Original: P51d.gau 0x20fc1b10
// FUNCTION: BF109E 0x20b01a90
// FUNCTION: FW190A 0x20cb1730
// FUNCTION: P47D 0x20ec1b50
// FUNCTION: P51D 0x20fc1b10
static void InstallGauge(void* resource_file_handle)
{
    element_list_install(*Linkage.gauge_header_ptr[0]->elements_list, resource_file_handle);
}

// Original: BF109e.gau 0x20b01ab0
// Original: FW190a.gau 0x20cb1750
// Original: P47d.gau 0x20ec1b70
// Original: P51d.gau 0x20fc1b30
// FUNCTION: BF109E 0x20b01ab0
// FUNCTION: FW190A 0x20cb1750
// FUNCTION: P47D 0x20ec1b70
// FUNCTION: P51D 0x20fc1b30
static void InitializeGauge(void)
{
    element_list_initialize(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01ad0
// Original: FW190a.gau 0x20cb1770
// Original: P47d.gau 0x20ec1b90
// Original: P51d.gau 0x20fc1b50
// FUNCTION: BF109E 0x20b01ad0
// FUNCTION: FW190A 0x20cb1770
// FUNCTION: P47D 0x20ec1b90
// FUNCTION: P51D 0x20fc1b50
static void UpdateGauge(void)
{
    element_list_update(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01af0
// Original: FW190a.gau 0x20cb1790
// Original: P47d.gau 0x20ec1bb0
// Original: P51d.gau 0x20fc1b70
// FUNCTION: BF109E 0x20b01af0
// FUNCTION: FW190A 0x20cb1790
// FUNCTION: P47D 0x20ec1bb0
// FUNCTION: P51D 0x20fc1b70
static void GenerateGauge(unsigned int phase)
{
    element_list_generate(*Linkage.gauge_header_ptr[0]->elements_list, phase);
}

// Original: BF109e.gau 0x20b01b10
// Original: FW190a.gau 0x20cb17b0
// Original: P47d.gau 0x20ec1bd0
// Original: P51d.gau 0x20fc1b90
// FUNCTION: BF109E 0x20b01b10
// FUNCTION: FW190A 0x20cb17b0
// FUNCTION: P47D 0x20ec1bd0
// FUNCTION: P51D 0x20fc1b90
static void DrawGauge(void)
{
    element_list_plot(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01b30
// Original: FW190a.gau 0x20cb17d0
// Original: P47d.gau 0x20ec1bf0
// Original: P51d.gau 0x20fc1bb0
// FUNCTION: BF109E 0x20b01b30
// FUNCTION: FW190A 0x20cb17d0
// FUNCTION: P47D 0x20ec1bf0
// FUNCTION: P51D 0x20fc1bb0
static void KillGauge(void)
{
    element_list_kill(*Linkage.gauge_header_ptr[0]->elements_list);
}
