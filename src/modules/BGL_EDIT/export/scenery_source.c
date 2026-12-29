#include "export/scenery_source.h"

// The original included a header that is not identified. Without its declarations VC5 orders the
// operands of the label expressions differently.
#include <io.h>
#include <stdio.h>
#include <string.h>

typedef struct ObjectCode {
    char name[20];
    char id[4];
} ObjectCode;

// GLOBAL: BGL_EDIT 0x206ab840
ObjectCode g_objectCodes[] = {
    { "BrAmb", "4000" },
    { "BrFireTr", "4001" },
    { "BrGasTr", "4002" },
    { "Br_apt0", "4025" },
    { "Br_apt1", "4026" },
    { "Br_apt2", "4027" },
    { "Br_apt3", "4028" },
    { "Br_apt4", "4029" },
    { "Br_bl0", "4030" },
    { "Br_bl1", "4031" },
    { "Br_hse0", "4032" },
    { "Br_hse1", "4033" },
    { "Br_hse2", "4034" },
    { "Br_hse3", "4035" },
    { "Br_hse4", "4036" },
    { "Br_hse5", "4037" },
    { "barn0", "4038" },
    { "barn1", "4039" },
    { "bridge0", "4041" },
    { "bridge1", "4042" },
    { "church0", "4043" },
    { "church1", "4044" },
    { "doveCot0", "4045" },
    { "doveCot1", "4046" },
    { "doveCot2", "4047" },
    { "crane", "4048" },
    { "AAA_gun", "4050" },
    { "Howitzer", "4051" },
    { "AirFld4", "4054" },
    { "AirFld1", "4055" },
    { "AirFld2", "4056" },
    { "AirFld3", "4057" },
    { "CtrlTwer", "4058" },
    { "Hanger0", "4059" },
    { "Hanger1", "4060" },
    { "revntmnt", "4061" },
    { "sandbags", "4062" },
    { "windsock", "4063" },
    { "barracks", "4064" },
    { "Br_radar", "4070" },
    { "factory0", "4071" },
    { "factory1", "4072" },
    { "factory2", "4073" },
    { "factory3", "4074" },
    { "factory4", "4075" },
    { "lighthse", "4076" },
    { "OilTank0", "4077" },
    { "OilTank1", "4078" },
    { "pier0", "4079" },
    { "pier1", "4080" },
    { "shed0", "4081" },
    { "shed1", "4082" },
    { "smkstak0", "4083" },
    { "smkstak1", "4084" },
    { "smkstak2", "4085" },
    { "smkstak3", "4086" },
    { "wrhse0", "4087" },
    { "wrhse1", "4088" },
    { "wrhse2", "4089" },
    { "tent_rnd", "4090" },
    { "tent0", "4091" },
    { "tent1", "4092" },
    { "tent2", "4093" },
    { "Building1", "4100" },
    { "Building2", "4101" },
    { "Building3", "4102" },
    { "Building4", "4103" },
    { "Building5", "4104" },
    { "Building6", "4105" },
    { "Building7", "4106" },
    { "Building8", "4107" },
    { "Building9", "4108" },
    { "ShBarBall", "4120" },
    { "ShCargo_nw", "4121" },
    { "ShDest_nw", "4122" },
    { "ShEboat_nw", "4123" },
    { "ShGun_nw", "4124" },
    { "ShLaun_nw", "4125" },
    { "ShLndCra_nw", "4126" },
    { "ShMrchmn_nw", "4127" },
    { "ShRivBar_nw", "4128" },
    { "ShSub_nw", "4129" },
    { "ShTraw_nw", "4130" },
    { "ShTug_nw", "4131" },
    { "TrBoxCr1", "4135" },
    { "TrBoxCr2", "4136" },
    { "TrBoxCr3", "4137" },
    { "TrFlatCr", "4138" },
    { "TrLoco", "4139" },
    { "TrTankCr", "4140" },
    { "ST1", "4141" },
    { "Lon_1", "4150" },
    { "Lon_2", "4151" },
    { "Lon_3", "4152" },
    { "Lon_4", "4153" },
    { "Lon_5", "4154" },
    { "Lon_6", "4155" },
    { "Lon_7", "4156" },
    { "Lon_8", "4157" },
    { "Lon_9", "4158" },
    { "Lon_10", "4159" },
    { "Lon_11", "4160" },
    { "Lon_12", "4161" },
    { "Lon_13", "4162" },
    { "Lon_14", "4163" },
    { "Lon_15", "4164" },
    { "Lon_16", "4165" },
    { "Lon_17", "4166" },
    { "Lon_18", "4167" },
    { "Lon_19", "4168" },
    { "Lon_20", "4169" },
    { "Mark_1", "4170" },
    { "Mark_2", "4171" },
    { "Mark_3", "4172" },
    { "Mark_4", "4173" },
    { "Mark_5", "4174" },
    { "Mark_6", "4175" },
    { "Mark_7", "4176" },
    { "Mark_8", "4177" },
    { "Spitfire_MkI", "4182" },
    { "GeHalfTr", "4200" },
    { "GeKubelw", "4201" },
    { "GeAmb", "4202" },
    { "GeFireTr", "4203" },
    { "GeGasTr", "4204" },
    { "GeLTruck", "4205" },
    { "GeFlak1", "4206" },
    { "GeFlak2", "4207" },
    { "GeStaff", "4208" },
    { "GeBlitz", "4209" },
    { "GeTrCa", "4210" },
    { "GeArmCar", "4211" },
    { "GeTiger", "4212" },
    { "GePanth", "4213" },
    { "GeWespe", "4214" },
    { "Gr_apt0", "4225" },
    { "Gr_apt1", "4226" },
    { "Gr_apt2", "4227" },
    { "Gr_apt3", "4228" },
    { "Gr_apt4", "4229" },
    { "Gr_bl0", "4230" },
    { "Gr_bl1", "4231" },
    { "Gr_hse0", "4232" },
    { "Gr_hse1", "4233" },
    { "Gr_hse2", "4234" },
    { "Gr_hse3", "4235" },
    { "Gr_hse4", "4236" },
    { "Gr_hse5", "4237" },
    { "barn0", "4238" },
    { "barn1", "4239" },
    { "bridge0", "4240" },
    { "bridge1", "4241" },
    { "church0", "4242" },
    { "church1", "4243" },
    { "crane", "4248" },
    { "AAA_gun", "4250" },
    { "Howitzer", "4251" },
    { "AirFld4", "4254" },
    { "AirFld1", "4255" },
    { "AirFld2", "4256" },
    { "AirFld3", "4257" },
    { "CtrlTwer", "4258" },
    { "Hanger0", "4259" },
    { "Hanger1", "4260" },
    { "revntmnt", "4261" },
    { "sandbags", "4262" },
    { "barracks", "4263" },
    { "windsock", "4264" },
    { "Br_radar", "4270" },
    { "factory0", "4271" },
    { "factory1", "4272" },
    { "factory2", "4273" },
    { "factory3", "4274" },
    { "factory4", "4275" },
    { "lighthse", "4276" },
    { "OilTank0", "4277" },
    { "OilTank1", "4278" },
    { "pier0", "4279" },
    { "pier1", "4280" },
    { "shed0", "4281" },
    { "shed1", "4282" },
    { "smkstak0", "4283" },
    { "smkstak1", "4284" },
    { "smkstak2", "4285" },
    { "smkstak3", "4286" },
    { "wrhse0", "4287" },
    { "wrhse1", "4288" },
    { "wrhse2", "4289" },
    { "tent_rnd", "4290" },
    { "tent0", "4291" },
    { "tent1", "4292" },
    { "tent2", "4293" },
    { "Building1", "4300" },
    { "Building2", "4301" },
    { "Building3", "4302" },
    { "Building4", "4303" },
    { "Building5", "4304" },
    { "Building6", "4305" },
    { "Building7", "4306" },
    { "Building8", "4307" },
    { "Building9", "4308" },
    { "ShBarBall", "4320" },
    { "ShCargo_nw", "4321" },
    { "ShDest_nw", "4322" },
    { "ShEboat_nw", "4323" },
    { "ShGun_nw", "4324" },
    { "ShLaun_nw", "4325" },
    { "ShLndCra_nw", "4326" },
    { "ShMrchmn_nw", "4327" },
    { "ShRivBar_nw", "4328" },
    { "ShSub_nw", "4329" },
    { "ShTraw_nw", "4330" },
    { "ShTug_nw", "4331" },
    { "TrBoxCr1", "4335" },
    { "TrBoxCr2", "4336" },
    { "TrBoxCr3", "4337" },
    { "TrFlatCr", "4338" },
    { "TrLoco", "4339" },
    { "TrTankCr", "4340" },
    { "ST1", "4341" },
    { "Ber_1", "4350" },
    { "Ber_2", "4351" },
    { "Ber_3", "4352" },
    { "Ber_4", "4353" },
    { "Mark_1", "4354" },
    { "Mark_2", "4355" },
    { "Mark_3", "4356" },
    { "Mark_4", "4357" },
    { "Mark_5", "4358" },
    { "Mark_6", "4359" },
    { "Mark_7", "4360" },
    { "Mark_8", "4361" },
    { "Bf109e", "4381" },
    { "Me262a", "4382" },
    { "Me163", "4383" },
    { "Ju88a", "4387" },
    { "Am75mm", "4400" },
    { "AmAmb", "4401" },
    { "AmArmCar", "4402" },
    { "AmFireTr", "4403" },
    { "AmFordTr", "4404" },
    { "AmGasTr", "4405" },
    { "AmJeep", "4406" },
    { "AmRockLa", "4407" },
    { "Vehicle9", "4408" },
    { "AmScoutC", "4409" },
    { "AmSherm", "4410" },
    { "AmTruck", "4411" },
    { "AmWepCa", "4412" },
    { "AAA_gun", "4450" },
    { "Howitzer", "4451" },
    { "AirFld4", "4454" },
    { "AirFld1", "4455" },
    { "AirFld2", "4456" },
    { "AirFld3", "4457" },
    { "CtrlTwer", "4458" },
    { "Hanger0", "4459" },
    { "Hanger1", "4460" },
    { "revntmnt", "4461" },
    { "sandbags", "4462" },
    { "windsock", "4463" },
    { "barracks", "4464" },
    { "OilTank0", "4477" },
    { "OilTank1", "4478" },
    { "pier0", "4479" },
    { "pier1", "4480" },
    { "shed0", "4481" },
    { "shed1", "4482" },
    { "smkstak0", "4483" },
    { "smkstak1", "4484" },
    { "smkstak2", "4485" },
    { "smkstak3", "4486" },
    { "wrhse0", "4487" },
    { "wrhse1", "4488" },
    { "wrhse2", "4489" },
    { "tent_rnd", "4490" },
    { "tent0", "4491" },
    { "tent1", "4492" },
    { "tent2", "4493" },
    { "Building1", "4500" },
    { "Building2", "4501" },
    { "Building3", "4502" },
    { "Building4", "4503" },
    { "Building5", "4504" },
    { "Building6", "4505" },
    { "Building7", "4506" },
    { "Building8", "4507" },
    { "Building9", "4508" },
    { "ShBarBall", "4520" },
    { "ShCargo_nw", "4521" },
    { "ShDest_nw", "4522" },
    { "ShEboat_nw", "4523" },
    { "ShGun_nw", "4524" },
    { "ShLaun_nw", "4525" },
    { "ShLndCra_nw", "4526" },
    { "ShMrchmn_nw", "4527" },
    { "ShRivBar_nw", "4528" },
    { "ShSub_nw", "4529" },
    { "ShTraw_nw", "4530" },
    { "ShTug_nw", "4531" },
    { "TrBoxCr1", "4535" },
    { "TrBoxCr2", "4536" },
    { "TrBoxCr3", "4537" },
    { "TrFlatCr", "4538" },
    { "TrLoco", "4539" },
    { "TrTankCr", "4540" },
    { "ST1", "4541" },
    { "B17g", "4580" },
    { "B24J", "4581" },
    { "B25J", "4582" },
    { "C47", "4583" },
    { "P47d", "4585" },
    { "P51d", "4586" },
    { "P38", "4587" },
    { "Par_5", "4600" },
    { "Par_6", "4601" },
    { "Par_7", "4602" },
    { "Par_8", "4603" },
    { "Par_9", "4604" },
    { "Par_10", "4605" },
    { "Par_11", "4606" },
    { "Par_12", "4607" },
    { "Par_13", "4608" },
    { "Par_14", "4609" },
    { "Par_15", "4610" },
    { "Par_16", "4611" },
    { "Par_17", "4612" },
    { "Par_18", "4613" },
    { "Par_19", "4614" },
    { "Fr_apt0", "4615" },
    { "Fr_apt1", "4616" },
    { "Fr_apt2", "4617" },
    { "Fr_apt3", "4618" },
    { "Fr_apt4", "4619" },
    { "Fr_bl0", "4620" },
    { "Fr_bl1", "4621" },
    { "Fr_hse0", "4622" },
    { "Fr_hse1", "4623" },
    { "Fr_hse2", "4624" },
    { "Fr_hse3", "4625" },
    { "Fr_hse4", "4626" },
    { "Fr_hse5", "4627" },
    { "Mark_1", "4628" },
    { "Mark_2", "4629" },
    { "Mark_3", "4630" },
    { "Mark_4", "4631" },
    { "Mark_5", "4632" },
    { "Mark_6", "4633" },
    { "Mark_7", "4634" },
    { "Mark_8", "4635" },
    { "bridge0", "4640" },
    { "bridge1", "4641" },
    { "church0", "4642" },
    { "church1", "4643" },
};


// Nothing refers to these two variables. Their owner is unknown, but it lies behind layout_dialogs.c.
// GLOBAL: BGL_EDIT 0x206ae644
int g_unused206ae644 = 0;
// GLOBAL: BGL_EDIT 0x206ae648
int g_unused206ae648 = 0;

// Export the binary database and the companion object list.
// Original: BGL_EDIT.DLL 0x206a70c0
// FUNCTION: BGL_EDIT 0x206a70c0
void WriteScenerySource(int size)
{
    unsigned bands[100] = { 0 };
    // STRING: BGL_EDIT 0x206ae0b4
    char line[100] = "band_\0";
    char path[260] = { 0 };
    char text[120];
    char objectLine[100];
    int offset;
    unsigned bandCount;
    unsigned object = 0;
    unsigned flags = 0;
    unsigned index;
    unsigned labelCount;
    unsigned start, end;
    LatitudeBand* band;
    ObjectRecord* record;
    unsigned char* command;
    ObjectCode* code;
    short heading, baseHeading;
    unsigned library;
    double baseLatitude, baseLongitude, distance;

    ImportTable.api.link->string_copy(path, g_sceneryFile);
    ImportTable.api.link->file_create(&g_objectListFile, path, TYPE_TEXT);
    WriteObjectLine("  Name       Type   Skill   Level  Points  Damage Heading    X offset    Y offset");
    WriteObjectLine(NULL);

    ImportTable.api.link->string_concatenate(path, ".ASM");
    ImportTable.api.link->file_create(&g_sourceFile, path, TYPE_NONE);
    WriteSourceLine("\tinclude asm.inc\t\t\t; include this in ALL .asm files!");
    WriteSourceLine("\tinclude\tdumper.inc\t\t; we're dumping data from this file");
    WriteSourceLine("\tinclude\tbgldef.inc\t\t; BGL defines");
    WriteSourceLine("\tinclude\tbglmac.inc\t\t; color & other BGL defines");
    WriteSourceLine("\tinclude\tfs5_map.inc\t\t; FS5 variable defines");
    WriteSourceLine("\tinclude\tbgl_library_ids.inc\t; prototypes");
    WriteSourceLine(NULL);
    WriteSourceLine(".data");
    WriteSourceLine(NULL);

    ImportTable.api.link->file_path_split(g_sceneryFile, NULL, NULL, text, NULL);
    ImportTable.api.link->string_copy(line, "dumper_data DUMPERDATA  {scenery_data, scenery_size, '");
    ImportTable.api.link->string_concatenate(line, text);
    ImportTable.api.link->string_concatenate(line, ".bin'}");
    WriteSourceLine(line);
    WriteSourceLine(NULL);
    // STRING: BGL_EDIT 0x206adecc
    WriteSourceLine("scenery_data\tlabel\tbyte\0");
    WriteSourceLine(NULL);
    WriteSourceLine("; Database Header ******************");

    WriteWord(*(unsigned short*)(g_scenery + 0x00), ";  00 World set ID");
    WriteHexDwords((unsigned*)(g_scenery + 0x02), 1, ";  02 north bounds (NSEW bounds)");
    WriteHexDwords((unsigned*)(g_scenery + 0x06), 1, ";  06 south bound");
    WriteHexDwords((unsigned*)(g_scenery + 0x0a), 1, ";  10 east bound");
    WriteHexDwords((unsigned*)(g_scenery + 0x0e), 1, ";  14 west bound");
    WriteDword(*(unsigned*)(g_scenery + 0x12), ";  18 VOR_DATA");
    WriteWord(*(unsigned short*)(g_scenery + 0x16), ";  22 lowest vor freq  (channel 0-199");
    WriteWord(*(unsigned short*)(g_scenery + 0x18), ";  24 highest vor freq (108.00-117.95");
    WriteDword(*(unsigned*)(g_scenery + 0x1a), ";  26 seeds level 8 ");
    WriteDword(*(unsigned*)(g_scenery + 0x1e), ";  30 seeds level 9 ");
    WriteDword(*(unsigned*)(g_scenery + 0x22), ";  34 seeds level 10 ");
    WriteDword(*(unsigned*)(g_scenery + 0x26), ";  38 seeds level 11 ");
    WriteDword(*(unsigned*)(g_scenery + 0x2a), ";  42 seeds level 12 ");
    WriteDword(*(unsigned*)(g_scenery + 0x2e), ";  46 seeds level 13 ");
    WriteDword(*(unsigned*)(g_scenery + 0x32), ";  50 seeds level 14 ");
    WriteDword(*(unsigned*)(g_scenery + 0x36), ";  54 seeds level 15 ");
    WriteDword(*(unsigned*)(g_scenery + 0x3a), ";  58 Object Data");
    WriteDword(*(unsigned*)(g_scenery + 0x3e), ";  62 Library Data");
    WriteDword(*(unsigned*)(g_scenery + 0x42), ";  66 Facilities Data");
    // STRING: BGL_EDIT 0x206adcb4
    WriteDword(*(unsigned*)(g_scenery + 0x46), ";  70 Anchor Point Data\0");
    WriteDword(*(unsigned*)(g_scenery + 0x4a), ";  74 Com Radio Data");
    WriteDword(*(unsigned*)(g_scenery + 0x4e), ";  78 Adf Data");
    WriteDword(*(unsigned*)(g_scenery + 0x52), ";  82 Dynamic Object Paths");
    WriteHexDwords((unsigned*)(g_scenery + 0x56), 2, ";  86 Library id min");
    WriteHexDwords((unsigned*)(g_scenery + 0x5e), 2, ";  94 Library id max");
    // STRING: BGL_EDIT 0x206adc1c
    WriteDword(*(unsigned*)(g_scenery + 0x66), "; 102 Misc Data (ground alt db)\0");
    WriteDword(*(unsigned*)(g_scenery + 0x6a), "; 106 Title and Description Data");
    WriteDword(*(unsigned*)(g_scenery + 0x6e), "; 110 Magvar");
    WriteDword(*(unsigned*)(g_scenery + 0x72), "; 114 Exception List PTR");
    WriteDword(*(unsigned*)(g_scenery + 0x76), "; 118 Magic Number");
    WriteDword(*(unsigned*)(g_scenery + 0x7a), "; 122");
    WriteWord(*(unsigned short*)(g_scenery + 0x7e), "; 126");
    WriteSourceLine(NULL);

    offset = sizeof(SceneryHeader);
    if (((SceneryHeader*)g_scenery)->objects == offset) {
        WriteSourceLine("object_data\tlabel\tBGLCODE");
        // STRING: BGL_EDIT 0x206adb70
        WriteSourceLine("\trel_base\t= object_data\0");
        WriteSourceLine(NULL);
        bandCount = 0;
        band = (LatitudeBand*)(g_scenery + offset);
        while (band->type != RECORD_END) {
            WriteLatitudeBand(band, bandCount);
            bands[bandCount] = sizeof(SceneryHeader) + band->offset;
            offset += sizeof(LatitudeBand);
            ++bandCount;
            band = (LatitudeBand*)(g_scenery + offset);
        }
        WriteSourceLine("\tEOL");
        WriteSourceLine(NULL);
        ++offset;
    }

    while (offset < size) {
        for (index = 0; index < bandCount; ++index) {
            if ((unsigned)offset == bands[index]) {
                ImportTable.api.link->string_copy(line, "band_\0");
                ImportTable.numeric.link->formatValue(&index, 0x10020,
                    line + ImportTable.api.link->string_length(line));
                ImportTable.api.link->string_concatenate(line, "\tlabel\tBGLCODE");
                WriteSourceLine(line);
            }
        }

        record = (ObjectRecord*)(g_scenery + offset);
        if (record->type == RECORD_OBJECT) {
            unsigned labels[50] = { 0 };

            ImportTable.api.link->string_copy(line, "\tNEAR_FAR_SMALL_OBJECT_HEADER\t");
            AppendAsmHex(line, record->latitude, 8);
            ImportTable.api.link->string_concatenate(line, ", ");
            AppendAsmHex(line, record->longitude, 8);
            ImportTable.api.link->string_concatenate(line, ", ");
            // STRING: BGL_EDIT 0x206adb28
            ImportTable.api.link->string_concatenate(line, "object_\0");
            ImportTable.numeric.link->formatValue(&object, 0x10021,
                line + ImportTable.api.link->string_length(line));
            ImportTable.api.link->string_concatenate(line, "_end");
            WriteSourceLine(line);

            end = offset + record->size;
            start = offset;
            offset += sizeof(ObjectRecord);
            labelCount = 0;
            ImportTable.api.link->string_copy(objectLine,
                "             0000       0       0       0       0    0.00    iii.ffff    iii.ffff");
            while ((unsigned)offset < end) {
                command = g_scenery + offset;
                switch (*(unsigned short*)command) {
                case SCENERY_JUMP:
                    ImportTable.api.link->string_copy(line, "\tJUMP\t");
                    AppendObjectLabel(line, object, offset - start + *(short*)(command + 2));
                    labels[labelCount++] = offset + *(short*)(command + 2);
                    WriteSourceLine(line);
                    WriteSourceLine(NULL);
                    offset += 4;
                    break;

                case SCENERY_RETURN:
                    // STRING: BGL_EDIT 0x206adab4
                    ImportTable.api.link->string_copy(line, "\tBGL_RETURN\0");
                    WriteSourceLine(line);
                    WriteSourceLine(NULL);
                    offset += 2;
                    break;

                case SCENERY_IFIN1:
                    // STRING: BGL_EDIT 0x206adaa8
                    ImportTable.api.link->string_copy(line, "\tIFIN1\t\0");
                    AppendObjectLabel(line, object, offset + *(short*)(command + 2) - start);
                    if (((DensityCondition*)command)->variable == SCENERY_IMAGE_COMPLEXITY)
                        ImportTable.api.link->string_concatenate(line, ",image_complex,");
                    ImportTable.numeric.link->formatValue(&((DensityCondition*)command)->minimum, 0x1000f,
                        line + ImportTable.api.link->string_length(line));
                    ImportTable.api.link->string_concatenate(line, ",");
                    ImportTable.numeric.link->formatValue(&((DensityCondition*)command)->maximum, 0x1000f,
                        line + ImportTable.api.link->string_length(line));
                    WriteSourceLine(line);
                    offset += sizeof(DensityCondition);
                    break;

                case SCENERY_ADDOBJ:
                    ImportTable.api.link->string_copy(line, "\tADDOBJ\t");
                    AppendObjectLabel(line, object, offset - start + *(short*)(command + 2));
                    labels[labelCount++] = offset + *(short*)(command + 2);
                    WriteSourceLine(line);
                    offset += 4;
                    break;

                case SCENERY_INSTANCE_CALL: {
                    int negative = 0;

                    if (!(flags & 2)) {
                        baseHeading = *(short*)(command + 8);
                        flags |= 2;
                    }
                    heading = *(short*)(command + 8);
                    heading -= baseHeading;
                    if (heading == 0)
                        ++heading;
                    else if (heading < 0) {
                        heading = -heading;
                        negative = 1;
                    }
                    ImportTable.numeric.link->formatValue(&heading, 0xe, text);
                    if (text[0] == '0') {
                        text[0] = ' ';
                        if (text[1] == '0')
                            text[1] = ' ';
                    }
                    if (negative) {
                        if (text[0] != ' ')
                            objectLine[50] = '-';
                        else if (text[1] != ' ')
                            text[0] = '-';
                        else
                            text[1] = '-';
                    }
                    ImportTable.api.link->memory_copy(objectLine + 51, text,
                        ImportTable.api.link->string_length(text));

                    // STRING: BGL_EDIT 0x206ada74
                    ImportTable.api.link->string_copy(line, "\tINSTANCE_CALL\t\0");
                    AppendObjectLabel(line, object, offset - start + *(short*)(command + 2));
                    labels[labelCount++] = offset + *(short*)(command + 2);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 4), 4);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 6), 4);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 8), 4);
                    WriteSourceLine(line);
                    offset += 10;
                    break;
                }

                case SCENERY_SHADOW_CALL:
                    ImportTable.api.link->string_copy(line, "\tSHADOW_CALL\t");
                    AppendObjectLabel(line, object, offset - start + *(short*)(command + 2));
                    labels[labelCount++] = offset + *(short*)(command + 2);
                    WriteSourceLine(line);
                    offset += 4;
                    break;

                case SCENERY_LIBRARY_CALL:
                    library = FindObjectById((GUID*)(command + 4));
                    if (library == NO_OBJECT) {
                        ImportTable.api.link->memory_copy(objectLine, "Unknown", 7);
                    } else {
                        unsigned codeIndex;

                        ImportTable.api.link->memory_copy(objectLine, g_libraryObjects[library].name,
                            ImportTable.api.link->string_length(g_libraryObjects[library].name));
                        codeIndex = 0;
                        // Retail also compares the first string after the table.
                        for (code = g_objectCodes;
                             code <= g_objectCodes + sizeof(g_objectCodes) / sizeof(g_objectCodes[0]); ++code) {
                            if (!ImportTable.api.link->string_compare_ignore_case(g_libraryObjects[library].name,
                                    code->name)) {
                                ImportTable.api.link->memory_copy(objectLine + 13, g_objectCodes[codeIndex].id, 4);
                                break;
                            }
                            ++codeIndex;
                        }
                    }
                    WriteObjectLine(objectLine);
                    ImportTable.api.link->string_copy(objectLine,
                        "             0000       0       0       0       0    0.00    iii.ffff    iii.ffff");
                    if (!(flags & 2)) {
                        baseHeading = 0;
                        flags |= 2;
                    }
                    ImportTable.api.link->string_copy(line, "\tBGL_LIBRARY_CALL\t");
                    AppendAsmHex(line, *(unsigned*)(command + 4), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned*)(command + 8), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned*)(command + 12), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned*)(command + 16), 8);
                    WriteSourceLine(line);
                    offset += 20;
                    break;

                case SCENERY_BGL:
                    ImportTable.api.link->string_copy(line, "\tBGL");
                    WriteSourceLine(line);
                    offset += 2;
                    break;

                case SCENERY_SCALE_AGL: {
                    LATLONALT position;

                    position.lat.i = *(long*)(command + 16);
                    position.lat.f = *(unsigned short*)(command + 14);
                    position.lon.hi = *(long*)(command + 22);
                    position.lon.lo = *(unsigned short*)(command + 20);
                    if (!(flags & 1)) {
                        ImportTable.utility.link->latitudeToDouble(&baseLatitude, &position.lat);
                        ImportTable.utility.link->latitudeToDouble(&baseLongitude, (SIF48*)&position.lon);
                        flags |= 1;
                    }
                    ImportTable.utility.link->latitudeToDouble(&distance, &position.lat);
                    distance = (distance - baseLatitude) * 0.0005399568034557236;
                    sprintf(text, "%10.4f", distance);
                    ImportTable.api.link->memory_copy(objectLine + 71, text,
                        ImportTable.api.link->string_length(text));

                    ImportTable.utility.link->latitudeToDouble(&distance, (SIF48*)&position.lon);
                    distance = (distance - baseLongitude) * 5.029143888835804e-06;
                    if (distance < -10800.0)
                        distance = -(distance - (-21600.0));
                    sprintf(text, "%10.4f", distance);
                    ImportTable.api.link->memory_copy(objectLine + 59, text,
                        ImportTable.api.link->string_length(text));

                    // STRING: BGL_EDIT 0x206ada28
                    ImportTable.api.link->string_copy(line, "\tSCALE_AGL\t\0");
                    AppendObjectLabel(line, object, offset - start + *(short*)(command + 2));
                    labels[labelCount++] = offset + *(short*)(command + 2);
                    ImportTable.api.link->string_concatenate(line, ",");
                    ImportTable.numeric.link->formatValue(command + 4, 0x10000,
                        line + ImportTable.api.link->string_length(line));
                    ImportTable.api.link->string_concatenate(line, ",");
                    ImportTable.numeric.link->formatValue(command + 6, 0x10000,
                        line + ImportTable.api.link->string_length(line));
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned*)(command + 10), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned*)(command + 16), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 14), 4);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned*)(command + 22), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 20), 4);
                    ImportTable.api.link->string_concatenate(line, ",0,0");
                    WriteSourceLine(line);
                    offset += 32;
                    break;
                }

                case SCENERY_CRASH_INDIRECT:
                    ImportTable.api.link->string_copy(line, "\tBGL_CRASH_INDIRECT\t");
                    ImportTable.numeric.link->formatValue(&((CrashIndirect*)command)->density, 0x1001f,
                        line + ImportTable.api.link->string_length(line));
                    ImportTable.api.link->string_concatenate(line, ", ");
                    AppendObjectLabel(line, object, offset - start + ((CrashIndirect*)command)->offset);
                    labels[labelCount++] = offset + ((CrashIndirect*)command)->offset;
                    ImportTable.api.link->string_concatenate(line, ", ");
                    AppendObjectLabel(line, object, offset - start + *(short*)(command + 4));
                    labels[labelCount++] = offset + *(short*)(command + 4);
                    if (!((CrashIndirect*)command)->alternateOffset) {
                        ImportTable.api.link->string_concatenate(line, ", 0");
                    } else {
                        ImportTable.api.link->string_concatenate(line, ", ");
                        AppendObjectLabel(line, object, offset - start + *(short*)(command + 6));
                        labels[labelCount++] = offset + *(short*)(command + 6);
                    }
                    WriteSourceLine(line);
                    offset += sizeof(CrashIndirect);
                    break;

                case SCENERY_ADDCAT:
                    ImportTable.api.link->string_copy(line, "\tADDCAT\t");
                    AppendObjectLabel(line, object, offset - start + *(short*)(command + 2));
                    labels[labelCount++] = offset + *(short*)(command + 2);
                    if (*(unsigned short*)(command + 4) == SCENERY_CAT_RUNWAY)
                        ImportTable.api.link->string_concatenate(line, ", CAT_RUNWAY");
                    else
                        ImportTable.numeric.link->formatValue(command + 4, 0x10020,
                            line + ImportTable.api.link->string_length(line));
                    WriteSourceLine(line);
                    offset += 6;
                    break;

                case SCENERY_TEXTURE_RUNWAY:
                    ImportTable.api.link->string_copy(line, "\tTEXTURE_RUNWAY\t");
                    AppendAsmHex(line, *(unsigned*)(command + 4), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 2), 4);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned*)(command + 10), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 8), 4);
                    ImportTable.api.link->string_concatenate(line, ",0,0");
                    AppendAsmHex(line, *(unsigned*)(command + 16), 8);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 14), 4);
                    ImportTable.api.link->string_concatenate(line, ",");
                    ImportTable.numeric.link->formatValue(command + 22, 0x10000,
                        line + ImportTable.api.link->string_length(line));
                    ImportTable.api.link->string_concatenate(line, ",");
                    ImportTable.numeric.link->formatValue(command + 24, 0x10000,
                        line + ImportTable.api.link->string_length(line));
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, *(unsigned short*)(command + 20), 4);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, command[26], 2);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, command[27], 2);
                    ImportTable.api.link->string_concatenate(line, ",");
                    AppendAsmHex(line, command[30], 2);
                    WriteSourceLine(line);
                    offset += 64;
                    break;

                case SCENERY_BUILDING:
                    ImportTable.api.link->string_concatenate(objectLine, "Generic Building");
                    WriteObjectLine(objectLine);
                    ImportTable.api.link->string_copy(line, "\tBGL_BUILDING\t");
                    AppendArgument(line, ((BuildingParameters*)command)->type, 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->textures[0], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->textures[1], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->textures[2], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->textures[3], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->width, 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->lowerHeight, 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->middleHeight, 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->topHeight, 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->length, 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->repeats[0], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->repeats[1], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->repeats[2], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->repeats[3], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->repeats[4], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->repeats[5], 0, ",");
                    AppendArgument(line, ((BuildingParameters*)command)->repeats[6], 0, NULL);
                    WriteSourceLine(line);
                    offset += sizeof(BuildingParameters);
                    break;

                // The retail decoder does not advance over unknown commands.
                }

                for (index = 0; index < labelCount; ++index) {
                    if ((unsigned)offset == labels[index]) {
                        line[0] = 0;
                        AppendObjectLabel(line, object, labels[index] - start);
                        ImportTable.api.link->string_concatenate(line, "\tlabel\tBGLCODE");
                        WriteSourceLine(line);
                        break;
                    }
                }
            }

            ImportTable.api.link->string_copy(line, "object_\0");
            ImportTable.numeric.link->formatValue(&object, 0x10021,
                line + ImportTable.api.link->string_length(line));
            ImportTable.api.link->string_concatenate(line, "_end\tlabel\tBGLCODE");
            WriteSourceLine(line);
            WriteSourceLine(NULL);
            WriteSourceLine(NULL);
            ++object;
        } else if (record->type == RECORD_END) {
            WriteSourceLine("\tEOL");
            WriteSourceLine(NULL);
            ++offset;
        }
        // Retail leaves the offset unchanged for an unrecognized record.
    }

    WriteSourceLine(NULL);
    WriteSourceLine("scenery_size\tequ\t$ - scenery_data");
    WriteSourceLine("\tend");
    ImportTable.api.link->file_close(g_sourceFile);
    ImportTable.api.link->file_close(g_objectListFile);
}

// Original: BGL_EDIT.DLL 0x206a88e0
// FUNCTION: BGL_EDIT 0x206a88e0
void WriteDword(unsigned value, char* comment)
{
    // STRING: BGL_EDIT 0x206ae0c0
    char line[100] = "\tdd\t\0";

    ImportTable.numeric.link->formatValue(&value, 0x1001b,
        line + ImportTable.api.link->string_length(line));
    ImportTable.api.link->string_concatenate(line, "\t\t");
    ImportTable.api.link->string_concatenate(line, comment);
    WriteSourceLine(line);
}

// Original: BGL_EDIT.DLL 0x206a8970
// FUNCTION: BGL_EDIT 0x206a8970
void WriteWord(unsigned short value, char* comment)
{
    // STRING: BGL_EDIT 0x206ae0c8
    char line[100] = "\tdw\t\0";

    ImportTable.numeric.link->formatValue(&value, 0x10000,
        line + ImportTable.api.link->string_length(line));
    ImportTable.api.link->string_concatenate(line, "\t\t");
    ImportTable.api.link->string_concatenate(line, comment);
    WriteSourceLine(line);
}

// Original: BGL_EDIT.DLL 0x206a8a00
// FUNCTION: BGL_EDIT 0x206a8a00
void WriteHexDwords(unsigned* values, unsigned count, char* comment)
{
    char line[100] = "\tdd\t\0";
    unsigned i;

    for (i = 0; i < count; ++i) {
        if (i > 0)
            ImportTable.api.link->string_concatenate(line, ", ");
        AppendAsmHex(line, values[i], 8);
    }
    ImportTable.api.link->string_concatenate(line, "\t");
    ImportTable.api.link->string_concatenate(line, comment);
    WriteSourceLine(line);
}

// Original: BGL_EDIT.DLL 0x206a8ab0
// FUNCTION: BGL_EDIT 0x206a8ab0
void WriteLatitudeBand(LatitudeBand* band, unsigned index)
{
    // STRING: BGL_EDIT 0x206ae0dc
    char line[100] = "LATBAND_REL\t\0";

    AppendAsmHex(line, band->south, 4);
    ImportTable.api.link->string_concatenate(line, ", ");
    AppendAsmHex(line, band->north, 4);
    ImportTable.api.link->string_concatenate(line, ", band_");
    ImportTable.numeric.link->formatValue(&index, 0x10020,
        line + ImportTable.api.link->string_length(line));
    WriteSourceLine(line);
}

// Original: BGL_EDIT.DLL 0x206a8b80
// FUNCTION: BGL_EDIT 0x206a8b80
void AppendArgument(char* line, unsigned short value, int format, char* separator)
{
    ImportTable.numeric.link->formatValue(&value, format | 0x10000,
        line + ImportTable.api.link->string_length(line));
    if (separator)
        ImportTable.api.link->string_concatenate(line, separator);
}

// Original: BGL_EDIT.DLL 0x206a8bd0
// FUNCTION: BGL_EDIT 0x206a8bd0
void AppendObjectLabel(char* line, unsigned band, unsigned offset)
{
    ImportTable.api.link->string_concatenate(line, "object_");
    ImportTable.numeric.link->formatValue(&band, 0x10021,
        line + ImportTable.api.link->string_length(line));
    ImportTable.api.link->string_concatenate(line, "_");
    ImportTable.numeric.link->formatValue(&offset, 0x10021,
        line + ImportTable.api.link->string_length(line));
}

// Original: BGL_EDIT.DLL 0x206a8c50
// FUNCTION: BGL_EDIT 0x206a8c50
void AppendAsmHex(char* line, unsigned value, unsigned digits)
{
    unsigned length = ImportTable.api.link->string_length(line);
    char* start = line + length;
    unsigned i;

    *start = '0';
    line[length + digits + 1] = 'h';
    line[length + digits + 2] = 0;
    for (i = digits; i > 0; --i) {
        char digit = value & 15;
        value >>= 4;
        if (digit > 9)
            digit += 'A' - 10;
        else
            digit += '0';
        start[i] = digit;
    }
}

// Original: BGL_EDIT.DLL 0x206a8ca0
// FUNCTION: BGL_EDIT 0x206a8ca0
void WriteSourceLine(char* line)
{
    WriteLine(line, g_sourceFile);
}

// Original: BGL_EDIT.DLL 0x206a8cc0
// FUNCTION: BGL_EDIT 0x206a8cc0
void WriteObjectLine(char* line)
{
    WriteLine(line, g_objectListFile);
}

// Original: BGL_EDIT.DLL 0x206a8ce0
// FUNCTION: BGL_EDIT 0x206a8ce0
void WriteLine(char* line, AFILE* file)
{
    char newline[2] = { '\r', '\n' };

    if (line) {
        unsigned length = ImportTable.api.link->string_length(line);
        ImportTable.api.link->file_write(file, line, length, NULL);
    }
    ImportTable.api.link->file_write(file, newline, sizeof(newline), NULL);
}
