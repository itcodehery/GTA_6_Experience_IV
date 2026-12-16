#pragma once
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <string>
#include <algorithm>
#include <cctype>

struct VehicleMeta {
    const char* make;
    const char* name;
    const char* category;
};

inline uint32_t JoaatLower(const char* str) {
    uint32_t hash = 0;
    while (*str) {
        char c = *str++;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        hash += static_cast<uint8_t>(c);
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

inline const std::unordered_map<uint32_t, VehicleMeta>& GetVehicleDatabase() {
    static std::unordered_map<uint32_t, VehicleMeta> db;
    if (!db.empty()) return db;

    auto add = [&](const char* model, const char* make, const char* name, const char* cat) {
        db[JoaatLower(model)] = VehicleMeta{ make, name, cat };
    };

    // Complete GTA IV + TLAD + TBoGT Vehicle Database
    add("admiral",     "DUNDREARY",  "ADMIRAL",        "SEDAN");
    add("airtug",      "HVY",        "AIRTUG",         "UTILITY");
    add("akuma",       "DINKA",      "AKUMA",          "MOTORCYCLE");
    add("ambulance",   "BRUTE",      "AMBULANCE",      "EMERGENCY");
    add("angel",       "WESTERN",    "ANGEL",          "MOTORCYCLE");
    add("annihilator", "WESTERN",    "ANNIHILATOR",    "HELICOPTER");
    add("apc",         "HVY",        "APC",            "MILITARY");
    add("avan",        "BRUTE",      "ARMORED VAN",    "EMERGENCY");
    add("banshee",     "BRAVADO",    "BANSHEE",        "SPORTS");
    add("bati",        "PEGASSI",    "BATI 800",       "MOTORCYCLE");
    add("bati2",       "PEGASSI",    "BATI CUSTOM",    "MOTORCYCLE");
    add("benson",      "VAPID",      "BENSON",         "COMMERCIAL");
    add("biff",        "HVY",        "BIFF",           "COMMERCIAL");
    add("blade",       "SHITZU",     "BLADE",          "BOAT");
    add("blista",      "DINKA",      "BLISTA COMPACT", "COMPACT");
    add("bobber",      "WESTERN",    "FREEWAY",        "MOTORCYCLE");
    add("bobcat",      "VAPID",      "BOBCAT",         "PICKUP");
    add("boxville",    "BRUTE",      "BOXVILLE",       "VAN");
    add("buccaneer",   "ALBANY",     "BUCCANEER",      "MUSCLE");
    add("buffalo",     "BRAVADO",    "BUFFALO",        "SPORTS");
    add("bullet",      "VAPID",      "BULLET GT",      "SUPER");
    add("burrito",     "DECLASSE",   "BURRITO",        "VAN");
    add("burrito2",    "DECLASSE",   "LAUNDRY VAN",    "VAN");
    add("bus",         "BRUTE",      "BUS",            "SERVICE");
    add("buzzard",     "NAGASAKI",   "BUZZARD",        "HELICOPTER");
    add("cabby",       "ALBANY",     "CABBY",          "TAXI");
    add("cablecar",    "LTA",        "CABLE CAR",      "TRANSIT");
    add("caddy",       "NAGASAKI",   "CADDY",          "UTILITY");
    add("cavalcade",   "ALBANY",     "CAVALCADE",      "SUV");
    add("cavalcade2",  "ALBANY",     "CAVALCADE FXT",  "SUV");
    add("chavos",      "DINKA",      "CHAVOS",         "SEDAN");
    add("cognoscenti", "ENUS",       "COGNOSCENTI",    "SEDAN");
    add("comet",       "PFISTER",    "COMET",          "SPORTS");
    add("coquette",    "INVERTO",    "COQUETTE",       "SPORTS");
    add("daemon",      "WESTERN",    "DAEMON",         "MOTORCYCLE");
    add("df8",         "IMPONTE",    "DF8-90",         "SEDAN");
    add("diabolus",    "WESTERN",    "DIABOLUS",       "MOTORCYCLE");
    add("dilettante",  "KARIN",      "DILETTANTE",     "COMPACT");
    add("dinghy",      "NAGASAKI",   "DINGHY",         "BOAT");
    add("double",      "DINKA",      "DOUBLE T",       "MOTORCYCLE");
    add("double2",     "DINKA",      "DOUBLE T CUSTOM","MOTORCYCLE");
    add("dukes",       "IMPONTE",    "DUKES",          "MUSCLE");
    add("e109",        "VAPID",      "CONTENDER",      "PICKUP");
    add("emperor",     "ALBANY",     "EMPEROR",        "SEDAN");
    add("emperor2",    "ALBANY",     "EMPEROR",        "SEDAN");
    add("esperanto",   "ALBANY",     "ESPERANTO",      "SEDAN");
    add("f620",        "OCELOT",     "F620",           "COUPE");
    add("faction",     "WILLARD",    "FACTION",        "MUSCLE");
    add("faggio",      "PEGASSI",    "FAGGIO",         "SCOOTER");
    add("faggio2",     "PEGASSI",    "FAGGIO",         "SCOOTER");
    add("fbi",         "BRAVADO",    "FIB BUFFALO",    "EMERGENCY");
    add("feltzer",     "BENEFACTOR", "FELTZER",        "SPORTS");
    add("feroci",      "BRAVADO",    "FEROCI",         "SEDAN");
    add("feroci2",     "BRAVADO",    "FLYUS FEROCI",   "SEDAN");
    add("firetruk",    "MTL",        "FIRE TRUCK",     "EMERGENCY");
    add("flatbed",     "MTL",        "FLATBED",        "COMMERCIAL");
    add("floater",     "SHITZU",     "FLOATER",        "BOAT");
    add("forklift",    "HVY",        "FORKLIFT",       "UTILITY");
    add("fortune",     "VAPID",      "FORTUNE",        "COUPE");
    add("futo",        "KARIN",      "FUTO",           "SPORTS");
    add("fxt",         "ALBANY",     "CAVALCADE FXT",  "PICKUP");
    add("gburrito",    "DECLASSE",   "GANG BURRITO",   "VAN");
    add("habanero",    "EMPEROR",    "HABANERO",       "SUV");
    add("hakuchou",    "SHITZU",     "HAKUCHOU",       "MOTORCYCLE");
    add("hakuchou2",   "SHITZU",     "HAKUCHOU CUSTOM","MOTORCYCLE");
    add("hakumai",     "DINKA",      "HAKUMAI",        "SEDAN");
    add("hellfury",    "WESTERN",    "HELLFURY",       "MOTORCYCLE");
    add("hexer",       "LCC",        "HEXER",          "MOTORCYCLE");
    add("huntley",     "VAPID",      "HUNTLEY SPORT",  "SUV");
    add("infernus",    "PEGASSI",    "INFERNUS",       "SUPER");
    add("ingot",       "VULCAR",     "INGOT",          "SEDAN");
    add("innovation",  "LCC",        "INNOVATION",     "MOTORCYCLE");
    add("intruder",    "KARIN",      "INTRUDER",       "SEDAN");
    add("jetmax",      "SHITZU",     "JETMAX",         "BOAT");
    add("landstalker", "DUNDREARY",  "LANDSTALKER",    "SUV");
    add("limo2",       "BENEFACTOR", "STRETCH E",      "SEDAN");
    add("lokus",       "EMPEROR",    "LOKUS",          "SEDAN");
    add("lycan",       "WESTERN",    "LYCAN",          "MOTORCYCLE");
    add("manana",      "ALBANY",     "MANANA",         "CLASSIC");
    add("marbella",    "WILLARD",    "MARBELLA",       "SEDAN");
    add("marquis",     "DINKA",      "MARQUIS",        "BOAT");
    add("maverick",    "BUCKINGHAM", "MAVERICK",       "HELICOPTER");
    add("merit",       "DECLASSE",   "MERIT",          "SEDAN");
    add("minivan",     "VAPID",      "MINIVAN",        "VAN");
    add("moonbeam",    "DECLASSE",   "MOONBEAM",       "VAN");
    add("mrtasty",     "BRUTE",      "MR. TASTY",      "VAN");
    add("mule",        "MAIBATSU",   "MULE",           "COMMERCIAL");
    add("nightblade",  "WESTERN",    "NIGHTBLADE",     "MOTORCYCLE");
    add("noose",       "VAPID",      "NOOSE CRUISER",  "EMERGENCY");
    add("nrg900",      "SHITZU",     "NRG 900",        "MOTORCYCLE");
    add("nstockade",   "BRUTE",      "NOOSE ENFORCER", "EMERGENCY");
    add("oracle",      "UBERMACHT",  "ORACLE",         "COUPE");
    add("packer",      "MTL",        "PACKER",         "COMMERCIAL");
    add("packer2",     "MTL",        "PACKER",         "COMMERCIAL");
    add("patriot",     "MAMMOTH",    "PATRIOT",        "SUV");
    add("pbus",        "BRUTE",      "PRISON BUS",     "EMERGENCY");
    add("pcj",         "SHITZU",     "PCJ 600",        "MOTORCYCLE");
    add("perennial",   "DINKA",      "PERENNIAL",      "SUV");
    add("perennial2",  "DINKA",      "FLYUS PERENNIAL","SUV");
    add("peyote",      "VAPID",      "PEYOTE",         "CLASSIC");
    add("phantom",     "JOBUILT",    "PHANTOM",        "COMMERCIAL");
    add("pinnacle",    "ANNIS",      "PINNACLE",       "SEDAN");
    add("pmp600",      "SCHYSTER",   "PMP 600",        "SEDAN");
    add("police",      "VAPID",      "POLICE CRUISER", "EMERGENCY");
    add("police2",     "DECLASSE",   "POLICE PATROL",  "EMERGENCY");
    add("police3",     "VAPID",      "POLICE CRUISER", "EMERGENCY");
    add("police4",     "VAPID",      "POLICE STINGER", "EMERGENCY");
    add("policeb",     "WESTERN",    "POLICE BIKE",    "EMERGENCY");
    add("policew",     "VAPID",      "POLICE CRUISER", "EMERGENCY");
    add("polmav",      "BUCKINGHAM", "POLICE MAVERICK","HELICOPTER");
    add("polpatriot",  "MAMMOTH",    "NOOSE PATRIOT",  "EMERGENCY");
    add("pony",        "BRUTE",      "PONY",           "VAN");
    add("predator",    "LCPD",       "PREDATOR",       "BOAT");
    add("premier",     "DECLASSE",   "PREMIER",        "SEDAN");
    add("pres",        "ALBANY",     "PRESIDENTE",     "SEDAN");
    add("primo",       "ALBANY",     "PRIMO",          "SEDAN");
    add("pstockade",   "BRUTE",      "POLICE STOCKADE","EMERGENCY");
    add("rancher",     "DECLASSE",   "RANCHER",        "SUV");
    add("rebla",       "UBERMACHT",  "REBLA",          "SUV");
    add("reefer",      "SHITZU",     "REEFER",         "BOAT");
    add("regina",      "DUNDREARY",  "REGINA",         "SEDAN");
    add("revenant",    "WESTERN",    "REVENANT",       "MOTORCYCLE");
    add("rhapsody",    "DECLASSE",   "RHAPSODY",       "COMPACT");
    add("ripley",      "HVY",        "RIPLEY",         "UTILITY");
    add("rom",         "ALBANY",     "ROMAN'S TAXI",   "TAXI");
    add("romero",      "CHARIOT",    "ROMERO HEARSE",  "SEDAN");
    add("ruiner",      "IMPONTE",    "RUINER",         "MUSCLE");
    add("sabre",       "DECLASSE",   "SABRE",          "MUSCLE");
    add("sabre2",      "DECLASSE",   "SABRE",          "MUSCLE");
    add("sabregt",     "DECLASSE",   "SABRE GT",       "MUSCLE");
    add("sanchez",     "MAIBATSU",   "SANCHEZ",        "MOTORCYCLE");
    add("schafter",    "BENEFACTOR", "SCHAFTER",       "SEDAN");
    add("schafter2",   "BENEFACTOR", "SCHAFTER",       "SEDAN");
    add("schafter3",   "BENEFACTOR", "SCHAFTER V12",   "SPORTS");
    add("sentinel",    "UBERMACHT",  "SENTINEL",       "COUPE");
    add("serrano",     "BENEFACTOR", "SERRANO",        "SUV");
    add("serrano2",    "BENEFACTOR", "SERRANO",        "SUV");
    add("skylift",     "HVY",        "SKYLIFT",        "HELICOPTER");
    add("slamvan",     "VAPID",      "SLAMVAN",        "MUSCLE");
    add("smuggler",    "SHITZU",     "SMUGGLER",       "BOAT");
    add("solair",      "WILLARD",    "SOLAIR",         "SEDAN");
    add("speedo",      "VAPID",      "SPEEDO",         "VAN");
    add("squalo",      "SHITZU",     "SQUALO",         "BOAT");
    add("stalion",     "CLASSIQUE",  "STALLION",       "MUSCLE");
    add("steed",       "VAPID",      "STEED",          "COMMERCIAL");
    add("stockade",    "BRUTE",      "SECURICAR",      "COMMERCIAL");
    add("stratum",     "ZIRCONIUM",  "STRATUM",        "SEDAN");
    add("stretch",     "DUNDREARY",  "STRETCH",        "SEDAN");
    add("subway_hi",   "LTA",        "SUBWAY",         "TRANSIT");
    add("subway_lo",   "LTA",        "SUBWAY",         "TRANSIT");
    add("sultan",      "KARIN",      "SULTAN",         "SPORTS");
    add("sultanrs",    "KARIN",      "SULTAN RS",      "SUPER");
    add("superd",      "ENUS",       "SUPER DIAMOND",  "SEDAN");
    add("superd2",     "ENUS",       "SUPER DROP",     "COUPE");
    add("supergt",     "DEWBAUCHEE", "SUPER GT",       "SPORTS");
    add("swift",       "BUCKINGHAM", "SWIFT",          "HELICOPTER");
    add("tampa",       "DECLASSE",   "TAMPA",          "MUSCLE");
    add("taxi",        "VAPID",      "TAXI",           "TAXI");
    add("taxi2",       "DECLASSE",   "MERIT TAXI",     "TAXI");
    add("tourmav",     "BUCKINGHAM", "HELITOURS",      "HELICOPTER");
    add("towtruck",    "VAPID",      "TOWTRUCK",       "UTILITY");
    add("trash",       "JOBUILT",    "TRASHMASTER",    "COMMERCIAL");
    add("tropic",      "SHITZU",     "TROPIC",         "BOAT");
    add("tuga",        "SHITZU",     "TUG",            "BOAT");
    add("turismo",     "GROTTI",     "TURISMO",        "SUPER");
    add("uranus",      "VAPID",      "URANUS",         "COUPE");
    add("vader",       "SHITZU",     "VADER",          "MOTORCYCLE");
    add("vigero",      "DECLASSE",   "VIGERO",         "MUSCLE");
    add("vigero2",     "DECLASSE",   "VIGERO",         "MUSCLE");
    add("vincent",     "MAIBATSU",   "VINCENT",        "SEDAN");
    add("virgo",       "DUNDREARY",  "VIRGO",          "COUPE");
    add("voodoo",      "DECLASSE",   "VOODOO",         "CLASSIC");
    add("washington",  "ALBANY",     "WASHINGTON",     "SEDAN");
    add("wayfarer",    "WESTERN",    "WAYFARER",       "MOTORCYCLE");
    add("willard",     "WILLARD",    "WILLARD",        "SEDAN");
    add("wolfsbane",   "WESTERN",    "WOLFSBANE",      "MOTORCYCLE");
    add("yankee",      "VAPID",      "YANKEE",         "COMMERCIAL");
    add("yankee2",     "VAPID",      "YANKEE",         "COMMERCIAL");
    add("zombieb",     "WESTERN",    "ZOMBIE",         "MOTORCYCLE");

    return db;
}

inline const char* GetWeaponName(uint32_t weaponId) {
    switch (weaponId) {
        case 0:  return "UNARMED";
        case 1:  return "BASEBALL BAT";
        case 2:  return "POOL CUE";
        case 3:  return "KNIFE";
        case 4:  return "HILLINGER FRAG";
        case 5:  return "MOLOTOV";
        case 7:  return "GIRARDI ES9";
        case 9:  return "HAWK & LITTLE .50";
        case 10: return "SHREWSBURY DRIFTER";
        case 11: return "MORELAND COMBAT SHOTGUN";
        case 12: return "SCORPIO AKULUS";
        case 13: return "VOM FEUER VF5";
        case 14: return "MORELAND AK-47";
        case 15: return "HAWK & LITTLE MEDIATOR";
        case 16: return "WORTHAM W-10";
        case 17: return "WORTHAM W-14";
        case 18: return "KOZLOV HIND RPG";
        // EFLC (TLAD / TBoGT) weapons
        case 21: return "DEEVER TECH GLR40";
        case 22: return "SHREWSBURY SM-69";
        case 23: return "SHREWSBURY HOBO";
        case 24: return "GIRARDI ES18";
        case 25: return "PIPE BOMB";
        case 26: return "POOL CUE";
        case 27: return "DUKE MUSTANG .44";
        case 28: return "DEEVER TECH DSG";
        case 29: return "ADB PD-90";
        case 30: return "SCORPIO GOLD";
        case 31: return "ADB M350";
        case 32: return "SCHLAMM DRX";
        case 33: return "HILLINGER C4";
        case 34: return "PARACHUTE";
        case 45: return "CAMERA";
        case 46: return "THROWN OBJECT";
        default: return "WEAPON";
    }
}

inline bool IsMeleeWeapon(uint32_t weaponId) {
    return weaponId == 0 || weaponId == 1 || weaponId == 2 || weaponId == 3 || weaponId == 26 || weaponId == 34 || weaponId == 45;
}

inline uint32_t GetWeaponClipSize(uint32_t weaponId) {
    switch (weaponId) {
        case 4:  return 1;   // Grenade
        case 5:  return 1;   // Molotov
        case 7:  return 17;  // Pistol
        case 9:  return 9;   // Combat Pistol (Desert Eagle)
        case 10: return 8;   // Pump Shotgun
        case 11: return 10;  // Combat Shotgun
        case 12: return 50;  // Micro-SMG
        case 13: return 30;  // SMG
        case 14: return 30;  // Assault Rifle (AK-47)
        case 15: return 30;  // Carbine Rifle (M4)
        case 16: return 5;   // Sniper Rifle
        case 17: return 10;  // Combat Sniper
        case 18: return 1;   // RPG
        case 21: return 1;   // Grenade Launcher
        case 22: return 8;   // Assault Shotgun
        case 23: return 2;   // Sawed-Off Shotgun
        case 24: return 17;  // Automatic 9mm
        case 25: return 1;   // Pipe Bomb
        case 27: return 8;   // Pistol .44
        case 28: return 8;   // Explosive Shotgun
        case 29: return 50;  // Assault SMG
        case 30: return 30;  // Gold SMG
        case 31: return 200; // Advanced MG
        case 32: return 10;  // Advanced Sniper
        case 33: return 1;   // Sticky Bomb
        case 46: return 1;   // Picked-up world object (brick, bottle, cup)
        default: return 0;
    }
}

inline std::string LookupFriendlyZone(const char* rawZone) {
    if (!rawZone || !rawZone[0]) return "";
    static const std::unordered_map<std::string, const char*> zones = {
        {"ALGC",  "Algonquin"},
        {"ALGO",  "Algonquin"},
        {"ALDN",  "Alderney"},
        {"ACTR",  "Acter"},
        {"ACTI",  "Acter Industrial Park"},
        {"ALDER", "Alderney City"},
        {"BEEC",  "Beechwood City"},
        {"BERC",  "Berchem"},
        {"BOAB",  "BOABO"},
        {"BOULE", "Boulevard"},
        {"BRKR",  "Broker"},
        {"BRKBR", "Broker Bridge"},
        {"CASG",  "Castle Gardens"},
        {"CASGR", "Castle Garden City"},
        {"CERA",  "Cerveza Heights"},
        {"CHIN",  "Chinatown"},
        {"CITH",  "City Hall"},
        {"COIS",  "Colony Island"},
        {"DOWTW", "Downtown"},
        {"DUKS",  "Dukes"},
        {"EAHOL", "East Holland"},
        {"EHOOK", "East Hook"},
        {"EISLC", "East Island City"},
        {"EXCH",  "The Exchange"},
        {"FIISL", "Firefly Island"},
        {"FIPRO", "Firefly Projects"},
        {"FISHS", "Fishmarket South"},
        {"FISHN", "Fishmarket North"},
        {"FORTS", "Fortside"},
        {"FRANI", "Francis Intl. Airport"},
        {"HAPPI", "Happiness Island"},
        {"HATG",  "Hatton Gardens"},
        {"HOVE",  "Hove Beach"},
        {"INDUS", "Industrial"},
        {"LANC",  "Lancet"},
        {"LANCA", "Lancaster"},
        {"LEFTW", "Leftwood"},
        {"LITAL", "Little Italy"},
        {"LOWER", "Lower Easton"},
        {"MEADP", "Meadows Park"},
        {"MEADH", "Meadow Hills"},
        {"MIDPA", "Middle Park"},
        {"MIDPE", "Middle Park East"},
        {"MIDPW", "Middle Park West"},
        {"NOHOL", "North Holland"},
        {"NORMY", "Normandy"},
        {"NORTH", "Northwood"},
        {"NRTB",  "Northern Gardens"},
        {"OUTL",  "Outlook"},
        {"PORTU", "Port Tudor"},
        {"PRES",  "Presidents City"},
        {"PURG",  "Purgatory"},
        {"ROTTE", "Rotterdam Hill"},
        {"SCHOL", "Schottler"},
        {"SOHBO", "South Bohan"},
        {"SOUsl", "South Slopes"},
        {"SOUSL", "South Slopes"},
        {"STARJ", "Star Junction"},
        {"STEIN", "Steinway"},
        {"SUFFO", "Suffolk"},
        {"THEMB", "The Meat Quarter"},
        {"THETRI","The Triangle"},
        {"TUDOR", "Tudor"},
        {"VARS",  "Varsity Heights"},
        {"WESTD", "Westdyke"},
        {"WESTM", "Westminster"},
        {"WILLI", "Willis"},
        {"BOHAN", "Bohan"},
        {"CHASE", "Chase Point"},
        {"CHRGB", "Charge Island"},
        {"LITT",  "Little Bay"},
        {"BHAN",  "Bohan"},
    };
    std::string key(rawZone);
    std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    auto it = zones.find(key);
    if (it != zones.end()) return it->second;
    return rawZone;
}
