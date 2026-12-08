#pragma once

#include <cstdint>

// entrances of named interiors from the 1.0.2.1 location lookup, english names from the text tables
struct place_entry
{
    const char* m_label;
    float m_x;
    float m_y;
    float m_z;
};

struct place_category
{
    const char* m_title;
    const char* m_label;
    const place_entry* m_entries;
    int32_t m_count;
};

static const place_entry g_places_food[] =
{
    { "Chacey's Counter", 1590.80f, 298.50f, 3.20f },
    { "Chang Thai & Sushi", -6702.46f, -120.64f, 8.51f },
    { "Grassrivers Center", -2667.70f, -4724.90f, 3.00f },
    { "Hank's Waffles", -6185.90f, 4518.20f, 14.90f },
    { "Jacob's Tavern", -1106.60f, 6478.30f, 30.70f },
    { "Kingpin Bowling", -6414.76f, 3215.65f, 5.50f },
    { "Milk King", 1630.63f, 302.92f, 3.20f },
    { "Pollo Diablo", 1640.57f, 286.55f, 3.20f },
    { "The High Life Hotel", 1963.64f, -270.38f, 8.10f },
    { "The Rusty Anchor", -2246.22f, -5274.10f, 4.10f },
};

static const place_entry g_places_shops[] =
{
    { "3rd Eye Psychic", -5609.02f, 6784.58f, 15.90f },
    { "Alpha Sports", 1587.26f, 240.43f, 17.74f },
    { "Barrage Gun Supply", -6421.26f, -6345.65f, 3.36f },
    { "Endzone", 1577.75f, 217.94f, 17.37f },
    { "Food Court", -193.10f, 3994.70f, 6.80f },
    { "Griffin Range", -2320.36f, 1240.46f, 6.40f },
    { "Killtelligence", -2785.90f, 7376.00f, 70.40f },
    { "Kingfishers Shack", -4509.90f, -4430.20f, 4.30f },
    { "Lost Mines Souvenirs", -6250.51f, -690.46f, 8.00f },
    { "McClane Ventilation", -2349.70f, -3426.30f, 9.10f },
    { "MID", 1630.53f, 225.47f, 16.90f },
    { "One Eyed Willie's", -1850.15f, 5649.42f, 28.67f },
    { "R. Willis Jr. Supplies", -3157.90f, 6956.80f, 139.90f },
    { "Tisha-Wocka Market", -2786.82f, 737.78f, 13.76f },
    { "Urban Legendz", -643.60f, 1174.57f, 4.39f },
    { "Versal Marine", 743.90f, -1771.00f, 3.00f },
    { "Vice City Oceanarium", 131.78f, -1599.06f, 4.71f },
};

static const place_entry g_places_homes[] =
{
    { "Big Day Motel", -2787.20f, 4519.99f, 24.24f },
    { "Cecilia's Mansion", -1417.30f, 3367.70f, 33.70f },
    { "Easy Inn", -6105.07f, 4371.62f, 16.98f },
    { "Fumigation House", -6561.70f, -46.80f, 7.90f },
    { "Grayson Motel", -4238.50f, 7337.77f, 51.92f },
    { "Hornback Farm", -5108.67f, -1790.99f, 7.88f },
    { "Kingfishers Trailer", -3494.45f, -4513.61f, 3.97f },
    { "Lake View Cabin", -2019.21f, 7045.94f, 41.80f },
    { "Manatee Motel", -3018.10f, -4118.74f, 2.90f },
    { "Private Residence", -773.90f, 1138.60f, 3.10f },
    { "Residential House", -2214.50f, -5454.20f, 3.60f },
    { "Starlet Motel", -5338.86f, 3504.67f, 67.00f },
    { "Sunlite Motel", 1914.70f, 415.46f, 7.72f },
    { "Sweetbay Inn", -6794.68f, 143.98f, 15.93f },
    { "Watson Bay Safehouse", -4582.70f, -2945.79f, 2.40f },
};

static const place_entry g_places_business[] =
{
    { "247", -1798.17f, 2701.85f, 18.90f },
    { "Alpha Gas Station", -793.71f, 2937.94f, 8.50f },
    { "Brooks Boatworks", -6561.35f, 4276.10f, 3.63f },
    { "Bunch Farms", -4003.50f, 5715.30f, 90.60f },
    { "Caminos Associates", -2591.60f, -3175.50f, 10.00f },
    { "Cellerica Center", -1294.60f, 2700.00f, 11.15f },
    { "Harrelson Building", -896.36f, 326.59f, 3.10f },
    { "Land of Plenty Farms", -2432.90f, 6480.75f, 176.33f },
    { "Mount Hailes Club", -1147.30f, 5338.39f, 35.48f },
    { "Redshaw's Store", -3153.32f, 6972.54f, 139.90f },
    { "Slator Towing Inc", -1439.96f, -1336.92f, 4.80f },
    { "Transport Security", -1858.70f, -981.00f, 4.90f },
    { "Tucker's Citrus Farms", -3756.32f, 2947.17f, 30.20f },
    { "Xero Gas Station", -3559.93f, 830.93f, 21.92f },
};

static const place_entry g_places_industrial[] =
{
    { "Abandoned Shed", -4005.60f, 8295.10f, 52.50f },
    { "Apollo Aggregates", -1843.22f, -2892.47f, 5.00f },
    { "Aqua Stadium", 597.19f, -1856.59f, 2.30f },
    { "August Lamar", -6852.58f, 113.64f, 12.24f },
    { "Avery Allen & Co.", -4403.19f, 5593.87f, 109.96f },
    { "Bayou", -1195.23f, -1715.05f, 4.61f },
    { "Boat House", -6002.80f, -2447.20f, 2.20f },
    { "Bridge Control", -1405.37f, 95.90f, 11.50f },
    { "Buddy's Auto Scrap", -2502.01f, 606.79f, 4.04f },
    { "Carter Mining Co.", -3875.36f, 8589.93f, 6.20f },
    { "Cpt. O'Malley Marina", -2390.39f, 3957.01f, 23.50f },
    { "Dam", -2898.82f, 6896.11f, 119.52f },
    { "Destroyed Warehouse", -3521.07f, -4502.15f, 2.93f },
    { "DTH Depot", -1848.30f, -1080.10f, 4.50f },
    { "Edin 99 Dollar Store", -1189.24f, 683.06f, 4.31f },
    { "Gellhorn Drive-In", -6536.82f, 3975.79f, 9.60f },
    { "H. R. Plastic Surgery", 1499.90f, 2148.27f, 6.32f },
    { "Highway Patrol", -2529.10f, 7934.00f, 25.10f },
    { "In House", -231.56f, 2025.32f, 3.46f },
    { "Kingfishers Dock", -3474.00f, -4553.01f, 3.01f },
    { "Leonida Customs", -7664.00f, 4673.20f, 6.20f },
    { "Lisandra's Clothing", -2592.89f, -3367.94f, 9.60f },
    { "Lockup", -1323.07f, -902.13f, 3.60f },
    { "M. Station Radar Base", -4931.64f, -2544.30f, 3.00f },
    { "Marina Building", -4946.13f, -3182.15f, 3.72f },
    { "Nova Auto Repair", -2485.60f, -3375.00f, 10.00f },
    { "Olsen Paper Co.", -6464.99f, 3107.32f, 5.06f },
    { "Pizza Pete", -596.45f, 654.15f, 3.28f },
    { "Port VC Terminal", 384.45f, -387.78f, 5.00f },
    { "Prince Minimarket", -1001.43f, 1358.93f, 5.27f },
    { "Sahara Arena", -355.33f, 424.09f, 3.68f },
    { "Slice City", 1792.09f, 737.00f, 4.33f },
    { "St. Vitus ICU", 947.04f, 2166.80f, 2.80f },
    { "St. Vitus Medical", 986.14f, 2153.08f, 3.90f },
    { "Stone Hills Sawmill", -3971.20f, 6858.90f, 101.80f },
    { "Store n' Bolt", -2919.32f, 4216.11f, 24.52f },
    { "Sunrise Motel", -947.42f, -930.32f, 3.20f },
    { "Superior Auto Parts", -1132.70f, 730.60f, 4.70f },
    { "The Grain of Truth", 1344.90f, 505.60f, 4.40f },
    { "VCIA Allied Air Hangar", -2056.06f, -482.43f, 5.82f },
    { "VCIA N. Terminal", -1999.30f, -562.40f, 5.00f },
    { "Vice Re:Designed", 1481.91f, 2164.33f, 5.62f },
    { "Walker Farm", -4711.43f, 4141.41f, 43.19f },
    { "Warehouse", 175.06f, -1649.29f, 3.80f },
    { "Waste Services", -2374.60f, 2514.80f, 11.10f },
    { "Wild Hog Airfield", -7241.46f, 3421.12f, 7.47f },
    { "Wildland Zoo", 379.32f, 425.05f, 4.69f },
    { "Willie's Service Center", -1425.06f, -550.36f, 3.40f },
    { "Wyman's Auto Salvage", -5982.31f, -177.12f, 3.62f },
};

static const place_entry g_places_government[] =
{
    { "Ambrosia Raceway Park", -2978.87f, 4638.67f, 25.71f },
    { "Dept. Of Corrections", -2775.38f, -2902.23f, 13.06f },
    { "H J Edwards Airport", -5918.50f, -2384.30f, 2.70f },
    { "Leonida State Prison", -4967.70f, 1738.08f, 27.00f },
    { "McKittrick Farm", -4042.10f, 4068.90f, 38.40f },
    { "Mile Zero Air Station", -7160.40f, -6921.73f, 4.10f },
    { "National Coast Guard", -7556.73f, 1984.61f, 2.90f },
    { "Recovery Center", -7542.36f, 2010.93f, 2.90f },
};

static const place_entry g_places_other[] =
{
    { "A&L Surf Mart", 1942.29f, 1310.78f, 4.77f },
    { "Abandoned Cabin", -3568.91f, -4086.47f, 2.87f },
    { "Ardler House", 1438.60f, 2111.10f, 5.00f },
    { "Badger R&D Office", -2647.49f, -6033.61f, 3.61f },
    { "Calypso Yacht", 1286.70f, -24.80f, 2.40f },
    { "Car Showroom", -1719.90f, 240.30f, -78.00f },
    { "Gabriella", -6500.62f, -4390.13f, 34.47f },
    { "Galina Opera House", -491.70f, 700.70f, 4.20f },
    { "Harper Apts", 1691.90f, 976.45f, 4.70f },
    { "Hickston Haul", -4273.30f, -353.00f, 12.30f },
    { "Hillside Winery House", -3866.96f, 5318.86f, 56.51f },
    { "Hoopla Construction", 1933.98f, 1709.29f, 5.40f },
    { "Lazaretto Cruise Ship", 340.50f, -289.50f, 37.90f },
    { "Legendary Jewelry", 1566.75f, 228.88f, 9.10f },
    { "Malibu Club", 1300.00f, 1600.00f, 300.00f },
    { "Nauticus Condos", -483.56f, 429.25f, 4.45f },
    { "New Avalon Apts", -649.80f, 1118.35f, 3.72f },
    { "NINE1NINE", -669.54f, 472.70f, 4.91f },
    { "Otaria", 352.45f, 1682.07f, 3.02f },
    { "Palmis Liquor", -1071.11f, 1271.57f, 5.10f },
    { "Park Apts", -1663.02f, -550.00f, 6.66f },
    { "Peacock Bay Condos", -1155.90f, -2003.30f, 7.00f },
    { "Pegassi Residences", 46.50f, -1057.82f, 13.70f },
    { "Podium Sports", 1619.66f, 212.91f, 11.08f },
    { "Shady Grove Mall", -791.75f, -253.30f, 3.00f },
    { "ShoreFront", 1621.80f, 231.17f, 10.78f },
    { "Sky Garage", -18.31f, -900.08f, 164.92f },
    { "Sunrise Autos", -1638.53f, -1787.65f, 5.58f },
    { "The Fitz-Gerald", 1889.58f, 1405.96f, 6.00f },
    { "Tropik Haze", -1216.20f, 84.00f, 1.20f },
    { "VCIA Manatee Parking", -2170.65f, -699.72f, 4.34f },
    { "Velvet Palm Motel", -1139.60f, -971.80f, 2.40f },
    { "Venus Fitness", 1599.93f, 365.84f, 4.30f },
    { "W. Thacker Manor", -1265.85f, 836.44f, 10.41f },
    { "Waste Water Plant", 728.01f, -1363.05f, 5.10f },
};

static const place_category g_place_categories[] =
{
    { "BARS AND FOOD", "Bars and food", g_places_food, 10 },
    { "SHOPS", "Shops", g_places_shops, 17 },
    { "HOMES AND MOTELS", "Homes and motels", g_places_homes, 15 },
    { "BUSINESSES", "Businesses", g_places_business, 14 },
    { "INDUSTRIAL", "Industrial", g_places_industrial, 49 },
    { "GOVERNMENT", "Government", g_places_government, 8 },
    { "OTHER PLACES", "Other places", g_places_other, 35 },
};

static const int32_t g_place_category_count = 7;