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

} // namespace R25Lists
