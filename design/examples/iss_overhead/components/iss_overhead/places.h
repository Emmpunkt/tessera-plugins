#pragma once
// What a person calls the place under the station: names of land and of water, each with a middle or a few, in degrees north
// and east. The names themselves are in translations/, under these keys.
#include <cstdint>

namespace esphome::iss_overhead::places {

struct Place { int8_t lat; int16_t lon; const char *key; };

constexpr Place LAND[] = {
    {50, -100, "canada"}, {50, -72, "canada"}, {52, -122, "canada"}, {38, -98, "usa"}, {40, -115, "usa"}, {37, -82, "usa"},
    {23, -102, "mexico"}, {13, -86, "central_america"}, {5, -73, "colombia"}, {7, -64, "venezuela"}, {-9, -76, "peru"},
    {-17, -65, "bolivia"}, {-8, -53, "brazil"}, {-6, -40, "brazil"}, {-20, -47, "brazil"}, {-34, -65, "argentina"},
    {-46, -70, "argentina"}, {-30, -71, "chile"}, {47, 2, "france"}, {40, -4, "spain"}, {53, -2, "britain"},
    {52, 5, "netherlands"}, {51, 10, "germany"}, {43, 13, "italy"}, {52, 20, "poland"}, {44, 21, "balkans"},
    {49, 32, "ukraine"}, {39, 34, "turkey"}, {33, 43, "middle_east"}, {24, 46, "arabia"}, {33, 54, "iran"}, {51, 45, "russia"},
    {52, 95, "siberia"}, {51, 115, "siberia"}, {48, 67, "kazakhstan"}, {41, 64, "central_asia"}, {32, 68, "pakistan"},
    {22, 78, "india"}, {14, 77, "india"}, {27, 80, "india"}, {24, 90, "bangladesh"}, {32, 88, "tibet"}, {40, 85, "china"},
    {32, 110, "china"}, {42, 118, "china"}, {47, 104, "mongolia"}, {16, 101, "thailand"}, {15, 107, "vietnam"},
    {2, 102, "malaysia"}, {0, 113, "indonesia"}, {-7, 110, "indonesia"}, {-2, 121, "indonesia"}, {12, 123, "philippines"},
    {-6, 143, "new_guinea"}, {36, 138, "japan"}, {36, 128, "korea"}, {-25, 134, "australia"}, {-23, 145, "australia"},
    {-28, 121, "australia"}, {-42, 172, "new_zealand"}, {24, 5, "sahara"}, {24, 20, "sahara"}, {20, -8, "sahara"},
    {27, 31, "egypt"}, {11, -4, "west_africa"}, {9, 8, "west_africa"}, {-1, 22, "central_africa"}, {7, 21, "central_africa"},
    {9, 40, "east_africa"}, {-4, 36, "east_africa"}, {15, 31, "east_africa"}, {-14, 22, "southern_africa"},
    {-28, 24, "southern_africa"}, {-17, 33, "southern_africa"}, {-19, 47, "madagascar"},
};
constexpr Place SEA[] = {
    {45, -40, "north_atlantic"}, {30, -45, "atlantic"}, {5, -30, "atlantic"}, {48, -18, "north_atlantic"}, {0, -5, "atlantic"},
    {25, -25, "atlantic"}, {-15, -15, "south_atlantic"}, {-35, -25, "south_atlantic"}, {-45, -45, "south_atlantic"},
    {-35, 5, "south_atlantic"}, {37, 4, "mediterranean"}, {35, 20, "mediterranean"}, {34, 30, "mediterranean"},
    {55, 3, "north_sea"}, {15, -75, "caribbean"}, {25, -91, "gulf"}, {15, 65, "arabian_sea"}, {15, 88, "bay_of_bengal"},
    {13, 114, "south_china_sea"}, {-10, 75, "indian_ocean"}, {-30, 60, "indian_ocean"}, {-30, 95, "indian_ocean"},
    {-5, 52, "indian_ocean"}, {-12, 105, "indian_ocean"}, {-45, 80, "indian_ocean"}, {-38, 160, "tasman_sea"},
    {40, 165, "north_pacific"}, {42, -165, "north_pacific"}, {40, -138, "north_pacific"}, {15, 145, "pacific"},
    {10, 175, "pacific"}, {10, -150, "pacific"}, {8, -115, "pacific"}, {-5, -90, "pacific"}, {-15, -170, "south_pacific"},
    {-20, -130, "south_pacific"}, {-30, -90, "south_pacific"}, {-45, -110, "south_pacific"}, {-45, -160, "south_pacific"},
    {-20, 165, "south_pacific"},
};

}  // namespace esphome::iss_overhead::places
