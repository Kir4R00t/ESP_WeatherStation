#pragma once

// Relative days and departure times keep these fixtures usable offline.
namespace mock {
constexpr char conditions[] = "Pochmurno";
constexpr char weather[] = R"json({
  "source":"mock","location":"Gdynia","temperatureC":12,"conditions":"Pochmurno",
  "forecast":[
    {"dayOffset":0,"lowC":8,"highC":13,"conditions":"Pochmurno"},
    {"dayOffset":1,"lowC":7,"highC":14,"conditions":"Przejaśnienia"},
    {"dayOffset":2,"lowC":9,"highC":15,"conditions":"Słonecznie"},
    {"dayOffset":3,"lowC":8,"highC":12,"conditions":"Deszcz"},
    {"dayOffset":4,"lowC":6,"highC":11,"conditions":"Przelotny deszcz"},
    {"dayOffset":5,"lowC":7,"highC":13,"conditions":"Pochmurno"},
    {"dayOffset":6,"lowC":8,"highC":14,"conditions":"Przejaśnienia"}
  ]})json";

constexpr char solar[] = R"json({
  "source":"mock","provider":"FoxESS","powerKw":2.48,"energyTodayKwh":9.7,
  "energyTotalKwh":4821.6
})json";

constexpr char transit[] = R"json({
  "source":"mock","provider":"ZKM Gdynia","stop":"Dworzec Główny",
  "departures":[
    {"line":"128","destination":"Oksywie Dolne","inMinutes":3},
    {"line":"133","destination":"Płyta Redłowska","inMinutes":8},
    {"line":"150","destination":"Oksywie Górne","inMinutes":14}
  ]})json";
}
