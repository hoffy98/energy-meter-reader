/**
 * @file Units.h
 * @author hoffy98
 * @brief
 * @date 2026-05-11
 */
#pragma once

#include <cerrno>
#include <cstddef>
#include <cstdint>

namespace Metering
{

// Unit describes available COSEM unit types.
enum class Unit : uint8_t
{
    None = 0,                // No unit is used.
    Year = 1,                // Unit is year.
    Month,                   // Unit is month.
    Week,                    // Unit is week.
    Day,                     // Unit is day.
    Hour,                    // Unit is hour.
    Minute,                  // Unit is minute.
    Second,                  // Unit is second.
    PhaseAngleDegree,        // Unit is phase angle degree rad*180/p
    Temperature,             // Unit is temperature T degree centigrade
    LocalCurrency,           // Local currency is used as unit.
    Length,                  // Length l meter m is used as an unit.
    Speed,                   // Unit is Speed v m/s.
    VolumeCubicMeter,        // Unit is Volume V m3.
    CorrectedVolume,         // Unit is Corrected volume m3.
    VolumeFluxHour,          // Unit is Volume flux m3/60*60s.
    CorrectedVolumeFluxHour, // Unit is Corrected volume flux m3/60*60s.
    VolumeFluxDay,           // Unit is Volume flux m3/24*60*60s.
    CorrectedVolumeFluxDay,  // Unit is Corrected volume flux m3/24*60*60s.
    VolumeLiter,             // Unit is Volume 10-3 m3.
    MassKg,                  // Unit is Mass m kilogram kg.
    Force,                   // Unit is Force F newton N.
    Energy,                  // Unit is Energy newtonmeter J = Nm = Ws.
    PressurePascal,          // Unit is Pressure p pascal N/m2.
    PressureBar,             // Unit is Pressure p bar 10-5 N/m2.
    EnergyJoule,             // Unit is Energy joule J = Nm = Ws.
    ThermalPower,            // Unit is Thermal power J/60*60s.
    ActivePower,             // Unit is Active power P watt W = J/s.
    ApparentPower,           // Unit is Apparent power S.
    ReactivePower,           // Unit is Reactive power Q.
    ActiveEnergy,            // Unit is Active energy W*60*60s.
    ApparentEnergy,          // Unit is Apparent energy VA*60*60s.
    ReactiveEnergy,          // Unit is Reactive energy var*60*60s.
    Current,                 // Unit is Current I ampere A.
    ElectricalCharge,        // Unit is Electrical charge Q coulomb C = As.
    Voltage,                 // Unit is Voltage.
    ElectricalFieldStrength, // Unit is Electrical field strength E V/m.
    Capacity,                // Unit is Capacity C farad C/V = As/V.
    Resistance,              // Unit is Resistance R ohm = V/A.
    Resistivity,             // Unit is Resistivity.
    MagneticFlux,            // Unit is Magnetic flux F weber Wb = Vs.
    Induction,               // Unit is Induction T tesla Wb/m2.
    Magnetic,                // Unit is Magnetic field strength H A/m.
    Inductivity,             // Unit is Inductivity L henry H = Wb/A.
    Frequency,               // Unit is Frequency f.
    Active,                  // Unit is Active energy meter constant 1/Wh.
    Reactive,                // Unit is Reactive energy meter constant.
    Apparent,                // Unit is Apparent energy meter constant.
    V260,                    // Unit is V260*60s.
    A260,                    // Unit is A260*60s.
    MassKgPerSecond,         // Unit is Mass flux kg/s.
    Conductance,             // Unit is Conductance siemens 1/ohm.
    Kelvin,                  // Temperature in Kelvin.
    RU2h, // 1/(V2h) RU2h , volt-squared hour meter constant or pulse value.
    RI2h, // 1/(A2h) RI2h , ampere-squared hour meter constant or pulse value.
    CubicMeterRV, // 1/m3 RV , meter constant or pulse value (volume).
    Percentage,   // Percentage
    // Ah ampere-hours
    AmpereHour,
    EnergyPerVolume = 60, // Wh/m3 energy per volume 3,6*103 J/m3.
    Wobbe           = 61, // J/m3 calorific value, wobbe.
    MolePercent = 62, // Mol % molar fraction of gas composition mole percent (Basic gas composition unit)
    MassDensity = 63, // g/m3 mass density, quantity of material.
    PascalSecond = 64, // The dynamic viscosity pascal second (Characteristic of gas stream).
    // NOTE The amount of energy per unit of mass of a // J/kg Specific energy
    // substance Joule / kilogram m2 . kg . s -2 / kg = m2 . s �2
    JouleKilogram = 65,
    PressureGramPerSquareCentimeter = 66, // Pressure, gram per square centimeter.
    PressureAtmosphere = 67,              // Pressure, atmosphere.
    SignalStrengthMilliWatt = 70, // Signal strength, dB milliwatt (e.g. of GSM radio systems).
    SignalStrengthMicroVolt = 71, // Signal strength, dB microvolt.
    dB = 72, // Logarithmic unit that expresses the ratio between two values of a physical quantity
    Inch                       = 128,     // Length in inches.
    Foot                       = 129,     // Foot (Length).
    Pound                      = 130,     // Pound (mass).
    Fahrenheit                 = 131,     // Fahrenheit
    Rankine                    = 132,     // Rankine
    SquareInch                 = 133,     // Square inch.
    SquareFoot                 = 134,     // Square foot.
    Acre                       = 135,     // Acre
    CubicInch                  = 136,     // Cubic inch.
    CubicFoot                  = 137,     // Cubic foot.
    AcreFoot                   = 138,     // Acre-foot.
    GallonImperial             = 139,     // Gallon (imperial).
    GallonUS                   = 140,     // Gallon (US).
    PoundForce                 = 141,     // Pound force.
    PoundForcePerSquareInch    = 142,     // Pound force per square inch
    PoundPerCubicFoot          = 143,     // Pound per cubic foot.
    PoundPerFootSecond         = 144,     // Pound per (foot second)
    SquareFootPerSecond        = 145,     // Square foot per second.
    BritishThermalUnit         = 146,     // British thermal unit.
    ThermEU                    = 147,     // Therm EU.
    ThermUS                    = 148,     // Therm US.
    BritishThermalUnitPerPound = 149,     // British thermal unit per pound.
    BritishThermalUnitPerCubicFoot = 150, // British thermal unit per cubic foot.
    CubicFeet                   = 151,    // Cubic feet.
    FootPerSecond               = 152,    // Foot per second.
    CubicFootPerSecond          = 153,    // Cubic foot per second.
    CubicFootPerMin             = 154,    // Cubic foot per min.
    CubicFootPerHour            = 155,    // Cubic foot per hour.
    CubicFootPerDay             = 156,    // Cubic foot per day
    AcreFootPerSecond           = 157,    // Acre foot per second.
    AcreFootPerMin              = 158,    // Acre foot per min.
    AcreFootPerHour             = 159,    // Acre foot per hour.
    AcreFootPerDay              = 160,    // Acre foot per day.
    ImperialGallon              = 161,    // Imperial gallon.
    ImperialGallonPerSecond     = 162,    // Imperial gallon per second.
    ImperialGallonPerMin        = 163,    // Imperial gallon per min.
    ImperialGallonPerHour       = 164,    // Imperial gallon per hour.
    ImperialGallonPerDay        = 165,    // Imperial gallon per day.
    USGallon                    = 166,    // US gallon.
    USGallonPerSecond           = 167,    // US gallon per second.
    USGallonPerMin              = 168,    // US gallon per min.
    USGallonPerHour             = 169,    // US gallon per hour.
    USGallonPerDay              = 170,    // US gallon per day.
    BritishThermalUnitPerSecond = 171,    // British thermal unit per second.
    BritishThermalUnitPerMinute = 172,    // British thermal unit per minute.
    BritishThermalUnitPerHour   = 173,    // British thermal unit per hour.
    BritishThermalUnitPerDay    = 174,    // British thermal unit per day.
    OtherUnit                   = 254,    // Other Unit is used.
    NoUnit                      = 255     // No Unit is used.
};

int GetSiUnitDescription(Unit unit, char* outStr, size_t outStrSize);

} // namespace Metering