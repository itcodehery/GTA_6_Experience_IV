#pragma once
#include <string>
#include <unordered_map>
#include <cctype>

struct MissionMeta {
    int         number;   // Story mission order (1..88 for IV, 1..22 TLAD, 1..26 TBoGT)
    const char* giver;    // Contact / Mission giver
    const char* reward;   // Cash reward or notable unlock/detail
};

inline std::string NormalizeMissionKey(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    bool prevSpace = true;
    for (char c : raw) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (std::isalnum(uc)) {
            out.push_back(static_cast<char>(std::toupper(uc)));
            prevSpace = false;
        } else if (c == '\'' || c == '"') {
            // Skip apostrophes/quotes for resilient matching
        } else if (!prevSpace) {
            out.push_back(' ');
            prevSpace = true;
        }
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

inline const std::unordered_map<std::string, MissionMeta>& GetMissionDatabase() {
    static std::unordered_map<std::string, MissionMeta> db;
    if (!db.empty()) return db;

    auto add = [&](const char* title, int num, const char* giver, const char* reward) {
        db[NormalizeMissionKey(title)] = MissionMeta{ num, giver, reward };
    };

    // =========================================================================
    // GRAND THEFT AUTO IV — COMPLETE STORY MISSIONS
    // =========================================================================
    add("The Cousins Bellic",                 1,  "ROMAN BELLIC",       "PROLOGUE");
    add("It's Your Call",                     2,  "ROMAN BELLIC",       "REWARD $30");
    add("Three's a Crowd",                    3,  "ROMAN BELLIC",       "UNLOCKS CLOTHING");
    add("First Date",                         4,  "MICHELLE",           "UNLOCKS BOWLING");
    add("Bleed Out",                          5,  "ROMAN BELLIC",       "REWARD $50");
    add("Easy Fare",                          6,  "ROMAN BELLIC",       "REWARD $100");
    add("Jamaican Heat",                      7,  "ROMAN BELLIC",       "REWARD $150");
    add("Bull in a China Shop",               8,  "VLAD GLEBOV",        "REWARD $50");
    add("Hung Out to Dry",                    9,  "VLAD GLEBOV",        "REWARD $100");
    add("Clean Getaway",                      10, "VLAD GLEBOV",        "REWARD $150");
    add("Ivan the Not So Terrible",           11, "VLAD GLEBOV",        "REWARD $200");
    add("Uncle Vlad",                         12, "ROMAN BELLIC",       "STORY MILESTONE");
    add("Crime and Punishment",               13, "MIKHAIL FAUSTIN",    "REWARD $200");
    add("Do You Have Protection?",            14, "MIKHAIL FAUSTIN",    "REWARD $400");
    add("Concrete Jungle",                    15, "LITTLE JACOB",       "REWARD $200");
    add("Shadow",                             16, "LITTLE JACOB",       "REWARD $250");
    add("Final Destination",                  17, "MIKHAIL FAUSTIN",    "REWARD $500");
    add("No Love Lost",                       18, "MIKHAIL FAUSTIN",    "REWARD $700");
    add("Rigged to Blow",                     19, "MIKHAIL FAUSTIN",    "REWARD $700");
    add("The Master and the Molotov",         20, "DIMITRI RASCALOV",   "STORY MILESTONE");
    add("Russian Revolution",                 21, "DIMITRI RASCALOV",   "UNLOCKS BOHAN");
    add("Roman's Sorrow",                     22, "ROMAN BELLIC",       "NEW SAFEHOUSE");
    add("Search and Delete",                  23, "BRUCIE KIBBUTZ",     "REWARD $3,500");
    add("Easy as Can Be",                     24, "BRUCIE KIBBUTZ",     "REWARD $3,500");
    add("Out of the Closet",                  25, "BRUCIE KIBBUTZ",     "REWARD $6,750");
    add("No. 1",                              26, "BRUCIE KIBBUTZ",     "UNLOCKS STREET RACES");
    add("Escuela of the Streets",             27, "MANNY ESCUELA",      "REWARD $1,000");
    add("Street Sweeper",                     28, "MANNY ESCUELA",      "REWARD $1,100");
    add("The Puerto Rican Connection",        29, "MANNY ESCUELA",      "REWARD $1,500");
    add("Luck of the Irish",                  30, "ELIZABETA TORRES",   "REWARD $1,500");
    add("Blow Your Cover",                    31, "ELIZABETA TORRES",   "REWARD $2,000");
    add("The Snow Storm",                     32, "ELIZABETA TORRES",   "REWARD $2,500");
    add("Have a Heart",                       33, "ELIZABETA TORRES",   "REWARD $3,000");
    add("Call and Collect",                   34, "FRANCIS McREARY",    "REWARD $1,000");
    add("Final Interview",                    35, "FRANCIS McREARY",    "REWARD $1,000");
    add("Holland Nights",                     36, "FRANCIS McREARY",    "REWARD $5,000");
    add("Lure",                               37, "FRANCIS McREARY",    "REWARD $5,000");
    add("Deconstruction for Beginners",       38, "PLAYBOY X",          "REWARD $6,500");
    add("Photo Shoot",                        39, "PLAYBOY X",          "REWARD $6,750");
    add("Ruff Rider",                         40, "DWAYNE FORGE",       "REWARD $6,000");
    add("Undress to Kill",                    41, "DWAYNE FORGE",       "REWARD $6,250");
    add("The Holland Play",                   42, "PLAYBOY X",          "MAJOR CHOICE");
    add("Wrong is Right",                     43, "U.L. PAPER",         "REWARD $6,500");
    add("Portrait of a Killer",               44, "U.L. PAPER",         "REWARD $6,750");
    add("Dust Off",                           45, "U.L. PAPER",         "REWARD $7,000");
    add("Paper Trail",                        46, "U.L. PAPER",         "REWARD $7,500");
    add("Harboring a Grudge",                 47, "PACKIE McREARY",     "REWARD $7,500");
    add("Waste Not Want Knots",               48, "PACKIE McREARY",     "REWARD $8,000");
    add("Three Leaf Clover",                  49, "PACKIE McREARY",     "REWARD $250,000");
    add("Actions Speak Louder than Words",    50, "GERRY McREARY",      "REWARD $9,000");
    add("I Need Your Clothes, Your Boots, and Your Motorcycle", 51, "GERRY McREARY", "REWARD $9,250");
    add("Smackdown",                          52, "DERRICK McREARY",    "REWARD $6,500");
    add("Babysitting",                        53, "DERRICK McREARY",    "REWARD $7,000");
    add("Tunnel of Death",                    54, "DERRICK McREARY",    "REWARD $7,500");
    add("Blood Brothers",                     55, "FRANCIS McREARY",    "MAJOR CHOICE");
    add("Undertaker",                         56, "PACKIE McREARY",     "STORY MILESTONE");
    add("I'll Take Her",                      57, "GERRY McREARY",      "REWARD $9,500");
    add("Ransom",                             58, "PACKIE McREARY",     "STORY MISSION");
    add("She's a Keeper",                     59, "GERRY McREARY",      "REWARD $9,500");
    add("Diamonds Are a Girl's Best Friend",  60, "GERRY McREARY",      "STORY MILESTONE");
    add("A Long Way to Fall",                 61, "RAY BOCCINO",        "REWARD $8,500");
    add("Taking in the Trash",                62, "RAY BOCCINO",        "REWARD $9,000");
    add("Meltdown",                           63, "RAY BOCCINO",        "REWARD $9,500");
    add("Museum Piece",                       64, "RAY BOCCINO",        "REWARD $9,500");
    add("No Way on the Subway",               65, "RAY BOCCINO",        "REWARD $9,500");
    add("Late Checkout",                      66, "RAY BOCCINO",        "REWARD $11,000");
    add("Weekend at Florian's",               67, "RAY BOCCINO",        "STORY MILESTONE");
    add("Hating the Haters",                  68, "BERNIE CRANE",       "REWARD $6,000");
    add("Union Drive",                        69, "BERNIE CRANE",       "REWARD $6,250");
    add("Buoys Ahoy",                         70, "BERNIE CRANE",       "REWARD $6,500");
    add("Hostile Negotiation",                71, "ROMAN BELLIC",       "STORY MILESTONE");
    add("Truck Hustle",                       72, "PHIL BELL",          "REWARD $11,000");
    add("Catch the Wave",                     73, "PHIL BELL",          "REWARD $7,500");
    add("Trespass",                           74, "PHIL BELL",          "REWARD $10,500");
    add("To Live and Die in Alderney",        75, "PHIL BELL",          "REWARD $12,000");
    add("Pegorino's Pride",                   76, "JIMMY PEGORINO",     "REWARD $10,500");
    add("Payback",                            77, "JIMMY PEGORINO",     "REWARD $9,000");
    add("Flatline",                           78, "JIMMY PEGORINO",     "REWARD $13,000");
    add("Pest Control",                       79, "JIMMY PEGORINO",     "REWARD $14,500");
    add("Entourage",                          80, "JON GRAVELLI",       "REWARD $12,000");
    add("Dining Out",                         81, "JON GRAVELLI",       "REWARD $13,250");
    add("Liquidize the Assets",               82, "JON GRAVELLI",       "REWARD $14,500");
    add("That Special Someone",               83, "U.L. PAPER",         "MAJOR CHOICE");
    add("One Last Thing",                     84, "JIMMY PEGORINO",     "FINAL CHOICE");
    add("If the Price is Right",              85, "DEAL ENDING",        "REWARD $250,000");
    add("A Dish Served Cold",                 86, "REVENGE ENDING",     "STORY FINALE");
    add("Mr. & Mrs. Bellic",                  87, "ROMAN BELLIC",       "STORY FINALE");
    add("A Revenger's Tragedy",               88, "FINALE",             "FINAL MISSION");
    add("Out of Commission",                  88, "FINALE",             "FINAL MISSION");

    // =========================================================================
    // THE LOST AND DAMNED (TLAD) — KEY MISSIONS
    // =========================================================================
    add("Clean and Serene",                   1,  "BILLY GREY",         "THE LOST MC");
    add("Angels in America",                  2,  "BILLY GREY",         "THE LOST MC");
    add("It's War",                           3,  "BILLY GREY",         "REWARD $750");
    add("Action/Reaction",                    4,  "BILLY GREY",         "REWARD $1,000");
    add("Liberty City Choppers",              5,  "JIM FITZGERALD",     "REWARD $1,000");
    add("Bad Cop Drop",                       6,  "JIM FITZGERALD",     "REWARD $1,500");
    add("Buyer's Market",                     7,  "ELIZABETA TORRES",   "REWARD $1,000");
    add("Politics",                           8,  "THOMAS STUBBS",      "REWARD $2,000");
    add("Off Route",                          9,  "THOMAS STUBBS",      "REWARD $2,500");
    add("This Shit's Cursed",                 10, "BILLY GREY",         "THE LOST MC");
    add("Hit the Pipe",                       11, "JIM FITZGERALD",     "REWARD $1,500");
    add("End of Chapter",                     12, "JIM FITZGERALD",     "REWARD $2,000");
    add("Bad Standing",                       13, "JIM FITZGERALD",     "REWARD $2,000");
    add("Heavy Toll",                         14, "ELIZABETA TORRES",   "REWARD $1,000");
    add("Marta Full of Grace",                15, "ELIZABETA TORRES",   "REWARD $2,000");
    add("Shifting Weight",                    16, "ELIZABETA TORRES",   "REWARD $2,500");
    add("Diamonds in the Rough",              17, "RAY BOCCINO",        "REWARD $2,500");
    add("Collector's Item",                   18, "RAY BOCCINO",        "REWARD $10,000");
    add("Was It Worth It?",                   19, "RAY BOCCINO",        "REWARD $2,000");
    add("Get Lost",                           22, "THOMAS STUBBS",      "FINAL MISSION");

    // =========================================================================
    // THE BALLAD OF GAY TONY (TBOGT) — KEY MISSIONS
    // =========================================================================
    add("I Luv LC",                           1,  "TONY PRINCE",        "PROLOGUE");
    add("Practice Swing",                     2,  "TONY PRINCE",        "REWARD $1,000");
    add("Chinese Takeout",                    3,  "TONY PRINCE",        "REWARD $2,000");
    add("Momma's Boy",                        4,  "ADRIANA LOPEZ",      "REWARD $1,000");
    add("Corner Kids",                        5,  "HENRIQUE & ARMANDO", "REWARD $1,500");
    add("Clocking Off",                       6,  "HENRIQUE & ARMANDO", "REWARD $2,000");
    add("Sexy Time",                          7,  "YUSUF AMIR",         "REWARD $5,000");
    add("High Dive",                          8,  "YUSUF AMIR",         "REWARD $5,000");
    add("Caught with Your Pants Down",        9,  "YUSUF AMIR",         "REWARD $5,000");
    add("Kibbutz Number One",                 10, "MORI KIBBUTZ",       "REWARD $1,500");
    add("This Ain't Checkers",                11, "MORI KIBBUTZ",       "REWARD $2,000");
    add("No. 3",                              12, "MORI KIBBUTZ",       "REWARD $2,500");
    add("Bang Bang",                          13, "TONY PRINCE",        "REWARD $3,000");
    add("Blog This!...",                      14, "TONY PRINCE",        "REWARD $2,000");
    add("Boulevard Baby",                     15, "TONY PRINCE",        "REWARD $2,500");
    add("Frosting on the Cake",               16, "TONY PRINCE",        "REWARD $3,000");
    add("Going Deep",                         17, "RAY BULGARIN",       "REWARD $5,000");
    add("Dropping In",                        18, "RAY BULGARIN",       "REWARD $5,000");
    add("In the Crosshairs",                  19, "RAY BULGARIN",       "REWARD $5,000");
    add("For the Man Who Has Everything",     20, "YUSUF AMIR",         "REWARD $10,000");
    add("Ladies' Night",                      21, "TONY PRINCE",        "REWARD $3,000");
    add("Ladies Half Price",                  22, "TONY PRINCE",        "REWARD $3,000");
    add("Party's Over",                       23, "TONY PRINCE",        "STORY MILESTONE");
    add("Departure Time",                     26, "TONY PRINCE",        "FINAL MISSION");

    return db;
}
