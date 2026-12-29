// Module functions of all gauge modules.

// GLOBAL: BF109E 0x20b06cf4
// GLOBAL: FW190A 0x20cb6474
// GLOBAL: P47D 0x20ec6ef8
// GLOBAL: P51D 0x20fc6bd8
int g_moduleUsers;

// Original: BF109e.gau 0x20b01a50
// Original: FW190a.gau 0x20cb16f0
// Original: P47d.gau 0x20ec1b10
// Original: P51d.gau 0x20fc1ad0
// FUNCTION: BF109E 0x20b01a50
// FUNCTION: FW190A 0x20cb16f0
// FUNCTION: P47D 0x20ec1b10
// FUNCTION: P51D 0x20fc1ad0
void ModuleInit(void)
{
    ++g_moduleUsers;
}

// Original: BF109e.gau 0x20b01a60
// Original: FW190a.gau 0x20cb1700
// Original: P47d.gau 0x20ec1b20
// Original: P51d.gau 0x20fc1ae0
// FUNCTION: BF109E 0x20b01a60
// FUNCTION: FW190A 0x20cb1700
// FUNCTION: P47D 0x20ec1b20
// FUNCTION: P51D 0x20fc1ae0
void ModuleDeinit(void)
{
    --g_moduleUsers;
}
