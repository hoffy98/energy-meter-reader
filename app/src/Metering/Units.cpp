/**
 * @file Units.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-11
 */
#include "Units.h"

#include <cstring>

namespace Metering
{

struct UnitSi
{
    Unit unit;
    const char* si;
};

// clang-format off
static const UnitSi kUnitSi[] = {
    // --- Time ---
    { Unit::None,                            ""             },
    { Unit::Year,                            "a"            },
    { Unit::Month,                           "mo"           },
    { Unit::Week,                            "wk"           },
    { Unit::Day,                             "d"            },
    { Unit::Hour,                            "h"            },
    { Unit::Minute,                          "min"          },
    { Unit::Second,                          "s"            },
    // --- Angle / Temperature ---
    { Unit::PhaseAngleDegree,                "deg"          },
    { Unit::Temperature,                     "degC"         },
    { Unit::LocalCurrency,                   "currency"     },
    // --- Mechanics ---
    { Unit::Length,                          "m"            },
    { Unit::Speed,                           "m/s"          },
    { Unit::VolumeCubicMeter,                "m3"           },
    { Unit::CorrectedVolume,                 "m3"           },
    { Unit::VolumeFluxHour,                  "m3/h"         },
    { Unit::CorrectedVolumeFluxHour,         "m3/h"         },
    { Unit::VolumeFluxDay,                   "m3/d"         },
    { Unit::CorrectedVolumeFluxDay,          "m3/d"         },
    { Unit::VolumeLiter,                     "l"            },
    { Unit::MassKg,                          "kg"           },
    { Unit::Force,                           "N"            },
    { Unit::Energy,                          "J"            },
    { Unit::PressurePascal,                  "Pa"           },
    { Unit::PressureBar,                     "bar"          },
    { Unit::EnergyJoule,                     "J"            },
    { Unit::ThermalPower,                    "W"            },
    // --- Electrical ---
    { Unit::ActivePower,                     "W"            },
    { Unit::ApparentPower,                   "VA"           },
    { Unit::ReactivePower,                   "var"          },
    { Unit::ActiveEnergy,                    "Wh"           },
    { Unit::ApparentEnergy,                  "VAh"          },
    { Unit::ReactiveEnergy,                  "varh"         },
    { Unit::Current,                         "A"            },
    { Unit::ElectricalCharge,                "C"            },
    { Unit::Voltage,                         "V"            },
    { Unit::ElectricalFieldStrength,         "V/m"          },
    { Unit::Capacity,                        "F"            },
    { Unit::Resistance,                      "ohm"          },
    { Unit::Resistivity,                     "ohm*m"        },
    { Unit::MagneticFlux,                    "Wb"           },
    { Unit::Induction,                       "T"            },
    { Unit::Magnetic,                        "A/m"          },
    { Unit::Inductivity,                     "H"            },
    { Unit::Frequency,                       "Hz"           },
    // --- Meter constants ---
    { Unit::Active,                          "1/Wh"         },
    { Unit::Reactive,                        "1/varh"       },
    { Unit::Apparent,                        "1/VAh"        },
    { Unit::V260,                            "V2h"          },
    { Unit::A260,                            "A2h"          },
    // --- Other SI ---
    { Unit::MassKgPerSecond,                 "kg/s"         },
    { Unit::Conductance,                     "S"            },
    { Unit::Kelvin,                          "K"            },
    { Unit::RU2h,                            "1/(V2h)"      },
    { Unit::RI2h,                            "1/(A2h)"      },
    { Unit::CubicMeterRV,                    "1/m3"         },
    { Unit::Percentage,                      "%"            },
    { Unit::AmpereHour,                      "Ah"           },
    { Unit::EnergyPerVolume,                 "Wh/m3"        },
    { Unit::Wobbe,                           "J/m3"         },
    { Unit::MolePercent,                     "mol%"         },
    { Unit::MassDensity,                     "g/m3"         },
    { Unit::PascalSecond,                    "Pa*s"         },
    { Unit::JouleKilogram,                   "J/kg"         },
    { Unit::PressureGramPerSquareCentimeter, "g/cm2"        },
    { Unit::PressureAtmosphere,              "atm"          },
    { Unit::SignalStrengthMilliWatt,         "dBm"          },
    { Unit::SignalStrengthMicroVolt,         "dBuV"         },
    { Unit::dB,                              "dB"           },
    // --- Imperial ---
    { Unit::Inch,                            "in"           },
    { Unit::Foot,                            "ft"           },
    { Unit::Pound,                           "lb"           },
    { Unit::Fahrenheit,                      "degF"         },
    { Unit::Rankine,                         "degR"         },
    { Unit::SquareInch,                      "in2"          },
    { Unit::SquareFoot,                      "ft2"          },
    { Unit::Acre,                            "ac"           },
    { Unit::CubicInch,                       "in3"          },
    { Unit::CubicFoot,                       "ft3"          },
    { Unit::AcreFoot,                        "ac*ft"        },
    { Unit::GallonImperial,                  "gal(imp)"     },
    { Unit::GallonUS,                        "gal(US)"      },
    { Unit::PoundForce,                      "lbf"          },
    { Unit::PoundForcePerSquareInch,         "psi"          },
    { Unit::PoundPerCubicFoot,               "lb/ft3"       },
    { Unit::PoundPerFootSecond,              "lb/(ft*s)"    },
    { Unit::SquareFootPerSecond,             "ft2/s"        },
    { Unit::BritishThermalUnit,              "BTU"          },
    { Unit::ThermEU,                         "thm(EU)"      },
    { Unit::ThermUS,                         "thm(US)"      },
    { Unit::BritishThermalUnitPerPound,      "BTU/lb"       },
    { Unit::BritishThermalUnitPerCubicFoot,  "BTU/ft3"      },
    { Unit::CubicFeet,                       "ft3"          },
    { Unit::FootPerSecond,                   "ft/s"         },
    { Unit::CubicFootPerSecond,              "ft3/s"        },
    { Unit::CubicFootPerMin,                 "ft3/min"      },
    { Unit::CubicFootPerHour,                "ft3/h"        },
    { Unit::CubicFootPerDay,                 "ft3/d"        },
    { Unit::AcreFootPerSecond,               "ac*ft/s"      },
    { Unit::AcreFootPerMin,                  "ac*ft/min"    },
    { Unit::AcreFootPerHour,                 "ac*ft/h"      },
    { Unit::AcreFootPerDay,                  "ac*ft/d"      },
    { Unit::ImperialGallon,                  "gal(imp)"     },
    { Unit::ImperialGallonPerSecond,         "gal(imp)/s"   },
    { Unit::ImperialGallonPerMin,            "gal(imp)/min" },
    { Unit::ImperialGallonPerHour,           "gal(imp)/h"   },
    { Unit::ImperialGallonPerDay,            "gal(imp)/d"   },
    { Unit::USGallon,                        "gal(US)"      },
    { Unit::USGallonPerSecond,               "gal(US)/s"    },
    { Unit::USGallonPerMin,                  "gal(US)/min"  },
    { Unit::USGallonPerHour,                 "gal(US)/h"    },
    { Unit::USGallonPerDay,                  "gal(US)/d"    },
    { Unit::BritishThermalUnitPerSecond,     "BTU/s"        },
    { Unit::BritishThermalUnitPerMinute,     "BTU/min"      },
    { Unit::BritishThermalUnitPerHour,       "BTU/h"        },
    { Unit::BritishThermalUnitPerDay,        "BTU/d"        },
    // --- Catch-all ---
    { Unit::OtherUnit,                       ""             },
    { Unit::NoUnit,                          ""             },
};
// clang-format on

int GetSiUnitDescription(Unit unit, char* outStr, size_t outStrSize)
{
    for (size_t i = 0; i < sizeof(kUnitSi) / sizeof(kUnitSi[0]); ++i)
    {
        if (kUnitSi[i].unit == unit)
        {
            strncpy(outStr, kUnitSi[i].si, outStrSize - 1);
            outStr[outStrSize - 1] = '\0';
            return 0;
        }
    }
    return -ENOENT;
}

} // namespace Metering