#include "r25_lists.h"

using namespace Qt::StringLiterals;

namespace R25Lists {

const QStringList& countries() {
    static const QStringList list = {
        u"Afghanistan"_s, u"Algeria"_s, u"American Samoa"_s, u"Andorra"_s, u"Argentina"_s, u"Armenia"_s, u"Aruba"_s,
        u"Australia"_s, u"Austria"_s, u"Bahamas"_s, u"Bangladesh"_s, u"Barbados"_s, u"Belarus"_s, u"Belgium"_s,
        u"Bermuda"_s, u"Bolivia"_s, u"Bonaire"_s, u"Bosnia And Herzegovina"_s, u"Botswana"_s, u"Brazil"_s,
        u"British Virgin Islands"_s, u"Brunei"_s, u"Bulgaria"_s, u"Burkina Faso"_s, u"Burundi"_s, u"Cameroon"_s,
        u"Canada"_s, u"Central African Republic"_s, u"Chile"_s, u"China"_s, u"Chinese Taipei"_s, u"Colombia"_s,
        u"Cote Divoire"_s, u"Croatia"_s, u"Curacao"_s, u"Cyprus"_s, u"Czechia"_s, u"Denmark"_s, u"DRCongo"_s,
        u"Egypt"_s, u"El Salvador"_s, u"England"_s, u"Estonia"_s, u"Eswatini"_s, u"Fiji"_s, u"Finland"_s, u"France"_s,
        u"Georgia"_s, u"Germany"_s, u"Grenada"_s, u"Guam"_s, u"Guatemala"_s, u"Guyana"_s, u"Honduras"_s,
        u"Hong Kong"_s, u"Iceland"_s, u"India"_s, u"Indonesia"_s, u"Iraq"_s, u"Ireland"_s, u"Isle Of Man"_s,
        u"Israel"_s, u"Italy"_s, u"Jamaica"_s, u"Japan"_s, u"Jersey"_s, u"Kazakhstan"_s, u"Kenya"_s, u"Kiribati"_s,
        u"Kyrgyzstan"_s, u"Laos"_s, u"Latvia"_s, u"Lebanon"_s, u"Lesotho"_s, u"Libya"_s, u"Liechtenstein"_s,
        u"Lithuania"_s, u"Luxembourg"_s, u"Macau"_s, u"Madagascar"_s, u"Malawi"_s, u"Malaysia"_s, u"Mali"_s,
        u"Malta"_s, u"Mauritania"_s, u"Mauritius"_s, u"Mexico"_s, u"Moldova"_s, u"Mongolia"_s, u"Montenegro"_s,
        u"Morocco"_s, u"Mozambique"_s, u"Namibia"_s, u"Nauru"_s, u"Nepal"_s, u"Netherlands"_s, u"New Zealand"_s,
        u"Nicaragua"_s, u"Niger"_s, u"Nigeria"_s, u"Niue"_s, u"Norway"_s, u"Oman"_s, u"Pakistan"_s, u"Palestine"_s,
        u"Panama"_s, u"Papua New Guinea"_s, u"Paraguay"_s, u"Peru"_s, u"Philippines"_s, u"Poland"_s, u"Portugal"_s,
        u"Puerto Rico"_s, u"Qatar"_s, u"Romania"_s, u"Russia"_s, u"Rwanda"_s, u"Saint Vincent And The Grenadines"_s,
        u"Samoa"_s, u"San Marino"_s, u"Saudi Arabia"_s, u"Scotland"_s, u"Senegal"_s, u"Serbia"_s, u"Seychelles"_s,
        u"Sierra Leone"_s, u"Singapore"_s, u"Slovenia"_s, u"Solomon Islands"_s, u"South Africa"_s, u"South Korea"_s,
        u"South Sudan"_s, u"Spain"_s, u"Sri Lanka"_s, u"St Barthelemy"_s, u"Sudan"_s, u"Sweden"_s, u"Switzerland"_s,
        u"Tahiti"_s, u"Tanzania"_s, u"Thailand"_s, u"Tonga"_s, u"Trinidad Tobago"_s, u"Turkey"_s, u"TurksCaicos"_s,
        u"Tuvalu"_s, u"Uganda"_s, u"United Arab Emirates"_s, u"United States"_s, u"Uruguay"_s, u"Uzbekistan"_s,
        u"Vanuatu"_s, u"Venezuela"_s, u"Wales"_s, u"Zambia"_s, u"Zimbabwe"_s, u"Other"_s, u"Haiti"_s, u"Guinea"_s
    };
    return list;
}

const QStringList& affiliations() {
    static const QStringList list = {
        u"Afghanistan"_s, u"Algeria"_s, u"American Samoa"_s, u"Andorra"_s, u"Argentina"_s, u"Armenia"_s, u"Aruba"_s,
        u"Australia"_s, u"Austria"_s, u"Bahamas"_s, u"Bangladesh"_s, u"Barbados"_s, u"Belarus"_s, u"Belgium"_s,
        u"Bermuda"_s, u"Bolivia"_s, u"Bonaire"_s, u"Bosnia And Herzegovina"_s, u"Botswana"_s, u"Brazil"_s,
        u"British Virgin Islands"_s, u"Brunei"_s, u"Bulgaria"_s, u"Burkina Faso"_s, u"Burundi"_s, u"Cameroon"_s,
        u"Canada"_s, u"Central African Republic"_s, u"Chile"_s, u"China"_s, u"Chinese Taipei"_s, u"Colombia"_s,
        u"Cote Divoire"_s, u"Croatia"_s, u"Curacao"_s, u"Cyprus"_s, u"Czechia"_s, u"Denmark"_s, u"DRCongo"_s,
        u"Egypt"_s, u"El Salvador"_s, u"England"_s, u"Estonia"_s, u"Eswatini"_s, u"Fiji"_s, u"Finland"_s, u"France"_s,
        u"Georgia"_s, u"Germany"_s, u"Grenada"_s, u"Guam"_s, u"Guatemala"_s, u"Guyana"_s, u"Honduras"_s,
        u"Hong Kong"_s, u"Iceland"_s, u"India"_s, u"Indonesia"_s, u"Iraq"_s, u"Ireland"_s, u"Isle Of Man"_s,
        u"Israel"_s, u"Italy"_s, u"Jamaica"_s, u"Japan"_s, u"Jersey"_s, u"Kazakhstan"_s, u"Kenya"_s, u"Kiribati"_s,
        u"Kyrgyzstan"_s, u"Laos"_s, u"Latvia"_s, u"Lebanon"_s, u"Lesotho"_s, u"Libya"_s, u"Liechtenstein"_s,
        u"Lithuania"_s, u"Luxembourg"_s, u"Macau"_s, u"Madagascar"_s, u"Malawi"_s, u"Malaysia"_s, u"Mali"_s,
        u"Malta"_s, u"Mauritania"_s, u"Mauritius"_s, u"Mexico"_s, u"Moldova"_s, u"Mongolia"_s, u"Montenegro"_s,
        u"Morocco"_s, u"Mozambique"_s, u"Namibia"_s, u"Nauru"_s, u"Nepal"_s, u"Netherlands"_s, u"New Zealand"_s,
        u"Nicaragua"_s, u"Niger"_s, u"Nigeria"_s, u"Niue"_s, u"Norway"_s, u"Oman"_s, u"Pakistan"_s, u"Palestine"_s,
        u"Panama"_s, u"Papua New Guinea"_s, u"Paraguay"_s, u"Peru"_s, u"Philippines"_s, u"Poland"_s, u"Portugal"_s,
        u"Puerto Rico"_s, u"Qatar"_s, u"Romania"_s, u"Russia"_s, u"Rwanda"_s, u"Saint Vincent And The Grenadines"_s,
        u"Samoa"_s, u"San Marino"_s, u"Saudi Arabia"_s, u"Scotland"_s, u"Senegal"_s, u"Serbia"_s, u"Seychelles"_s,
        u"Sierra Leone"_s, u"Singapore"_s, u"Slovenia"_s, u"Solomon Islands"_s, u"South Africa"_s, u"South Korea"_s,
        u"South Sudan"_s, u"Spain"_s, u"Sri Lanka"_s, u"St Barthelemy"_s, u"Sudan"_s, u"Sweden"_s, u"Switzerland"_s,
        u"Tahiti"_s, u"Tanzania"_s, u"Thailand"_s, u"Tonga"_s, u"Trinidad Tobago"_s, u"Turkey"_s, u"TurksCaicos"_s,
        u"Tuvalu"_s, u"Uganda"_s, u"United Arab Emirates"_s, u"United States"_s, u"Uruguay"_s, u"Uzbekistan"_s,
        u"Vanuatu"_s, u"Venezuela"_s, u"Wales"_s, u"Zambia"_s, u"Zimbabwe"_s, u"Other"_s, u"Haiti"_s, u"Guinea"_s,
        u"State Of Origin - Unaligned"_s, u"State Of Origin - Queensland"_s, u"State Of Origin - NSW"_s,
        u"City Vs Country - Unaligned"_s, u"City Vs Country - City"_s, u"City Vs Country - Country"_s,
        u"AllStars - Unaligned"_s, u"AllStars - Maori"_s, u"AllStars - Indigenous"_s, u"None"_s
    };
    return list;
}

const QStringList& stadiums() {
    static const QStringList list = {
        u"Stade de France"_s, u"Stade Pierre Mauroy"_s, u"Stade de la Beaujoire"_s, u"Stadium de Toulouse"_s,
        u"Groupama Stadium"_s, u"Atlantic Stadium Bordeaux Metropole"_s, u"Stade Geoffroy-Guichard"_s,
        u"Allianz Riviera"_s, u"Orange Vélodrome"_s, u"Eden Park"_s, u"Suncorp Stadium"_s, u"Aviva Stadium"_s,
        u"Millennium Stadium"_s, u"Emirates Airline Park"_s, u"Stadio Olimpico"_s, u"Murrayfield Stadium"_s,
        u"José Amalfitani Stadium"_s, u"Chichibunomiya Rugby Stadium"_s, u"Estadio Charrúa"_s,
        u"Hage Geingob Stadium"_s, u"Teufaiva Sport Stadium"_s, u"Arcul de Triumf Stadium"_s, u"Estádio Nacional"_s,
        u"Mikheil Meskhi Stadium"_s, u"Apia Park"_s, u"HFC Bank Stadium"_s, u"Estadio Germán Becker"_s,
        u"Estadio Nacional Complutense"_s, u"Stadio Comunale di Monigo"_s, u"Loftus Versfeld Stadium"_s,
        u"Cardiff Arms Park"_s, u"Dexcom Stadium"_s, u"Rodney Parade"_s, u"Hive Stadium"_s, u"Scotstoun Stadium"_s,
        u"Thomond Park"_s, u"Swansea.com Stadium"_s, u"Parc y Scarlets"_s, u"Hollywoodbets Kings Park Stadium"_s,
        u"DHL Stadium"_s, u"Ravenhill Stadium"_s, u"Stadio Sergio Lanfranchi"_s, u"Stade Jean-Dauger"_s,
        u"Stade de la Rabine"_s, u"Stade Chaban-Delmas"_s, u"Stade Pierre-Fabre"_s, u"Stade Marcel-Michelin"_s,
        u"Stade Marcel-Deflandre"_s, u"Matmut Stadium de Gerland"_s, u"Septeo Stadium"_s, u"Estadio du Hameau"_s,
        u"Stade Aimé Giral"_s, u"Stade Jean-Bouin (Paris)"_s, u"Ile de France"_s, u"Stade Mayol"_s,
        u"Stadium de Toulouse"_s, u"Stade Amédée-Domenech"_s, u"Bath Stadium"_s, u"Ashton Gate Stadium"_s,
        u"Sandy Park (Exeter, England)"_s, u"Kingsholm Stadium (Gloucester)"_s, u"Allianz Stadium (Twickenham)"_s,
        u"Mattioli Woods Welford Road Stadium"_s, u"Kingston Park (Newcastle, England)"_s,
        u"Franklin's Gardens (Northampton, England)"_s, u"CorpAcq Stadium"_s, u"StoneX Stadium"_s,
        u"SaberCats Stadium (Houston)"_s, u"Snapdragon Stadium (San Diego)"_s, u"Twickenham Stadium"_s,
        u"Soldier Field (Chicago)"_s, u"Choctaw Stadium (Arlington)"_s,
        u"Veterans Memorial Stadium (Quincy, Massachusetts)"_s, u"Gold Mine on Airline  (New Orleans)"_s,
        u"Starfire Sports (Seattle)"_s, u"America First Field (Salt Lake City)"_s,
        u"AutoNation Sports Field (Florida)"_s, u"Maureen Hendrick's Field (Maryland)"_s,
        u"Stade Municipal (Switzerland)"_s, u"Allianz Stadium (Sydney)"_s, u"FMG Stadium Waikato (Hamilton, NZ)"_s,
        u"HBF Park (Perth)"_s, u"Forsyth Barr Stadium (Dunedin, NZ)"_s, u"Sky Stadium (Wellington, NZ)"_s,
        u"Rugby League Park (Christchurch, NZ)"_s, u"Canberra Stadium (AUS)"_s, u"Training Ground"_s,
        u"Virgin Media Park (Cork, Ireland)"_s, u"Stadio Olimpico (Rome)"_s, u"Principality Stadium (Wales)"_s,
        u"Stadio Comunale Di Monigo (Italy)"_s, u"Loftus Versfeld Stadium (Pretoria, South Africa)"_s,
        u"Emirates Airline Park (Johannesburg, South Africa)"_s, u"Stadio Sergio Lanfranchi (Parma, Italy)"_s,
        u"Kings Park Stadium (Durban, South Africa)"_s, u"Cape Town Stadium"_s, u"Thomond Park (Limerick, Ireland)"_s,
        u"Copthall Stadium"_s, u"American Express Stadium (Brighton)"_s, u"York Stadium"_s
    };
    return list;
}

const QStringList& roles() {
    static const QStringList list = {
        u"Fullback"_s, u"Rugby League Wing"_s, u"Winger Left"_s, u"Winger Right"_s, u"Rugby League Centre"_s,
        u"Inside Centre"_s, u"Outside Centre"_s, u"Rugby League FiveEight"_s, u"Rugby League Halfback"_s,
        u"Fly Half"_s, u"Scrum Half"_s, u"Rugby League Front Row"_s, u"Prop Left"_s, u"Prop Right"_s, u"Hooker"_s,
        u"Rugby League Second Row"_s, u"Rugby League Lock"_s, u"Lock Left"_s, u"Lock Right"_s, u"Flank?"_s,
        u"Open Flank"_s, u"Blind Flank"_s, u"Number Eight"_s
    };
    return list;
}

const QStringList& shortRoles() {
    static const QStringList list = {
        u"FB"_s, u"W"_s, u"WL"_s, u"WR"_s, u"C"_s, u"IC"_s, u"OC"_s, u"FE"_s, u"HB"_s, u"FH"_s, u"SH"_s, u"FR"_s,
        u"PL"_s, u"PR"_s, u"HK"_s, u"SR"_s, u"L"_s, u"LL"_s, u"LR"_s, u"FK"_s, u"OF"_s, u"BF"_s, u"N8"_s
    };
    return list;
}

const QStringList& conversionStyles() {
    static const QStringList list = {
        u"Generic"_s, u"Richie Mounga"_s, u"Jordie Barret"_s, u"Damian Mckenzie"_s, u"Romain Ntamack"_s,
        u"Owen Farrell"_s, u"Dan Biggar"_s, u"Leigh Halfpenny"_s, u"Nicolas Sanchez"_s, u"Thomas Ramos"_s,
        u"Handre Pollard"_s, u"George Ford"_s, u"Johnny Sexton"_s, u"Beauden Barrett"_s
    };
    return list;
}

const QStringList& teamTypes() {
    static const QStringList list = {
        u"Domestic"_s, u"International"_s
    };
    return list;
}

const QStringList& movementProfiles() {
    static const QStringList list = {
        u"Default"_s, u"Heavy"_s
    };
    return list;
}

const QStringList& temperaments() {
    static const QStringList list = {
        u"Cautious"_s, u"Balanced"_s, u"Aggressive"_s
    };
    return list;
}

const QStringList& photogrammetry() {
    static const QStringList list = {
        u"Unknown Photogrammetry Status"_s, u"Got Photogrammetry"_s, u"Awaiting Photogrammetry"_s,
        u"Not Getting Photogrammetry"_s
    };
    return list;
}

const QStringList& clubIcons() {
    static const QStringList list = {
        u"custom"_s, u"epr_bath"_s, u"epr_bristol"_s, u"epr_exeter"_s, u"epr_gloucester"_s, u"epr_harlequins"_s,
        u"epr_leicester"_s, u"epr_newcastle"_s, u"epr_northampton"_s, u"epr_sale"_s, u"epr_saracens"_s,
        u"urc_benetton"_s, u"urc_bulls"_s, u"urc_cardiff"_s, u"urc_connacht"_s, u"urc_dragons"_s, u"urc_edinburgh"_s,
        u"urc_glasgow_warriors"_s, u"urc_leinster"_s, u"urc_lions"_s, u"urc_munster"_s, u"urc_ospreys"_s,
        u"urc_sale_sharks"_s, u"urc_scarletts"_s, u"urc_sharks"_s, u"urc_sharks2"_s, u"urc_stormers"_s,
        u"urc_ulster"_s, u"urc_zebre"_s, u"top14_bordeaux_begles"_s, u"top14_brive"_s, u"top14_castres"_s,
        u"top14_clermont"_s, u"top14_larochelle"_s, u"top14_lyon"_s, u"top14_montpellier"_s, u"top14_pau"_s,
        u"top14_perpigan"_s, u"top14_racing"_s, u"top14_stade_francais"_s, u"top14_toulon"_s, u"top14_toulous"_s,
        u"top14_bayonne"_s, u"pro_agen"_s, u"pro_aviron"_s, u"pro_beziers"_s, u"pro_biarritz"_s,
        u"pro_bourrg_en_bresse"_s, u"pro_carcassonne"_s, u"pro_colomiers"_s, u"pro_grenoble"_s, u"pro_massy"_s,
        u"pro_montaunban"_s, u"pro_mont_de_marsan"_s, u"pro_narbonne"_s, u"pro_nevers"_s, u"pro_oyonnax"_s,
        u"pro_provence"_s, u"pro_rouen"_s, u"pro_sa_vx_charente"_s, u"pro_stade_aurillacois"_s, u"pro_vannes"_s,
        u"pro_landes"_s, u"pro_angouleme"_s, u"pro_valence"_s, u"pro_stade_nicois"_s, u"ml_DallasJackals"_s,
        u"ml_HoustonSabercats"_s, u"ml_NEFreeJacks"_s, u"ml_nola_Gold"_s, u"ml_OldGlory"_s, u"ml_SanDiegoLegion"_s,
        u"ml_SeattleSeawolves"_s, u"ml_UtahWarriors"_s, u"ml_chicagohounds"_s, u"ml_anthemrc"_s, u"ml_la"_s,
        u"ml_miamisharks"_s, u"int_algeria"_s, u"int_american_samoa"_s, u"int_andorra"_s, u"int_armenia"_s,
        u"int_aruba"_s, u"int_australia"_s, u"int_austria"_s, u"int_bahamas"_s, u"int_bangladesh"_s,
        u"int_barbados"_s, u"int_belarus"_s, u"int_belgium"_s, u"int_belgium_team"_s, u"int_bermuda"_s,
        u"int_bolivia"_s, u"int_bonaire"_s, u"int_bosnia_herzegovina"_s, u"int_botswana"_s, u"int_brazil"_s,
        u"int_brazil_2"_s, u"int_brazil_2_w"_s, u"int_brazil_cobras"_s, u"int_brazil_super12"_s, u"int_brunei"_s,
        u"int_brussels_devisl"_s, u"int_bulgaria"_s, u"int_burkino_faso"_s, u"int_burundi"_s, u"int_bvi"_s,
        u"int_cameroon"_s, u"int_canada"_s, u"int_central_african_republic"_s, u"int_chile"_s,
        u"int_chile_condores"_s, u"int_chile_selknam"_s, u"int_china"_s, u"int_chinese_taipai"_s, u"int_columbia"_s,
        u"int_columbia_2"_s, u"int_croatia"_s, u"int_curacao"_s, u"int_cyprus"_s, u"int_czechia"_s, u"int_denmark"_s,
        u"int_dr_congo"_s, u"int_egypt"_s, u"int_el_salvador"_s, u"int_estonia"_s, u"int_eswatini"_s,
        u"int_eswatini_2"_s, u"int_england"_s, u"int_fiji"_s, u"int_finland"_s, u"int_france"_s, u"int_georgia"_s,
        u"int_germany"_s, u"int_germany_2"_s, u"int_grenada"_s, u"int_guam"_s, u"int_guatemala"_s, u"int_guyana"_s,
        u"int_honduras"_s, u"int_hongkong"_s, u"int_iceland"_s, u"int_ireland"_s, u"int_indonesia"_s, u"int_iraq"_s,
        u"int_israel"_s, u"int_israel_telaviv"_s, u"int_italy"_s, u"int_ivory_coast"_s, u"int_ivory_coast_2"_s,
        u"int_jamaica"_s, u"int_japan"_s, u"int_kazakhstan"_s, u"int_kiribati"_s, u"int_korea"_s, u"int_kyrgyzstan"_s,
        u"int_laos"_s, u"int_latvia"_s, u"int_lebanon"_s, u"int_lebanon_phoenix"_s, u"int_lesotho"_s, u"int_libya"_s,
        u"int_liechtenstein"_s, u"int_lithuania"_s, u"int_luxembourg"_s, u"int_macau"_s, u"int_madagascar"_s,
        u"int_malawi"_s, u"int_malawi_2"_s, u"int_malaysia"_s, u"int_mali"_s, u"int_mali_team"_s, u"int_malta"_s,
        u"int_mauritania"_s, u"int_mauritius"_s, u"int_moldova"_s, u"int_mongolia"_s, u"int_montenegro"_s,
        u"int_montenegro_2"_s, u"int_morocco"_s, u"int_mozambique"_s, u"int_namibia"_s, u"int_namibia_welwitschias"_s,
        u"int_nauru"_s, u"int_nepal"_s, u"int_netherlands"_s, u"int_netherlands_delta"_s, u"int_new_zealand"_s,
        u"int_nicaragua"_s, u"int_niger"_s, u"int_nigeria"_s, u"int_niue_island"_s, u"int_norway"_s,
        u"int_nz_black_ferns"_s, u"int_pakistan"_s, u"int_palestine"_s, u"int_panama"_s, u"int_paraguay"_s,
        u"int_peru"_s, u"int_philippines"_s, u"int_png"_s, u"int_poland"_s, u"int_portugal"_s,
        u"int_portugal_national"_s, u"int_puerto_rico"_s, u"int_qatar"_s, u"int_romania"_s, u"int_russia"_s,
        u"int_rwanda"_s, u"int_samoa_men"_s, u"int_samoa_under15s"_s, u"int_samoa_women"_s, u"int_sanmarino"_s,
        u"int_saudi_arabia"_s, u"int_scotland"_s, u"int_senegal"_s, u"int_serbia"_s, u"int_seychelles"_s,
        u"int_sierra_leone"_s, u"int_singapore"_s, u"int_slovenia"_s, u"int_solomon_islands"_s, u"int_southsudan"_s,
        u"int_south_africa"_s, u"int_spain"_s, u"int_st_barthelemy"_s, u"int_st_vincent"_s, u"int_sudan"_s,
        u"int_sudan_rugby"_s, u"int_sweden"_s, u"int_switzerland"_s, u"int_tahiti"_s, u"int_tanzania"_s,
        u"int_thailand"_s, u"int_tonga"_s, u"int_trinidad"_s, u"int_turkey"_s, u"int_turkey_union"_s,
        u"int_turks_caicos"_s, u"int_tuvali"_s, u"int_uganda"_s, u"int_uraguay"_s, u"int_uraguay_superURU"_s,
        u"int_usa"_s, u"int_uzbekistan"_s, u"int_venezuela"_s, u"int_wales"_s, u"int_zambia"_s, u"int_zimbawe"_s,
        u"int_zimbawe_goshawks"_s, u"int_zimbawe_rugby"_s, u"int_argentina"_s, u"int_india"_s, u"int_isleofman"_s,
        u"int_kenya"_s, u"int_mexico"_s, u"int_srilanka"_s, u"rep_afghanistan"_s, u"rep_albania"_s, u"rep_algeria"_s,
        u"rep_andorra"_s, u"rep_angola"_s, u"rep_antigua"_s, u"rep_argentina"_s, u"rep_armenia"_s, u"rep_Australia"_s,
        u"rep_austria"_s, u"rep_azerbaijan"_s, u"rep_bahamas"_s, u"rep_bahrain"_s, u"rep_bangladesh"_s,
        u"rep_barbados"_s, u"rep_belarus"_s, u"rep_belgium"_s, u"rep_belize"_s, u"rep_benin"_s, u"rep_bhutan"_s,
        u"rep_bigant"_s, u"rep_bolivia"_s, u"rep_bosnia"_s, u"rep_botswana"_s, u"rep_brazil"_s, u"rep_brunei"_s,
        u"rep_bulgaria"_s, u"rep_burkinafaso"_s, u"rep_burundi"_s, u"rep_cambodia"_s, u"rep_cameroon"_s,
        u"rep_canada"_s, u"rep_capeverde"_s, u"rep_car"_s, u"rep_chad"_s, u"rep_chile"_s, u"rep_china"_s,
        u"rep_columbia"_s, u"rep_comoros"_s, u"rep_congo"_s, u"rep_cookislands"_s, u"rep_costarica"_s,
        u"rep_croatia"_s, u"rep_cuba"_s, u"rep_cyprus"_s, u"rep_czechia"_s, u"rep_denmark"_s, u"rep_djibouti"_s,
        u"rep_dominica"_s, u"rep_dominican_republic"_s, u"rep_drc"_s, u"rep_east_timor"_s, u"rep_ecuador"_s,
        u"rep_egypt"_s, u"rep_el_salvador"_s, u"rep_England"_s, u"rep_eq_guinea"_s, u"rep_eritrea"_s,
        u"rep_estonia"_s, u"rep_eswatini"_s, u"rep_ethiopia"_s, u"rep_fiji"_s, u"rep_finland"_s, u"rep_France"_s,
        u"rep_gabon"_s, u"rep_gambia"_s, u"rep_georgia"_s, u"rep_germany"_s, u"rep_ghana"_s, u"rep_great_britain"_s,
        u"rep_greece"_s, u"rep_grenada"_s, u"rep_guatemala"_s, u"rep_guinea"_s, u"rep_guinea_bissau"_s,
        u"rep_guyana"_s, u"rep_haiti"_s, u"rep_honduras"_s, u"rep_hong_kong"_s, u"rep_hungary"_s, u"rep_iceland"_s,
        u"rep_india"_s, u"rep_indonesia"_s, u"rep_iran"_s, u"rep_iraq"_s, u"rep_ireland"_s, u"rep_israel"_s,
        u"rep_italy"_s, u"rep_ivorycoast"_s, u"rep_jamaica"_s, u"rep_japan"_s, u"rep_jordan"_s, u"rep_kazakhstan"_s,
        u"rep_kenya"_s, u"rep_kiribati"_s, u"rep_kosovo"_s, u"rep_kuwait"_s, u"rep_kyrgyzstan"_s, u"rep_laos"_s,
        u"rep_latvia"_s, u"rep_lebanon"_s, u"rep_lesotho"_s, u"rep_liberia"_s, u"rep_libya"_s, u"rep_liechtenstein"_s,
        u"rep_lithuania"_s, u"rep_luxembourg"_s, u"rep_macedonia"_s, u"rep_madagascar"_s, u"rep_malawi"_s,
        u"rep_malaysia"_s, u"rep_maldives"_s, u"rep_mali"_s, u"rep_malta"_s, u"rep_marshall_islands"_s,
        u"rep_mauritania"_s, u"rep_mauritius"_s, u"rep_mexico"_s, u"rep_micronesia"_s, u"rep_moldova"_s,
        u"rep_monaco"_s, u"rep_mongolia"_s, u"rep_montenegro"_s, u"rep_morocco"_s, u"rep_mozambique"_s,
        u"rep_myanmar"_s, u"rep_namibia"_s, u"rep_nauru"_s, u"rep_nepal"_s, u"rep_netherlands"_s,
        u"rep_new_zealand"_s, u"rep_nicaragua"_s, u"rep_niger"_s, u"rep_nigeria"_s, u"rep_norway"_s, u"rep_oman"_s,
        u"rep_pakistan"_s, u"rep_palau"_s, u"rep_panama"_s, u"rep_paraguay"_s, u"rep_peru"_s, u"rep_philippines"_s,
        u"rep_png"_s, u"rep_poland"_s, u"rep_portugal"_s, u"rep_qatar"_s, u"rep_romania"_s, u"rep_russia"_s,
        u"rep_rwanda"_s, u"rep_saintkittsandnevis"_s, u"rep_saintlucia"_s, u"rep_saintvincentandthegrenadines"_s,
        u"rep_samoa"_s, u"rep_sanmarino"_s, u"rep_saotome"_s, u"rep_saudiarabia"_s, u"rep_Scotland"_s,
        u"rep_senegal"_s, u"rep_serbia"_s, u"rep_seychelles"_s, u"rep_sierra_leone"_s, u"rep_singapore"_s,
        u"rep_slovakia"_s, u"rep_slovenia"_s, u"rep_solomonislands"_s, u"rep_somalia"_s, u"rep_southkorea"_s,
        u"rep_south_africa"_s, u"rep_south_sudan"_s, u"rep_spain"_s, u"rep_srilanka"_s, u"rep_sudan"_s,
        u"rep_suriname"_s, u"rep_sweden"_s, u"rep_switzerland"_s, u"rep_syria"_s, u"rep_tajikistan"_s,
        u"rep_tanzania"_s, u"rep_thailand"_s, u"rep_togo"_s, u"rep_tonga"_s, u"rep_trinidad"_s, u"rep_tunisia"_s,
        u"rep_turkey"_s, u"rep_turkmenistan"_s, u"rep_tuvalu"_s, u"rep_uganda"_s, u"rep_ukraine"_s,
        u"rep_united_arab_emirates"_s, u"rep_united_states"_s, u"rep_uraguay"_s, u"rep_uzbekistan"_s,
        u"rep_vanuatu"_s, u"rep_venezuela"_s, u"rep_vietnam"_s, u"rep_wales"_s, u"rep_yemen"_s, u"rep_zambia"_s,
        u"rep_zimbabwe"_s, u"cus_01"_s, u"cus_02"_s, u"cus_03"_s, u"cus_04"_s, u"cus_05"_s, u"cus_06"_s, u"cus_07"_s,
        u"cus_08"_s, u"cus_09"_s, u"cus_10"_s, u"cus_11"_s, u"cus_12"_s, u"cus_13"_s, u"cus_14"_s, u"cus_15"_s,
        u"cus_16"_s, u"cus_17"_s, u"cus_18"_s, u"cus_19"_s, u"cus_20"_s, u"cus_21"_s, u"cus_22"_s, u"cus_23"_s,
        u"cus_24"_s, u"cus_25"_s, u"cus_26"_s, u"cus_27"_s, u"cus_28"_s, u"cus_29"_s, u"cus_30"_s, u"cus_31"_s,
        u"cus_32"_s, u"cus_33"_s, u"cus_34"_s, u"cus_35"_s, u"cus_36"_s, u"cus_37"_s, u"cus_38"_s, u"cus_39"_s,
        u"cus_40"_s, u"cus_42"_s, u"cus_43"_s, u"cus_44"_s, u"cus_47"_s, u"cus_48"_s, u"cus_49"_s, u"cus_51"_s,
        u"cus_52"_s, u"cus_53"_s, u"cus_54"_s, u"cus_55"_s, u"cus_56"_s, u"cus_57"_s, u"cus_58"_s, u"cus_59"_s,
        u"cus_60"_s, u"cus_61"_s, u"cus_62"_s, u"cus_63"_s, u"cus_64"_s, u"cus_65"_s, u"cus_66"_s, u"cus_67"_s,
        u"cus_68"_s, u"cus_69"_s, u"cus_70"_s, u"cus_71"_s, u"cus_72"_s, u"cus_73"_s, u"cus_74"_s, u"cus_75"_s,
        u"cus_76"_s, u"cus_78"_s, u"cus_79"_s, u"cus_80"_s, u"pol_budownali_lubin"_s, u"pol_buldo_calosc"_s,
        u"pol_gwiazdki"_s, u"pol_juvenia_krakow"_s, u"pol_lechia"_s, u"pol_ogniwo"_s, u"pol_orkan_sochaczew"_s,
        u"pol_pogon_siedlce"_s, u"pol_posnania"_s, u"pol_skra"_s, u"pol_budowlani"_s, u"pol_bialystok"_s,
        u"ban_bangladesh_amatuers"_s, u"ban_chhatak"_s, u"ban_dinajpur"_s, u"ban_flame_boys"_s, u"ban_JBRC"_s,
        u"ban_kurigram"_s, u"ban_magura"_s, u"ban_narail"_s, u"ban_national"_s, u"ban_ogrojatra"_s, u"ban_satkhira"_s,
        u"ban_sha_academy"_s, u"rom_alba_iulia"_s, u"rom_baia_mare"_s, u"rom_Barlad"_s, u"rom_dinamo"_s,
        u"rom_galati"_s, u"rom_grivita"_s, u"rom_Gura_Humorului"_s, u"rom_Navodari"_s, u"rom_stiinta"_s,
        u"rom_suceava"_s, u"rom_timisoara"_s, u"rom_Universitatea_Cluj"_s, u"rom_constanta"_s, u"rom_rapid"_s,
        u"rom_iasi"_s, u"rom_bucharest_students"_s, u"bra_Charrua"_s, u"bra_curitibia"_s, u"bra_Desterro"_s,
        u"bra_farrapos"_s, u"bra_Jacarei"_s, u"bra_Jaoca"_s, u"bra_pasteur"_s, u"bra_poli"_s, u"bra_sanjose"_s,
        u"bra_saopaulo"_s, u"bra_spac"_s, u"bra_Tornados"_s, u"bra_verrmelho"_s, u"bra_niteroi"_s,
        u"bra_piracicaba"_s, u"bel_Asab"_s, u"bel_bofferdring"_s, u"bel_boitsfort"_s, u"bel_coq_mosan"_s,
        u"bel_dendermonde"_s, u"bel_frameries"_s, u"bel_La_Hulpe"_s, u"bel_liege"_s, u"bel_rc9_huesden"_s,
        u"bel_roc"_s, u"bel_royal_kituro"_s, u"bel_soignies"_s, u"bel_leuven"_s, u"por_AAC"_s, u"por_agronomia"_s,
        u"por_belenenses"_s, u"por_benfica"_s, u"por_cascais"_s, u"por_cdul"_s, u"por_CDUP"_s, u"por_direito"_s,
        u"por_lousa"_s, u"por_saomiguel"_s, u"por_top10"_s, u"club_brazil_cobras"_s, u"club_brussel_devils"_s,
        u"club_cafeteros"_s, u"club_lusitanos"_s, u"club_namibia_welwitschias"_s, u"club_netherlands_delta"_s,
        u"club_selknam"_s, u"club_telaviv"_s, u"club_zimbawe_goshawks"_s, u"rwanda_hippos"_s, u"rwanda_okapis"_s,
        u"rep_bigant_male"_s, u"rep_bigant_female"_s, u"rep_australia"_s, u"rep_nz"_s, u"rep_england"_s,
        u"rep_belguim"_s, u"rep_canada"_s, u"rep_cookislands"_s, u"rep_czechrep"_s, u"rep_denmark"_s, u"rep_fiji"_s,
        u"rep_france"_s, u"rep_germany"_s, u"rep_greece"_s, u"rep_holland"_s, u"rep_hungary"_s, u"rep_ireland"_s,
        u"rep_italy"_s, u"rep_jamaica"_s, u"rep_latvia"_s, u"rep_lebanon"_s, u"rep_malta"_s, u"rep_morocco"_s,
        u"rep_norway"_s, u"rep_png"_s, u"rep_russia"_s, u"rep_samoa"_s, u"rep_scotland"_s, u"rep_serbia"_s,
        u"rep_southafrica"_s, u"rep_spain"_s, u"rep_sweden"_s, u"rep_tonga"_s, u"rep_ukraine"_s, u"rep_usa"_s,
        u"rep_wales"_s, u"sr_blues"_s, u"sr_brumbies"_s, u"sr_chiefs"_s, u"sr_crusaders"_s, u"sr_fijian_drua"_s,
        u"sr_highlanders"_s, u"sr_hurricanes"_s, u"sr_moana"_s, u"sr_rebels"_s, u"sr_reds"_s, u"sr_warratahs"_s,
        u"sr_western_force"_s, u"int_australia_w"_s, u"int_oman"_s
    };
    return list;
}

} // namespace R25Lists
