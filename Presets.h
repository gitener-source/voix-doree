#pragma once
#include <vector>

namespace voixdoree
{
struct PV { const char* id; float v; };
struct FactoryPreset { const char* name; std::vector<PV> v; };

// Valeurs : % pour les effets, dB pour les gains/seuils, Hz pour les frequences.
// compMode: 0 FET, 1 OPTO, 2 SMART | revType: 0 HALL, 1 PLATE, 2 ROOM
// dlyTime: 0 1/4, 1 1/8, 2 1/16, 3 1/2, 4 1/8 D, 5 1/4 D | scale: 0 Major, 1 Minor, 2 Chromatic
inline const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> p = {
    { "Init (a zero)", {} },
    { "Voix Claire", { {"lowCutFreq",90},{"eqMid",2},{"eqAir",4},{"compAmt",25},{"dsThresh",-18},{"revType",2},{"revAmt",12} } },
    { "Voix Chaude", { {"eqLow",3},{"eqMid",-1},{"eqAir",1},{"warmth",4},{"darkVoice",-3},{"compMode",1},{"compAmt",30},{"revType",1},{"revAmt",18} } },
    { "Voix Sombre", { {"darkVoice",-10},{"eqLow",4},{"eqAir",-2},{"warmth",3},{"compAmt",30},{"revType",0},{"revAmt",18} } },
    { "Voix Rap Punch", { {"compMode",0},{"compAmt",55},{"parallel",-18},{"eqLow",2},{"eqMid",3},{"eqAir",3},{"fxDrive",8},{"dsThresh",-20},{"gate",-55},{"dlySlap",1},{"dlyAmt",15},{"revType",2},{"revAmt",8} } },
    { "Voix Pop Brillante", { {"eqMid",2},{"eqAir",7},{"compAmt",40},{"parallel",-24},{"dsThresh",-22},{"fxDoubler",25},{"fxChorus",15},{"revType",1},{"revAmt",25},{"dlyTime",1},{"dlyAmt",15} } },
    { "Voix Telephone", { {"fxPhone",100},{"fxDrive",10},{"compAmt",30} } },
    { "Voix Large avec Echo", { {"fxDoubler",40},{"fxChorus",25},{"compAmt",25},{"revType",0},{"revAmt",40},{"dlyAmt",35},{"dlyFb",40} } },
    { "Voix Slap Vintage", { {"dlySlap",1},{"dlyAmt",35},{"warmth",5},{"eqAir",-2},{"compMode",0},{"compAmt",35},{"fxDrive",5},{"darkVoice",-3},{"revType",2},{"revAmt",10} } },
    { "Voix Tunee", { {"tuneOn",1},{"tuneSpeed",12},{"scale",0},{"compAmt",30},{"eqAir",3},{"revType",1},{"revAmt",15} } },
    { "Voix Murmure", { {"compMode",1},{"compAmt",55},{"parallel",-15},{"eqAir",5},{"warmth",2},{"fxDoubler",15},{"revType",2},{"revAmt",12},{"outGain",3} } },
    { "Femme - Douce et Naturelle", { {"lowCutFreq",110},{"eqMid",1},{"eqAir",3},{"compMode",1},{"compAmt",20},{"dsThresh",-16},{"revType",1},{"revAmt",18} } },
    { "Femme - Pop Brillante", { {"lowCutFreq",120},{"eqMid",2},{"eqAir",7},{"compAmt",40},{"parallel",-22},{"dsThresh",-22},{"dsFreq",8500},{"fxDoubler",30},{"fxChorus",15},{"revType",1},{"revAmt",28},{"dlyTime",1},{"dlyAmt",15} } },
    { "Femme - Soul Chaude", { {"lowCutFreq",100},{"eqLow",2},{"eqMid",-1},{"eqAir",2},{"warmth",4},{"compMode",1},{"compAmt",30},{"revType",0},{"revAmt",30},{"dlyAmt",12} } },
    { "Femme - Aerienne et Magique", { {"lowCutFreq",140},{"compMode",1},{"compAmt",25},{"parallel",-28},{"dsThresh",-14.16f},{"dsFreq",8748},{"eqAir",6},{"fxDrive",12},{"fxChorus",30},{"fxDoubler",40},
                                       {"tuneSpeed",20},{"revType",0},{"revAmt",40},{"revLow",200},{"revHigh",9000},{"dlyTime",0},{"dlyPing",1},{"dlyAmt",25},{"dlyFb",40},{"dlyLow",300},{"dlyHigh",7000} } },
    { "Homme - Grave et Chaud", { {"lowCutFreq",70},{"eqLow",4},{"eqMid",-1},{"eqAir",2},{"warmth",4},{"darkVoice",-2},{"compMode",1},{"compAmt",30},{"revType",1},{"revAmt",15} } },
    { "Homme - Rap Puissant", { {"compMode",0},{"compAmt",60},{"parallel",-16},{"eqLow",3},{"eqMid",3},{"eqAir",3},{"fxDrive",10},{"dsThresh",-20},{"gate",-55},{"fxDoubler",20},{"dlySlap",1},{"dlyAmt",15},{"revType",2},{"revAmt",8} } },
    { "Homme - Pop Clair", { {"lowCutFreq",90},{"eqLow",-1},{"eqMid",2},{"eqAir",5},{"compAmt",35},{"parallel",-24},{"dsThresh",-20},{"fxDoubler",20},{"revType",1},{"revAmt",20},{"dlyTime",1},{"dlyAmt",12} } },
    { "Homme - Crooner Velours", { {"eqLow",3},{"eqMid",-2},{"eqAir",1},{"warmth",6},{"darkVoice",-3},{"compMode",1},{"compAmt",35},{"revType",0},{"revAmt",28},{"dlySlap",1},{"dlyAmt",15} } },
    { "Femme - Tres Naturelle", { {"lowCutFreq",100},{"compMode",1},{"compAmt",12},{"eqAir",1},{"dsThresh",-14},{"revType",2},{"revAmt",8} } },
    { "Femme - Murmure Intime", { {"compMode",1},{"compAmt",50},{"parallel",-16},{"eqAir",5},{"warmth",2},{"dsThresh",-20},{"gate",-65},{"revType",2},{"revAmt",10},{"outGain",3} } },
    { "Femme - Cristalline", { {"lowCutFreq",150},{"eqLow",-2},{"eqMid",2},{"eqAir",9},{"compAmt",30},{"dsThresh",-24},{"dsFreq",9000},{"fxChorus",20},{"revType",1},{"revAmt",35},{"revHigh",14000},{"dlyAmt",15} } },
    { "Impressionnante - Epique", { {"eqLow",3},{"eqAir",5},{"compAmt",45},{"parallel",-20},{"fxDoubler",50},{"fxChorus",25},{"revType",0},{"revAmt",55},{"dlyTime",5},{"dlyAmt",30},{"dlyFb",45} } },
    { "Impressionnante - Geante Cinema", { {"shift",-4},{"pitchMix",40},{"darkVoice",-4},{"eqLow",4},{"compAmt",40},{"fxDoubler",45},{"revType",0},{"revAmt",50},{"dlyAmt",20} } },
    { "Impressionnante - Puissance Rock", { {"compMode",0},{"compAmt",55},{"parallel",-14},{"eqMid",3},{"eqAir",3},{"fxDrive",18},{"fxDoubler",35},{"warmth",4},{"dsThresh",-20},{"revType",1},{"revAmt",15},{"dlyTime",1},{"dlyAmt",15} } },
    { "Impressionnante - Divine", { {"eqAir",8},{"compAmt",30},{"fxChorus",30},{"fxDoubler",50},{"revType",0},{"revAmt",65},{"revHigh",12000},{"dlyTime",5},{"dlyAmt",30},{"dlyFb",50} } },
    { "Chant - Radio FM", { {"compMode",0},{"compAmt",60},{"parallel",-14},{"eqLow",2},{"eqMid",2},{"eqAir",4},{"fxDrive",6},{"dsThresh",-20},{"revType",1},{"revAmt",12} } },
    { "Chant - Gospel", { {"warmth",3},{"eqLow",2},{"eqAir",3},{"compMode",1},{"compAmt",30},{"fxDoubler",30},{"fxChorus",15},{"revType",0},{"revAmt",45} } },
    { "Chant - Jazz Club", { {"warmth",5},{"darkVoice",-3},{"eqAir",-1},{"compMode",1},{"compAmt",25},{"revType",2},{"revAmt",30},{"dlySlap",1},{"dlyAmt",12} } },
    { "Chant - Opera", { {"lowCutFreq",100},{"eqAir",3},{"compAmt",15},{"revType",0},{"revAmt",60},{"revLow",150},{"fxChorus",10} } },
    { "Chant - Folk Acoustique", { {"warmth",3},{"eqLow",1},{"eqAir",2},{"compMode",1},{"compAmt",20},{"revType",2},{"revAmt",22},{"dlyTime",1},{"dlyAmt",10} } },
    { "Chant - Annees 80", { {"eqMid",1},{"eqAir",6},{"compAmt",40},{"fxChorus",50},{"fxFlanger",15},{"fxDoubler",30},{"revType",0},{"revAmt",45},{"revHigh",7000},{"dlyTime",1},{"dlyAmt",25},{"dlyFb",35} } },
    { "Parole - Podcast Chaleureux", { {"lowCutFreq",90},{"eqLow",3},{"eqMid",1},{"eqAir",2},{"warmth",3},{"compMode",0},{"compAmt",45},{"parallel",-22},{"dsThresh",-22},{"gate",-60} } },
    { "Parole - Narration de Film", { {"lowCutFreq",80},{"eqLow",3},{"darkVoice",-2},{"warmth",3},{"compMode",1},{"compAmt",35},{"dsThresh",-20},{"revType",0},{"revAmt",12} } },
    { "Parole - Conte pour Enfants", { {"eqMid",1},{"eqAir",4},{"warmth",2},{"compMode",1},{"compAmt",25},{"revType",1},{"revAmt",15},{"fxChorus",10} } },
    { "Parole - Annonce de Gare", { {"fxPhone",45},{"compMode",0},{"compAmt",40},{"eqMid",3},{"revType",0},{"revAmt",35},{"revLow",300},{"dlyTime",1},{"dlyAmt",10} } },
    { "Effet - Voix de Robot", { {"tuneOn",1},{"tuneSpeed",1},{"scale",0},{"fxChorus",30},{"fxFlanger",40},{"fxPhone",20},{"fxDrive",10},{"compAmt",40} } },
    { "Effet - Voix de Fantome", { {"shift",-3},{"pitchMix",50},{"darkVoice",-4},{"eqAir",-3},{"fxChorus",40},{"fxFlanger",20},{"revType",0},{"revAmt",60},{"revLow",300},{"dlyTime",5},{"dlyAmt",40},{"dlyFb",55} } },
    { "Effet - Sous l'Eau", { {"darkVoice",-18},{"eqAir",-6},{"fxPhone",25},{"fxChorus",60},{"fxFlanger",30},{"revType",1},{"revAmt",40},{"revHigh",3000} } },
    { "Effet - Voix de Geant", { {"shift",-8},{"darkVoice",-4},{"eqLow",5},{"fxDrive",10},{"compAmt",30},{"revType",0},{"revAmt",25} } },
    { "Effet - Voix de Lutin", { {"shift",7},{"eqAir",5},{"fxChorus",20},{"compAmt",20},{"revType",2},{"revAmt",15},{"dlyAmt",10} } },
    { "Effet - Harmonie Magique", { {"shift",7},{"pitchMix",40},{"eqAir",5},{"fxChorus",35},{"fxDoubler",40},{"revType",0},{"revAmt",55},{"dlyTime",1},{"dlyAmt",25},{"dlyFb",45} } },
    { "Atelier - Visite d'Atelier", { {"lowCutFreq",90},{"eqAir",3},{"compMode",1},{"compAmt",25},{"dsThresh",-18},{"revType",0},{"revAmt",30} } },
    };
    return p;
}
} // namespace voixdoree
