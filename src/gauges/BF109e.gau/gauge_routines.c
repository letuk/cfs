// Routines in the headers of all gauges. They always process the elements of the first gauge
// of the module.

// Original: BF109e.gau 0x20b01a70
// FUNCTION: BF109E 0x20b01a70
static void QueryGauge(void)
{
    element_list_query(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01a90
// FUNCTION: BF109E 0x20b01a90
static void InstallGauge(void* resource_file_handle)
{
    element_list_install(*Linkage.gauge_header_ptr[0]->elements_list, resource_file_handle);
}

// Original: BF109e.gau 0x20b01ab0
// FUNCTION: BF109E 0x20b01ab0
static void InitializeGauge(void)
{
    element_list_initialize(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01ad0
// FUNCTION: BF109E 0x20b01ad0
static void UpdateGauge(void)
{
    element_list_update(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01af0
// FUNCTION: BF109E 0x20b01af0
static void GenerateGauge(unsigned int phase)
{
    element_list_generate(*Linkage.gauge_header_ptr[0]->elements_list, phase);
}

// Original: BF109e.gau 0x20b01b10
// FUNCTION: BF109E 0x20b01b10
static void DrawGauge(void)
{
    element_list_plot(*Linkage.gauge_header_ptr[0]->elements_list);
}

// Original: BF109e.gau 0x20b01b30
// FUNCTION: BF109E 0x20b01b30
static void KillGauge(void)
{
    element_list_kill(*Linkage.gauge_header_ptr[0]->elements_list);
}
