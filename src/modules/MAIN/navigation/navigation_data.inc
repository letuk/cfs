; Variables of the navigation radios.

.data

PUBLIC g_searchTick, g_adfRecord, g_vorRecord, g_foundVor, g_foundNdb
PUBLIC g_dme1Off, g_dme2Off, g_stationDistance, g_dme1Tenth, g_dme1Miles
PUBLIC g_dme2Tenth, g_dme2Miles, g_dme1Distance, g_dme1Speed, g_dme2Distance
PUBLIC g_dme2Speed, g_glideSlopePosition, g_dmePosition, g_adfFrame, g_markerHeight
PUBLIC g_markerTick, g_receivers, g_nav1, g_nav2, g_adf
PUBLIC g_stationIdents, g_nav1ToFrom, g_nav2ToFrom, g_tenthsPerMile, g_degreesPerTurn
PUBLIC g_vorNeedleScale, g_localizerNeedleScale, g_distanceUnitsPerMile, g_dme1SpeedUpdate, g_dme2SpeedUpdate
PUBLIC g_dme2Update, g_dme1PreviousMeters, g_dme2PreviousMeters, g_nav1Deviation, g_nav2Deviation
PUBLIC g_timeZoneOffset, g_timeZoneLevel, g_daylightRule, g_vorArea, g_adfArea
PUBLIC g_comArea, g_magvarArea, g_timeZoneArea, g_markerArea, g_timeZoneRecord
PUBLIC g_timeZoneRecordSize, g_markers, g_nextMarker, g_markerRecord, g_markerRecordSize
PUBLIC g_nav1ReceptionCheck, g_nav2ReceptionCheck, g_timeZoneFound, g_timeZoneKnown

; GLOBAL: MAIN 0x20950cb0
g_searchTick DD 0

; GLOBAL: MAIN 0x20950cb4
g_adfRecord DB ADF_BUFFER_SIZE DUP (0)

; GLOBAL: MAIN 0x20950d18
g_vorRecord DB STATION_BUFFER_SIZE DUP (0)

; GLOBAL: MAIN 0x20950ea8
g_foundVor VorInfo <>

; GLOBAL: MAIN 0x20950f00
g_foundNdb AdfInfo <>

; DME distances in tenths of a nautical mile, speeds in knots.
; GLOBAL: MAIN 0x20950f3c
g_dme1Off DW 0

; GLOBAL: MAIN 0x20950f3e
g_dme2Off DW 0

; GLOBAL: MAIN 0x20950f40
g_stationDistance DD 0

; GLOBAL: MAIN 0x20950f44
g_dme1Tenth DB 0

; GLOBAL: MAIN 0x20950f45
g_dme1Miles DB 0

; GLOBAL: MAIN 0x20950f46
g_dme2Tenth DB 0

; GLOBAL: MAIN 0x20950f47
g_dme2Miles DB 0

; GLOBAL: MAIN 0x20950f48
g_dme1Distance DD 0

; GLOBAL: MAIN 0x20950f4c
g_dme1Speed DD 0

; GLOBAL: MAIN 0x20950f50
g_dme2Distance DD 0

; GLOBAL: MAIN 0x20950f54
g_dme2Speed DD 0

; GLOBAL: MAIN 0x20950f58
g_glideSlopePosition LATLONALT <>

; Six unassigned bytes at 20950F70h. Both position users access 24 bytes.
    DB 6 DUP (0)

; GLOBAL: MAIN 0x20950f76
g_dmePosition LATLONALT <>

; GLOBAL: MAIN 0x20950f8e
g_adfFrame DD 0

; GLOBAL: MAIN 0x20950f92
g_markerHeight DW 0

; GLOBAL: MAIN 0x20950f94
g_markerTick DB 0

; GLOBAL: MAIN 0x20950f95
g_receivers ReceiverTable <OFFSET g_nav1, OFFSET g_nav2, OFFSET g_adf>

; GLOBAL: MAIN 0x20950fa1
g_nav1 VorInfo <>

; GLOBAL: MAIN 0x20950ff9
g_nav2 VorInfo <>

; GLOBAL: MAIN 0x20951051
g_adf AdfInfo <>

; GLOBAL: MAIN 0x2095108d
g_stationIdents StationIdent <IDENT_NAV1, 0, OFFSET g_nav1.ident>
                StationIdent <IDENT_NAV2, 0, OFFSET g_nav2.ident>
                StationIdent <IDENT_DME1, 0, OFFSET g_nav1.ident>
                StationIdent <IDENT_DME2, 0, OFFSET g_nav2.ident>
                StationIdent <IDENT_ADF, 0, OFFSET g_adf.ident>

; GLOBAL: MAIN 0x209510c9
g_nav1ToFrom DB 0

; GLOBAL: MAIN 0x209510ca
g_nav2ToFrom DB 0

; GLOBAL: MAIN 0x209510cb
g_tenthsPerMile DB 10

; GLOBAL: MAIN 0x209510cc
g_degreesPerTurn DW 360

; Q16 needle units per BAM16. Full scale is 10 degrees on VOR and 2.5 on ILS.
; GLOBAL: MAIN 0x209510ce
g_vorNeedleScale DW 1200h

; GLOBAL: MAIN 0x209510d0
g_localizerNeedleScale DW 4800h

; Unreferenced word at 209510D2h. Its purpose is unknown.
    DW -1884

; GLOBAL: MAIN 0x209510d4
g_distanceUnitsPerMile DW 10

; GLOBAL: MAIN 0x209510d6
g_dme1SpeedUpdate DB 1

; GLOBAL: MAIN 0x209510d7
g_dme2SpeedUpdate DB 1

; GLOBAL: MAIN 0x209510d8
g_dme2Update DW 1

; GLOBAL: MAIN 0x209510da
g_dme1PreviousMeters DD 0

; GLOBAL: MAIN 0x209510de
g_dme2PreviousMeters DD 0

; GLOBAL: MAIN 0x209510e2
g_nav1Deviation DW 0

; GLOBAL: MAIN 0x209510e4
g_nav2Deviation DW 0

; GLOBAL: MAIN 0x209510e6
g_timeZoneOffset DW 0

; GLOBAL: MAIN 0x209510e8
g_timeZoneLevel DB 0

; GLOBAL: MAIN 0x209510e9
g_daylightRule DB 0

; GLOBAL: MAIN 0x209510ea
g_vorArea SearchArea <0, 0, 0, 9000, 300, OFFSET SearchVorStations>

; GLOBAL: MAIN 0x20951102
g_adfArea SearchArea <0, 0, 0, 6000, 1000, OFFSET SearchAdfStation>

; GLOBAL: MAIN 0x2095111a
g_comArea SearchArea <0, 0, 0, 10000, 1500, OFFSET SearchCommunicationStation>

; GLOBAL: MAIN 0x20951132
g_magvarArea SearchArea <0, 0, 0, 8000, 20000, OFFSET UpdateMagneticVariation>

; GLOBAL: MAIN 0x2095114a
g_timeZoneArea SearchArea <0, 0, 0, 20000, 30000, OFFSET RefreshTimeZone>

; GLOBAL: MAIN 0x20951162
g_markerArea SearchArea <0, 0, 0, 5000, 20000, OFFSET SearchMarkerBeacons>

; GLOBAL: MAIN 0x2095117a
g_timeZoneRecord DD 0

; GLOBAL: MAIN 0x2095117e
g_timeZoneRecordSize DD 0

; GLOBAL: MAIN 0x20951182
g_markers MarkerBeacon (MAX_MARKERS + 1) DUP (<>)

; GLOBAL: MAIN 0x209514c2
g_nextMarker DD 0

; GLOBAL: MAIN 0x209514c6
g_markerRecord DD 0

; GLOBAL: MAIN 0x209514ca
g_markerRecordSize DD 0

; GLOBAL: MAIN 0x209514ce
g_nav1ReceptionCheck DB 0

; GLOBAL: MAIN 0x209514cf
g_nav2ReceptionCheck DB 0

; GLOBAL: MAIN 0x209514d0
g_timeZoneFound DD 0

; GLOBAL: MAIN 0x209514d4
g_timeZoneKnown DD 0
