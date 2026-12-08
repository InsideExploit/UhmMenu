#pragma once

#include <cstdint>

// the game's vehicle collection (uiProgressDataset in data.rpf): one table per category, names are model names
struct vehicle_entry
{
    const char* m_name;
    const char* m_label;
};

struct vehicle_category
{
    const char* m_title;
    const char* m_label;
    const vehicle_entry* m_entries;
    int32_t m_count;
};

static const vehicle_entry g_vehicles_super[] =
{
    { "cheetah2", "'95 Grotti Cheetah" },
    { "infernus2", "'96 Pegassi Infernus" },
    { "zorrusso", "Granforma Zorrusso" },
    { "italirsx", "Grotti Itali RSX" },
    { "tempesta", "Pegassi Tempesta" },
    { "vitello", "Pegassi Vitello" },
    { "furia", "Piccia Furia" },
    { "emerus", "Progen Emerus" },
    { "thrax", "Truffade Thrax" },
};

static const vehicle_entry g_vehicles_sports[] =
{
    { "mambagt", "'64 Declasse Mamba GT" },
    { "sentinelclassic2", "'85 bermacht Sentinel" },
    { "cometretro", "'88 Pfister Comet" },
    { "schafter3", "Benefactor Schafter V12" },
    { "banshee", "Bravado Banshee" },
    { "sultan", "Emperor Sultan" },
    { "carbonizzare", "Grotti Carbonizzare" },
    { "coquette", "Invetero Coquette" },
    { "coquette4", "Invetero Coquette D10" },
    { "comet7", "Pfister Comet S2" },
    { "growler", "Pfister Growler" },
    { "neon", "Pfister Neon" },
};

static const vehicle_entry g_vehicles_coupe[] =
{
    { "hustler", "'32 Vapid Hustler" },
    { "ruiner", "'82 Imponte Ruiner" },
    { "blista2", "'85 Dinka Blista" },
    { "futo", "'85 Karin Futo" },
    { "elegy", "'90 Annis Elegy" },
    { "lasso", "'90 Willard Lasso" },
    { "arcturus", "'93 Dundreary Arcturus" },
    { "penumbraff", "'97 Maibatsu Penumbra FF" },
    { "paragon", "Ascot Paragon" },
    { "schutzen", "Benefactor Schutzen" },
    { "zion2", "bermacht APOC" },
    { "cypher", "bermacht Cypher" },
    { "windsor2", "Buckingham Windsor Drop" },
    { "akane", "Declasse Akane" },
    { "vectre", "Emperor Vectre" },
    { "fr36", "Fathom FR36" },
    { "penumbra", "Maibatsu Penumbra" },
    { "drafter", "Obey 8F Drafter" },
};

static const vehicle_entry g_vehicles_muscle[] =
{
    { "hermes", "'50 Albany Hermes" },
    { "declasse500", "'55 Declasse Bobcat 500" },
    { "slamvan", "'56 Vapid Slamvan" },
    { "devanity", "'59 Albany Devanity" },
    { "coquette2", "'64 Invetero Coquette" },
    { "buccaneer", "'65 Albany Buccaneer" },
    { "chino", "'65 Dundreary Chino" },
    { "dominatorclassic", "'65 Vapid Dominator" },
    { "yosemite", "'67 Declasse Yosemite" },
    { "stallion", "'68 Classique Stallion" },
    { "gauntlet5", "'69 Bravado Gauntlet Custom" },
    { "ganado", "'70 Vapid Ganado" },
    { "picador", "'72 Declasse Picador" },
    { "tulip", "'72 Declasse Tulip" },
    { "vamos", "'74 Declasse Vamos" },
    { "manana", "'77 Albany Manana" },
    { "phoenix", "'77 Imponte Phoenix" },
    { "tulip2", "'78 Declasse Tulip M-100" },
    { "gauntlet4", "Bravado Gauntlet Hellfire" },
    { "vigero3", "Declasse Vigero ZX Convertible" },
    { "dominator", "Vapid Dominator" },
    { "dominator7", "Vapid Dominator ASP" },
    { "dominator9", "Vapid Dominator GT" },
};

static const vehicle_entry g_vehicles_sedan[] =
{
    { "buffalo", "'07 Bravado Buffalo" },
    { "buffalo6", "'19 Bravado Buffalo" },
    { "meritlx", "'20 Declasse Impaler" },
    { "sungrazer", "'61 Sirius Sungrazer" },
    { "parkland", "'71 Declasse Parkland" },
    { "impaler6", "'80 Declasse Impaler" },
    { "emperor", "'85 Albany Emperor" },
    { "woodland", "'85 Schyster Woodland" },
    { "grouse", "'92 Willard Grouse" },
    { "impaler5", "'95 Declasse Impaler SZ" },
    { "feroci", "'98 Karin Feroci" },
    { "stanier", "'98 Vapid Stanier" },
    { "primo", "Albany Primo" },
    { "vstr", "Albany V-STR" },
    { "schafters", "Benefactor Schafter S" },
    { "greta", "BF Greta" },
    { "bogan", "Bravado Bogan" },
    { "raiden", "Coil Raiden" },
    { "chavosxs", "Dinka Chavos XS" },
    { "sugoi", "Dinka Sugoi" },
    { "asterope2", "Karin Asterope GZ" },
    { "intruder", "Karin Intruder" },
    { "animus", "Obey Animus" },
    { "tailgater2", "Obey Tailgater S" },
    { "jugular", "Ocelot Jugular" },
    { "pmp700", "Schyster PMP 700" },
    { "lowline", "Vapid Lowline" },
    { "stanierg2", "Vapid Stanier G2" },
};

static const vehicle_entry g_vehicles_suv[] =
{
    { "crawler", "'82 Canis Crawler" },
    { "hellion", "'95 Annis Hellion" },
    { "cavalcade3", "Albany Cavalcade XL" },
    { "dubsta", "Benefactor Dubsta" },
    { "xls", "Benefactor XLS" },
    { "reblagts", "bermacht Rebla GTS" },
    { "dorado", "Bravado Dorado" },
    { "gresleyxt", "Bravado Gresley XT" },
    { "jubilee", "Buckingham Jubilee" },
    { "kamacho", "Canis Kamacho" },
    { "mesa", "Canis Mesa" },
    { "granger", "Declasse Granger" },
    { "granger3600lx", "Declasse Granger 3600LX" },
    { "landstalker2", "Dundreary Landstalker XL" },
    { "baller2", "Gallivanter Baller" },
    { "baller8", "Gallivanter Baller ST-D" },
    { "allander", "Karin Allander" },
    { "toros", "Pegassi Toros" },
    { "astron", "Pfister Astron" },
    { "aleutian", "Vapid Aleutian" },
    { "montagne", "Vapid Montagne" },
    { "montagnexl", "Vapid Montagne XL" },
};

static const vehicle_entry g_vehicles_pickup[] =
{
    { "reclaimerclassic", "'70 Vapid Reclaimer" },
    { "walton", "'81 Declasse Walton" },
    { "bobcatxl", "'84 Declasse Bobcat XL" },
    { "rebel", "'84 Karin Rebel" },
    { "rancher", "'86 Declasse Rancher" },
    { "bison900", "'95 Bravado Bison 900" },
    { "bison", "Bravado Bison" },
    { "bison1800", "Bravado Bison 1800" },
    { "bison3800", "Bravado Bison 3800" },
    { "yosemite1500", "Declasse Yosemite 1500" },
    { "contender", "Karin Contender" },
    { "caracara4x4", "Vapid Caracara 4x4" },
    { "montagnepu", "Vapid Montagne Pickup" },
    { "reclaimer", "Vapid Reclaimer" },
    { "riata", "Vapid Riata" },
    { "sandking_4dr", "Vapid Sandking XL" },
    { "sandkingxt", "Vapid Sandking XT" },
};

static const vehicle_entry g_vehicles_offroad[] =
{
    { "dominatorbu", "'67 Vapid Dominator Buggy" },
    { "bandito", "'77 BF Bandito" },
    { "wastelander", "HVY Wastelander" },
    { "blast", "Mer-Can Blast" },
    { "outlaw", "Mer-Can Outlaw" },
    { "marshall", "Vapid Marshall" },
};

static const vehicle_entry g_vehicles_vans[] =
{
    { "youga2", "'74 Bravado Youga" },
    { "journey", "'78 Osprey Journey" },
    { "yougaxl", "'79 Bravado Youga XL" },
    { "moocher", "'83 Willard Moocher" },
    { "trotter", "'95 Willard Trotter" },
    { "burrito", "'98 Declasse Burrito" },
    { "spritz", "Benefactor Spritz" },
    { "minivan", "Bravado Sojourn" },
    { "boxville", "Brute Boxville" },
    { "vivanite", "Karin Vivanite" },
    { "rumpo", "Vapid Rumpo" },
    { "shifter", "Vapid Shifter" },
    { "shuttle", "Vapid Shuttle" },
    { "speedo", "Vapid Speedo" },
};

static const vehicle_entry g_vehicles_bikes[] =
{
    { "enduro", "'72 Dinka Enduro" },
    { "cliffhanger", "'72 Western Cliffhanger" },
    { "fcr", "bermacht FCR 1000" },
    { "aphid", "Bravado Aphid" },
    { "erode", "Del Perro Erode" },
    { "scorcher", "Del Perro Scorcher" },
    { "double", "Dinka Double-T" },
    { "verus", "Dinka Verus" },
    { "tribike", "Endurex Aerobike" },
    { "avarus", "LCC Avarus" },
    { "mobility", "Maibatsu Boomazoom" },
    { "manchez", "Maibatsu Manchez" },
    { "sanchez", "Maibatsu Sanchez" },
    { "carbonrs", "Nagasaki Carbon RS" },
    { "nimbe", "Nagasaki Nimbe" },
    { "sfb1000", "Nagasaki SFB 1000" },
    { "blazer4", "Nagasaki Street Blazer" },
    { "alvinov1", "Principe Alvino V1" },
    { "esskey", "Principe Esskey" },
    { "lectro", "Principe Lectro" },
    { "eboost", "Shift-E FAN-E" },
    { "ragno", "Taci Ragno" },
    { "bmx", "Tuff BMX" },
    { "cruiser", "Walter Cruiser" },
    { "crusher", "Walter Crusher" },
    { "lombike", "Walter Lombike" },
    { "nightblade2", "Western Nightblade" },
    { "sovereign107", "Western Sovereign 107" },
    { "zombieb", "Western Zombie Bobber" },
};

static const vehicle_entry g_vehicles_watercraft[] =
{
    { "blade500", "Blade 500" },
    { "dibnah", "Calder Dibnah" },
    { "marquis", "Calder Marquis" },
    { "shasa", "Calder Shasa" },
    { "torlan", "Calder Torlan" },
    { "yakuruna", "Calder Yakuruna" },
    { "clarion", "Clarion" },
    { "kayak", "Crest Kayak" },
    { "dinghy", "Dingus Como" },
    { "nepa", "Dingus Nepa" },
    { "flatdeck", "Hulls Flatdeck" },
    { "pontoon", "Hulls Pontoon" },
    { "seaenchantr", "Hulls Sea Enchantress" },
    { "skivvy", "Lure Predator L20S" },
    { "tao", "Nagasaki Tao" },
    { "cretacean", "Rugger Cretacean" },
    { "fortune", "Rugger Fortune" },
    { "hemming", "Rugger Hemming" },
    { "rhode", "Rugger Rhode" },
    { "azure", "Seashark Azure" },
    { "hydroblast", "Seashark Hydroblast" },
    { "sedna", "Seashark Sedna" },
    { "squalo", "Shitzu Squalo" },
    { "speeder700gt", "Speeder 700 GT" },
};

static const vehicle_entry g_vehicles_aircraft[] =
{
    { "jet2", "Bottcher 015A" },
    { "jet", "Bottcher 020" },
    { "duster", "Bottcher Duster" },
    { "maverick", "Buckingham Maverick" },
    { "shamal", "Buckingham Shamal" },
    { "svolito", "Buckingham SuperVolito" },
    { "swift", "Buckingham Swift" },
    { "volatus", "Buckingham Volatus" },
    { "crake", "Decker Crake" },
    { "duster2", "Lapwing 300-H" },
    { "mallard", "Lapwing Mallard" },
    { "mammatus", "Lapwing Mammatus" },
    { "nimbus", "Lapwing Nimbus" },
    { "216cstream", "Lapwing Streamer 216-C" },
    { "dodo", "Mammoth Dodo" },
    { "seasparrow", "Nagasaki Sea Sparrow" },
};

static const vehicle_entry g_vehicles_emergency[] =
{
    { "stockade", "'99 Interstate Stockade" },
    { "riot", "Brute Police Riot" },
    { "ambulance", "Declasse Ambulance" },
    { "coastguard", "Dingus Garda" },
    { "brigade", "Hauners Brigade" },
    { "ambulance2", "Interstate Ambulance" },
    { "firetruk2", "MTL Pumper" },
};

static const vehicle_entry g_vehicles_military[] =
{
    { "patriot3", "'92 Mammoth Patriot" },
    { "buzzard", "Bottcher Buzzard" },
    { "valkyrie", "Buckingham Valkyrie" },
    { "apc", "Hauners APC" },
    { "cargobob", "Hauners Cargobob" },
    { "lazer", "Hauners P-996 LAZER" },
    { "rhino", "Hauners Rhino Tank" },
    { "ridgway", "Hauners Ridgway" },
};

static const vehicle_entry g_vehicles_trucks[] =
{
    { "phantom3", "'81 JoBuilt Phantom Custom" },
    { "benson", "'97 Interstate Benson" },
    { "biff", "Cartright Biff" },
    { "hauler", "Cartright Hauler" },
    { "tiptruck", "Declasse D7700" },
    { "mb210", "JoBuilt MB2-10" },
    { "rubble", "JoBuilt Rubble" },
    { "iota", "Maibatsu Iota" },
    { "mule", "Maibatsu Mule" },
    { "packer", "MTL Packer" },
    { "guardiantx2", "Vapid Guardian TX2" },
};

static const vehicle_entry g_vehicles_utility[] =
{
    { "golfcarthotrod", "'32 Vapid Golfer" },
    { "towtruck", "'80 Interstate Yankee" },
    { "caddy2", "'82 Maibatsu Caddy" },
    { "ripley", "Brute Ripley" },
    { "taco", "Brute Taco Van" },
    { "airtug", "HVY Airtug" },
    { "forklift", "Lifta" },
    { "caddy", "Maibatsu Caddy" },
    { "telehandler", "TH42 Telehandler" },
};

static const vehicle_entry g_vehicles_industrial[] =
{
    { "tractor2", "'99 Jack Sheepe Fieldmaster" },
    { "excavator", "B3000 Excavator" },
    { "dump", "Dump" },
    { "bulldozer", "HVY Bulldozer" },
    { "crane", "MTL CR5013" },
    { "furrowtc235", "Stanley Furrow TC 2350" },
};

static const vehicle_entry g_vehicles_transport[] =
{
    { "seacab", "Hulls Seacab" },
    { "airbus", "Whiffler Airport Bus" },
    { "bus2", "Whiffler Bus" },
    { "coach", "Whiffler Dashound" },
};

static const vehicle_category g_vehicle_categories[] =
{
    { "SUPER", "Super", g_vehicles_super, 9 },
    { "SPORTS", "Sports", g_vehicles_sports, 12 },
    { "COUPE", "Coupe", g_vehicles_coupe, 18 },
    { "MUSCLE", "Muscle", g_vehicles_muscle, 23 },
    { "SEDAN", "Sedan", g_vehicles_sedan, 28 },
    { "SUV", "SUV", g_vehicles_suv, 22 },
    { "PICKUP", "Pickup", g_vehicles_pickup, 17 },
    { "OFF ROAD", "Off road", g_vehicles_offroad, 6 },
    { "VANS", "Vans", g_vehicles_vans, 14 },
    { "BIKES", "Bikes", g_vehicles_bikes, 29 },
    { "WATERCRAFT", "Watercraft", g_vehicles_watercraft, 24 },
    { "AIRCRAFT", "Aircraft", g_vehicles_aircraft, 16 },
    { "EMERGENCY", "Emergency", g_vehicles_emergency, 7 },
    { "MILITARY", "Military", g_vehicles_military, 8 },
    { "TRUCKS", "Trucks", g_vehicles_trucks, 11 },
    { "UTILITY", "Utility", g_vehicles_utility, 9 },
    { "INDUSTRIAL", "Industrial", g_vehicles_industrial, 6 },
    { "TRANSPORT", "Transport", g_vehicles_transport, 4 },
};

static const int32_t g_vehicle_category_count = 18;