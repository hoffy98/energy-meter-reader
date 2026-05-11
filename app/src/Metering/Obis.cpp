/**
 * @file Obis.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-11
 */
#include "Obis.h"

#include <zephyr/sys/util.h>

#include <cstdio>
#include <cstring>

namespace Metering
{

struct ObisDescription
{
    Obis obis;
    const char* description;
};

// clang-format off
static const ObisDescription kObisDescriptions[] = {
    // 1. Active energy registers
    { { {1,  0,  1, 8, 0, 255} }, "Positive active energy (A+) total [kWh]" },
    { { {1,  0,  1, 8, 1, 255} }, "Positive active energy (A+) in tariff T1 [kWh]" },
    { { {1,  0,  1, 8, 2, 255} }, "Positive active energy (A+) in tariff T2 [kWh]" },
    { { {1,  0,  1, 8, 3, 255} }, "Positive active energy (A+) in tariff T3 [kWh]" },
    { { {1,  0,  1, 8, 4, 255} }, "Positive active energy (A+) in tariff T4 [kWh]" },
    { { {1,  0,  2, 8, 0, 255} }, "Negative active energy (A-) total [kWh]" },
    { { {1,  0,  2, 8, 1, 255} }, "Negative active energy (A-) in tariff T1 [kWh]" },
    { { {1,  0,  2, 8, 2, 255} }, "Negative active energy (A-) in tariff T2 [kWh]" },
    { { {1,  0,  2, 8, 3, 255} }, "Negative active energy (A-) in tariff T3 [kWh]" },
    { { {1,  0,  2, 8, 4, 255} }, "Negative active energy (A-) in tariff T4 [kWh]" },
    { { {1,  0, 15, 8, 0, 255} }, "Absolute active energy (A+) total [kWh]" },
    { { {1,  0, 15, 8, 1, 255} }, "Absolute active energy (A+) in tariff T1 [kWh]" },
    { { {1,  0, 15, 8, 2, 255} }, "Absolute active energy (A+) in tariff T2 [kWh]" },
    { { {1,  0, 15, 8, 3, 255} }, "Absolute active energy (A+) in tariff T3 [kWh]" },
    { { {1,  0, 15, 8, 4, 255} }, "Absolute active energy (A+) in tariff T4 [kWh]" },
    { { {1,  0, 16, 8, 0, 255} }, "Sum active energy without reverse blockade (A+ - A-) total [kWh]" },
    { { {1,  0, 16, 8, 1, 255} }, "Sum active energy without reverse blockade (A+ - A-) in tariff T1 [kWh]" },
    { { {1,  0, 16, 8, 2, 255} }, "Sum active energy without reverse blockade (A+ - A-) in tariff T2 [kWh]" },
    { { {1,  0, 16, 8, 3, 255} }, "Sum active energy without reverse blockade (A+ - A-) in tariff T3 [kWh]" },
    { { {1,  0, 16, 8, 4, 255} }, "Sum active energy without reverse blockade (A+ - A-) in tariff T4 [kWh]" },
    // 2. Reactive energy registers
    { { {1,  0,  3, 8, 0, 255} }, "Positive reactive energy (Q+) total [kvarh]" },
    { { {1,  0,  3, 8, 1, 255} }, "Positive reactive energy (Q+) in tariff T1 [kvarh]" },
    { { {1,  0,  3, 8, 2, 255} }, "Positive reactive energy (Q+) in tariff T2 [kvarh]" },
    { { {1,  0,  3, 8, 3, 255} }, "Positive reactive energy (Q+) in tariff T3 [kvarh]" },
    { { {1,  0,  3, 8, 4, 255} }, "Positive reactive energy (Q+) in tariff T4 [kvarh]" },
    { { {1,  0,  4, 8, 0, 255} }, "Negative reactive energy (Q-) total [kvarh]" },
    { { {1,  0,  4, 8, 1, 255} }, "Negative reactive energy (Q-) in tariff T1 [kvarh]" },
    { { {1,  0,  4, 8, 2, 255} }, "Negative reactive energy (Q-) in tariff T2 [kvarh]" },
    { { {1,  0,  4, 8, 3, 255} }, "Negative reactive energy (Q-) in tariff T3 [kvarh]" },
    { { {1,  0,  4, 8, 4, 255} }, "Negative reactive energy (Q-) in tariff T4 [kvarh]" },
    { { {1,  0,  5, 8, 0, 255} }, "Imported inductive reactive energy in 1-st quadrant (Q1) total [kvarh]" },
    { { {1,  0,  5, 8, 1, 255} }, "Imported inductive reactive energy in 1-st quadrant (Q1) in tariff T1 [kvarh]" },
    { { {1,  0,  5, 8, 2, 255} }, "Imported inductive reactive energy in 1-st quadrant (Q1) in tariff T2 [kvarh]" },
    { { {1,  0,  5, 8, 3, 255} }, "Imported inductive reactive energy in 1-st quadrant (Q1) in tariff T3 [kvarh]" },
    { { {1,  0,  5, 8, 4, 255} }, "Imported inductive reactive energy in 1-st quadrant (Q1) in tariff T4 [kvarh]" },
    { { {1,  0,  6, 8, 0, 255} }, "Imported capacitive reactive energy in 2-nd quadrant (Q2) total [kvarh]" },
    { { {1,  0,  6, 8, 1, 255} }, "Imported capacitive reactive energy in 2-nd quadr. (Q2) in tariff T1 [kvarh]" },
    { { {1,  0,  6, 8, 2, 255} }, "Imported capacitive reactive energy in 2-nd quadr. (Q2) in tariff T2 [kvarh]" },
    { { {1,  0,  6, 8, 3, 255} }, "Imported capacitive reactive energy in 2-nd quadr. (Q2) in tariff T3 [kvarh]" },
    { { {1,  0,  6, 8, 4, 255} }, "Imported capacitive reactive energy in 2-nd quadr. (Q2) in tariff T4 [kvarh]" },
    { { {1,  0,  7, 8, 0, 255} }, "Exported inductive reactive energy in 3-rd quadrant (Q3) total [kvarh]" },
    { { {1,  0,  7, 8, 1, 255} }, "Exported inductive reactive energy in 3-rd quadrant (Q3) in tariff T1 [kvarh]" },
    { { {1,  0,  7, 8, 2, 255} }, "Exported inductive reactive energy in 3-rd quadrant (Q3) in tariff T2 [kvarh]" },
    { { {1,  0,  7, 8, 3, 255} }, "Exported inductive reactive energy in 3-rd quadrant (Q3) in tariff T3 [kvarh]" },
    { { {1,  0,  7, 8, 4, 255} }, "Exported inductive reactive energy in 3-rd quadrant (Q3) in tariff T4 [kvarh]" },
    { { {1,  0,  8, 8, 0, 255} }, "Exported capacitive reactive energy in 4-th quadrant (Q4) total [kvarh]" },
    { { {1,  0,  8, 8, 1, 255} }, "Exported capacitive reactive energy in 4-th quadr. (Q4) in tariff T1 [kvarh]" },
    { { {1,  0,  8, 8, 2, 255} }, "Exported capacitive reactive energy in 4-th quadr. (Q4) in tariff T2 [kvarh]" },
    { { {1,  0,  8, 8, 3, 255} }, "Exported capacitive reactive energy in 4-th quadr. (Q4) in tariff T3 [kvarh]" },
    { { {1,  0,  8, 8, 4, 255} }, "Exported capacitive reactive energy in 4-th quadr. (Q4) in tariff T4 [kvarh]" },
    // 3. Apparent energy registers
    { { {1,  0,  9, 8, 0, 255} }, "Apparent energy (S+) total [kVAh]" },
    { { {1,  0,  9, 8, 1, 255} }, "Apparent energy (S+) in tariff T1 [kVAh]" },
    { { {1,  0,  9, 8, 2, 255} }, "Apparent energy (S+) in tariff T2 [kVAh]" },
    { { {1,  0,  9, 8, 3, 255} }, "Apparent energy (S+) in tariff T3 [kVAh]" },
    { { {1,  0,  9, 8, 4, 255} }, "Apparent energy (S+) in tariff T4 [kVAh]" },
    // 4. Active energy per phase
    { { {1,  0, 21, 8, 0, 255} }, "Positive active energy (A+) in phase L1 total [kWh]" },
    { { {1,  0, 41, 8, 0, 255} }, "Positive active energy (A+) in phase L2 total [kWh]" },
    { { {1,  0, 61, 8, 0, 255} }, "Positive active energy (A+) in phase L3 total [kWh]" },
    { { {1,  0, 22, 8, 0, 255} }, "Negative active energy (A-) in phase L1 total [kWh]" },
    { { {1,  0, 42, 8, 0, 255} }, "Negative active energy (A-) in phase L2 total [kWh]" },
    { { {1,  0, 62, 8, 0, 255} }, "Negative active energy (A-) in phase L3 total [kWh]" },
    { { {1,  0, 35, 8, 0, 255} }, "Absolute active energy (|A|) in phase L1 total [kWh]" },
    { { {1,  0, 55, 8, 0, 255} }, "Absolute active energy (|A|) in phase L2 total [kWh]" },
    { { {1,  0, 75, 8, 0, 255} }, "Absolute active energy (|A|) in phase L3 total [kWh]" },
    // 5. Maximum demand registers
    { { {1,  0,  1, 6, 0, 255} }, "Positive active maximum demand (A+) total [kW]" },
    { { {1,  0,  1, 6, 1, 255} }, "Positive active maximum demand (A+) in tariff T1 [kW]" },
    { { {1,  0,  1, 6, 2, 255} }, "Positive active maximum demand (A+) in tariff T2 [kW]" },
    { { {1,  0,  1, 6, 3, 255} }, "Positive active maximum demand (A+) in tariff T3 [kW]" },
    { { {1,  0,  1, 6, 4, 255} }, "Positive active maximum demand (A+) in tariff T4 [kW]" },
    { { {1,  0,  2, 6, 0, 255} }, "Negative active maximum demand (A-) total [kW]" },
    { { {1,  0,  2, 6, 1, 255} }, "Negative active maximum demand (A-) in tariff T1 [kW]" },
    { { {1,  0,  2, 6, 2, 255} }, "Negative active maximum demand (A-) in tariff T2 [kW]" },
    { { {1,  0,  2, 6, 3, 255} }, "Negative active maximum demand (A-) in tariff T3 [kW]" },
    { { {1,  0,  2, 6, 4, 255} }, "Negative active maximum demand (A-) in tariff T4 [kW]" },
    { { {1,  0, 15, 6, 0, 255} }, "Absolute active maximum demand (|A|) total [kW]" },
    { { {1,  0, 15, 6, 1, 255} }, "Absolute active maximum demand (|A|) in tariff T1 [kW]" },
    { { {1,  0, 15, 6, 2, 255} }, "Absolute active maximum demand (|A|) in tariff T2 [kW]" },
    { { {1,  0, 15, 6, 3, 255} }, "Absolute active maximum demand (|A|) in tariff T3 [kW]" },
    { { {1,  0, 15, 6, 4, 255} }, "Absolute active maximum demand (|A|) in tariff T4 [kW]" },
    { { {1,  0,  3, 6, 0, 255} }, "Positive reactive maximum demand (Q+) total [kvar]" },
    { { {1,  0,  4, 6, 0, 255} }, "Negative reactive maximum demand (Q-) total [kvar]" },
    { { {1,  0,  5, 6, 0, 255} }, "Reactive maximum demand in Q1 (Q1) total [kvar]" },
    { { {1,  0,  6, 6, 0, 255} }, "Reactive maximum demand in Q2 (Q2) total [kvar]" },
    { { {1,  0,  7, 6, 0, 255} }, "Reactive maximum demand in Q3 (Q3) total [kvar]" },
    { { {1,  0,  8, 6, 0, 255} }, "Reactive maximum demand in Q4 (Q4) total [kvar]" },
    { { {1,  0,  9, 6, 0, 255} }, "Apparent maximum demand (S+) total [kVA]" },
    // 6. Cumulative maximum demand registers
    { { {1,  0,  1, 2, 0, 255} }, "Positive active cumulative maximum demand (A+) total [kW]" },
    { { {1,  0,  1, 2, 1, 255} }, "Positive active cumulative maximum demand (A+) in tariff T1 [kW]" },
    { { {1,  0,  1, 2, 2, 255} }, "Positive active cumulative maximum demand (A+) in tariff T2 [kW]" },
    { { {1,  0,  1, 2, 3, 255} }, "Positive active cumulative maximum demand (A+) in tariff T3 [kW]" },
    { { {1,  0,  1, 2, 4, 255} }, "Positive active cumulative maximum demand (A+) in tariff T4 [kW]" },
    { { {1,  0,  2, 2, 0, 255} }, "Negative active cumulative maximum demand (A-) total [kW]" },
    { { {1,  0,  2, 2, 1, 255} }, "Negative active cumulative maximum demand (A-) in tariff T1 [kW]" },
    { { {1,  0,  2, 2, 2, 255} }, "Negative active cumulative maximum demand (A-) in tariff T2 [kW]" },
    { { {1,  0,  2, 2, 3, 255} }, "Negative active cumulative maximum demand (A-) in tariff T3 [kW]" },
    { { {1,  0,  2, 2, 4, 255} }, "Negative active cumulative maximum demand (A-) in tariff T4 [kW]" },
    { { {1,  0, 15, 2, 0, 255} }, "Absolute active cumulative maximum demand (|A|) total [kW]" },
    { { {1,  0, 15, 2, 1, 255} }, "Absolute active cumulative maximum demand (|A|) in tariff T1 [kW]" },
    { { {1,  0, 15, 2, 2, 255} }, "Absolute active cumulative maximum demand (|A|) in tariff T2 [kW]" },
    { { {1,  0, 15, 2, 3, 255} }, "Absolute active cumulative maximum demand (|A|) in tariff T3 [kW]" },
    { { {1,  0, 15, 2, 4, 255} }, "Absolute active cumulative maximum demand (|A|) in tariff T4 [kW]" },
    { { {1,  0,  3, 2, 0, 255} }, "Positive reactive cumulative maximum demand (Q+) total [kvar]" },
    { { {1,  0,  4, 2, 0, 255} }, "Negative reactive cumulative maximum demand (Q-) total [kvar]" },
    { { {1,  0,  5, 2, 0, 255} }, "Reactive cumulative maximum demand in Q1 (Q1) total [kvar]" },
    { { {1,  0,  6, 2, 0, 255} }, "Reactive cumulative maximum demand in Q2 (Q2) total [kvar]" },
    { { {1,  0,  7, 2, 0, 255} }, "Reactive cumulative maximum demand in Q3 (Q3) total [kvar]" },
    { { {1,  0,  8, 2, 0, 255} }, "Reactive cumulative maximum demand in Q4 (Q4) total [kvar]" },
    { { {1,  0,  9, 2, 0, 255} }, "Apparent cumulative maximum demand (S+) total [kVA]" },
    // 7. Demands in a current demand period
    { { {1,  0,  1, 4, 0, 255} }, "Positive active demand in a current demand period (A+) [kW]" },
    { { {1,  0,  2, 4, 0, 255} }, "Negative active demand in a current demand period (A-) [kW]" },
    { { {1,  0, 15, 4, 0, 255} }, "Absolute active demand in a current demand period (|A|) [kW]" },
    { { {1,  0,  3, 4, 0, 255} }, "Positive reactive demand in a current demand period (Q+) [kvar]" },
    { { {1,  0,  4, 4, 0, 255} }, "Negative reactive demand in a current demand period (Q-) [kvar]" },
    { { {1,  0,  5, 4, 0, 255} }, "Reactive demand in a current demand period in Q1 (Q1) [kvar]" },
    { { {1,  0,  6, 4, 0, 255} }, "Reactive demand in a current demand period in Q2 (Q2) [kvar]" },
    { { {1,  0,  7, 4, 0, 255} }, "Reactive demand in a current demand period in Q3 (Q3) [kvar]" },
    { { {1,  0,  8, 4, 0, 255} }, "Reactive demand in a current demand period in Q4 (Q4) [kvar]" },
    { { {1,  0,  9, 4, 0, 255} }, "Apparent demand in a current demand period (S+) [kVA]" },
    // 8. Demands in the last completed demand period
    { { {1,  0,  1, 5, 0, 255} }, "Positive active demand in the last completed demand period (A+) [kW]" },
    { { {1,  0,  2, 5, 0, 255} }, "Negative active demand in the last completed demand period (A-) [kW]" },
    { { {1,  0, 15, 5, 0, 255} }, "Absolute active demand in the last completed demand period (|A|) [kW]" },
    { { {1,  0,  3, 5, 0, 255} }, "Positive reactive demand in the last completed demand period (Q+) [kvar]" },
    { { {1,  0,  4, 5, 0, 255} }, "Negative reactive demand in the last completed demand period (Q-) [kvar]" },
    { { {1,  0,  5, 5, 0, 255} }, "Reactive demand in the last completed demand period in Q1 (Q1) [kvar]" },
    { { {1,  0,  6, 5, 0, 255} }, "Reactive demand in the last completed demand period in Q2 (Q2) [kvar]" },
    { { {1,  0,  7, 5, 0, 255} }, "Reactive demand in the last completed demand period in Q3 (Q3) [kvar]" },
    { { {1,  0,  8, 5, 0, 255} }, "Reactive demand in the last completed demand period in Q4 (Q4) [kvar]" },
    { { {1,  0,  9, 5, 0, 255} }, "Apparent demand in the last completed demand period (S+) [kVA]" },
    // 9. Instantaneous power registers
    { { {1,  0,  1, 7, 0, 255} }, "Positive active instantaneous power (A+) [kW]" },
    { { {1,  0, 21, 7, 0, 255} }, "Positive active instantaneous power (A+) in phase L1 [kW]" },
    { { {1,  0, 41, 7, 0, 255} }, "Positive active instantaneous power (A+) in phase L2 [kW]" },
    { { {1,  0, 61, 7, 0, 255} }, "Positive active instantaneous power (A+) in phase L3 [kW]" },
    { { {1,  0,  2, 7, 0, 255} }, "Negative active instantaneous power (A-) [kW]" },
    { { {1,  0, 22, 7, 0, 255} }, "Negative active instantaneous power (A-) in phase L1 [kW]" },
    { { {1,  0, 42, 7, 0, 255} }, "Negative active instantaneous power (A-) in phase L2 [kW]" },
    { { {1,  0, 62, 7, 0, 255} }, "Negative active instantaneous power (A-) in phase L3 [kW]" },
    { { {1,  0, 15, 7, 0, 255} }, "Absolute active instantaneous power (|A|) [kW]" },
    { { {1,  0, 35, 7, 0, 255} }, "Absolute active instantaneous power (|A|) in phase L1 [kW]" },
    { { {1,  0, 55, 7, 0, 255} }, "Absolute active instantaneous power (|A|) in phase L2 [kW]" },
    { { {1,  0, 75, 7, 0, 255} }, "Absolute active instantaneous power (|A|) in phase L3 [kW]" },
    { { {1,  0, 16, 7, 0, 255} }, "Sum active instantaneous power (A+ - A-) [kW]" },
    { { {1,  0, 36, 7, 0, 255} }, "Sum active instantaneous power (A+ - A-) in phase L1 [kW]" },
    { { {1,  0, 56, 7, 0, 255} }, "Sum active instantaneous power (A+ - A-) in phase L2 [kW]" },
    { { {1,  0, 76, 7, 0, 255} }, "Sum active instantaneous power (A+ - A-) in phase L3 [kW]" },
    { { {1,  0,  3, 7, 0, 255} }, "Positive reactive instantaneous power (Q+) [kvar]" },
    { { {1,  0, 23, 7, 0, 255} }, "Positive reactive instantaneous power (Q+) in phase L1 [kvar]" },
    { { {1,  0, 43, 7, 0, 255} }, "Positive reactive instantaneous power (Q+) in phase L2 [kvar]" },
    { { {1,  0, 63, 7, 0, 255} }, "Positive reactive instantaneous power (Q+) in phase L3 [kvar]" },
    { { {1,  0,  4, 7, 0, 255} }, "Negative reactive instantaneous power (Q-) [kvar]" },
    { { {1,  0, 24, 7, 0, 255} }, "Negative reactive instantaneous power (Q-) in phase L1 [kvar]" },
    { { {1,  0, 44, 7, 0, 255} }, "Negative reactive instantaneous power (Q-) in phase L2 [kvar]" },
    { { {1,  0, 64, 7, 0, 255} }, "Negative reactive instantaneous power (Q-) in phase L3 [kvar]" },
    { { {1,  0,  9, 7, 0, 255} }, "Apparent instantaneous power (S+) [kVA]" },
    { { {1,  0, 29, 7, 0, 255} }, "Apparent instantaneous power (S+) in phase L1 [kVA]" },
    { { {1,  0, 49, 7, 0, 255} }, "Apparent instantaneous power (S+) in phase L2 [kVA]" },
    { { {1,  0, 69, 7, 0, 255} }, "Apparent instantaneous power (S+) in phase L3 [kVA]" },
    // 10. Electricity network quality registers
    { { {1,  0, 11, 7, 0, 255} }, "Instantaneous current (I) [A]" },
    { { {1,  0, 31, 7, 0, 255} }, "Instantaneous current (I) in phase L1 [A]" },
    { { {1,  0, 51, 7, 0, 255} }, "Instantaneous current (I) in phase L2 [A]" },
    { { {1,  0, 71, 7, 0, 255} }, "Instantaneous current (I) in phase L3 [A]" },
    { { {1,  0, 91, 7, 0, 255} }, "Instantaneous current (I) in neutral [A]" },
    { { {1,  0, 11, 6, 0, 255} }, "Maximum current (I max) [A]" },
    { { {1,  0, 31, 6, 0, 255} }, "Maximum current (I max) in phase L1 [A]" },
    { { {1,  0, 51, 6, 0, 255} }, "Maximum current (I max) in phase L2 [A]" },
    { { {1,  0, 71, 6, 0, 255} }, "Maximum current (I max) in phase L3 [A]" },
    { { {1,  0, 91, 6, 0, 255} }, "Maximum current (I max) in neutral [A]" },
    { { {1,  0, 12, 7, 0, 255} }, "Instantaneous voltage (U) [V]" },
    { { {1,  0, 32, 7, 0, 255} }, "Instantaneous voltage (U) in phase L1 [V]" },
    { { {1,  0, 52, 7, 0, 255} }, "Instantaneous voltage (U) in phase L2 [V]" },
    { { {1,  0, 72, 7, 0, 255} }, "Instantaneous voltage (U) in phase L3 [V]" },
    { { {1,  0, 13, 7, 0, 255} }, "Instantaneous power factor" },
    { { {1,  0, 33, 7, 0, 255} }, "Instantaneous power factor in phase L1" },
    { { {1,  0, 53, 7, 0, 255} }, "Instantaneous power factor in phase L2" },
    { { {1,  0, 73, 7, 0, 255} }, "Instantaneous power factor in phase L3" },
    { { {1,  0, 14, 7, 0, 255} }, "Frequency [Hz]" },
    // 11. Tamper registers
    { { {1,  0, 96, 53,  1, 255} }, "Tamper 1 energy register" },
    { { {1,  0, 96, 53,  2, 255} }, "Tamper 2 energy register" },
    { { {1,  0, 96, 53,  3, 255} }, "Tamper 3 energy register" },
    { { {1,  0, 96, 53,  4, 255} }, "Tamper 4 energy register" },
    { { {1,  0, 96, 53, 11, 255} }, "Tamper 5 energy register" },
    { { {1,  0, 96, 53,  5, 255} }, "Tamper 1 time counter register" },
    { { {1,  0, 96, 53,  6, 255} }, "Tamper 2 time counter register" },
    { { {1,  0, 96, 53,  7, 255} }, "Tamper 3 time counter register" },
    { { {1,  0, 96, 53,  9, 255} }, "Tamper 4 time counter register" },
    { { {1,  0, 96, 53, 10, 255} }, "Tamper 5 time counter register" },
    // 12. Events registers
    { { {1,  0, 96,  2,  0, 255} }, "Event parameters change - counter" },
    { { {1,  0, 96,  2,  1, 255} }, "Event parameters change - timestamp" },
    { { {1,  0, 96, 51,  1, 255} }, "Event terminal cover opened - counter" },
    { { {1,  0, 96, 51,  2, 255} }, "Event terminal cover opened - timestamp" },
    { { {1,  0, 96, 51,  3, 255} }, "Event main cover opened - counter" },
    { { {1,  0, 96, 51,  4, 255} }, "Event main cover opened - timestamp" },
    { { {1,  0, 96, 51,  5, 255} }, "Event magnetic field detection start - counter" },
    { { {1,  0, 96, 51,  6, 255} }, "Event magnetic field detection start - timestamp" },
    { { {1,  0, 96, 51,  7, 255} }, "Event reverse power flow - counter" },
    { { {1,  0, 96, 51,  8, 255} }, "Event reverse power flow - timestamp" },
    { { {1,  0, 96,  7,  0, 255} }, "Event power down - counter" },
    { { {1,  0, 96,  7, 10, 255} }, "Event power down - timestamp" },
    { { {1,  0, 96, 51, 13, 255} }, "Event power up - counter" },
    { { {1,  0, 96, 51, 14, 255} }, "Event power up - timestamp" },
    { { {1,  0, 96, 51, 15, 255} }, "Event RTC (Real Time Clock) set - counter" },
    { { {1,  0, 96, 51, 16, 255} }, "Event RTC (Real Time Clock) set - timestamp" },
    { { {1,  0, 96, 51, 21, 255} }, "Event terminal cover closed - counter" },
    { { {1,  0, 96, 51, 22, 255} }, "Event terminal cover closed - timestamp" },
    { { {1,  0, 96, 51, 23, 255} }, "Event main cover closed - counter" },
    { { {1,  0, 96, 51, 24, 255} }, "Event main cover closed - timestamp" },
    { { {1,  0, 96, 51, 25, 255} }, "Event log-book 1 erased - counter" },
    { { {1,  0, 96, 51, 26, 255} }, "Event log-book 1 erased - timestamp" },
    { { {1,  0, 96, 51, 27, 255} }, "Event fraud start - counter" },
    { { {1,  0, 96, 51, 28, 255} }, "Event fraud start - timestamp" },
    { { {1,  0, 96, 51, 29, 255} }, "Event fraud stop - counter" },
    { { {1,  0, 96, 51, 30, 255} }, "Event fraud stop - timestamp" },
    // 13. Miscellaneous registers
    { { {1,  0,  0,  9,  1, 255} }, "Current time (hh:mm:ss)" },
    { { {1,  0,  0,  9,  2, 255} }, "Date (YY.MM.DD or DD.MM.YY)" },
    { { {1,  0,  0,  9,  4, 255} }, "Date and Time (YYMMDDhhmmss)" },
    { { {1,  0,  0,  8,  0, 255} }, "Demand period [min]" },
    { { {1,  0,  0,  8,  4, 255} }, "Load profile period [min] (option)" },
    { { {1,  0,  0,  0,  0, 255} }, "Device address 1" },
    { { {1,  0,  0,  0,  1, 255} }, "Device address 2" },
    { { {1,  0,  0,  1,  0, 255} }, "MD reset counter" },
    { { {1,  0,  0,  1,  2, 255} }, "MD reset timestamp" },
    { { {1,  0,  0,  2,  0, 255} }, "Firmware version" },
    { { {1,  0,  0,  2,  2, 255} }, "Tariff program ID" },
    { { {1,  0, 96,  1,  0, 255} }, "Meter serial number" },
    { { {1,  0, 96,  1,  2, 255} }, "Parameters file code" },
    { { {1,  0, 96,  1,  4, 255} }, "Parameters check sum" },
    { { {1,  0, 96,  1,  5, 255} }, "Firmware built date" },
    { { {1,  0, 96,  1,  6, 255} }, "Firmware check sum" },
    { { {1,  0, 96,  6,  0, 255} }, "Power down time counter" },
    { { {1,  0, 96,  6,  1, 255} }, "Battery remaining capacity" },
    { { {1,  0, 97, 97,  0, 255} }, "Fatal error meter status" },
    { { {1,  0, 96, 87,  0, 255} }, "Active tariff" },
    { { {1,  0,  0,  2,  1, 255} }, "Parameters scheme ID" },
    { { {1,  0, 96, 60,  9, 255} }, "Fraud flag" },
    { { {1,  0,  0,  3,  0, 255} }, "Active energy meter constant" },
    { { {1,  0,  0,  4,  2, 255} }, "Current transformer ratio" },
    { { {1,  0,  0,  4,  3, 255} }, "Voltage transformer ratio" },
};
// clang-format on

void ShortenObis(const Obis& obis, ShortObis& shortObis)
{
    shortObis.code.C = obis.code.C;
    shortObis.code.D = obis.code.D;
    shortObis.code.E = obis.code.E;
}

int GetObisDescription(const Obis& obis, char* outStr, size_t outStrSize)
{
    for (int i = 0; i < ARRAY_SIZE(kObisDescriptions); i++)
    {
        if (memcmp(&kObisDescriptions[i].obis, &obis, sizeof(Obis)) == 0)
        {
            strncpy(outStr, kObisDescriptions[i].description, outStrSize);
            return 0; // Success
        }
    }
    return -ENOENT; // Not found
}

int GetObisDescription(const ShortObis& shortObis, char* outStr, size_t outStrSize)
{
    for (int i = 0; i < ARRAY_SIZE(kObisDescriptions); i++)
    {
        ShortObis entryShortObis;
        ShortenObis(kObisDescriptions[i].obis, entryShortObis);
        if (memcmp(&entryShortObis, &shortObis, sizeof(ShortObis)) == 0)
        {
            strncpy(outStr, kObisDescriptions[i].description, outStrSize);
            return 0; // Success
        }
    }
    return -ENOENT; // Not found
}

int GetObisAsString(const Obis& obis, char* outStr, size_t outStrSize)
{
    return snprintf(outStr, outStrSize, "%d-%d.%d.%d.%d*%d", obis.code.A,
                    obis.code.B, obis.code.C, obis.code.D, obis.code.E,
                    obis.code.F);
}

int GetObisAsString(const ShortObis& shortObis, char* outStr, size_t outStrSize)
{
    return snprintf(outStr, outStrSize, "%d.%d.%d", shortObis.code.C,
                    shortObis.code.D, shortObis.code.E);
}

} // namespace Metering