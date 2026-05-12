#ifndef SOLARENERGYSTORAGE_H
#define SOLARENERGYSTORAGE_H

#include "inet/power/storage/SimpleEpEnergyStorage.h"
#include <omnetpp.h>

using namespace omnetpp;

class SolarEnergyStorage : public inet::power::SimpleEpEnergyStorage
{
  protected:
    // Solar harvesting parameters
    double solarPeakPower;    // e.g., 100mW at noon [cite: 536, 566]
    double panelEfficiency;   // e.g., 0.2 (20%) [cite: 566]

    // Time tracking parameters [cite: 575-580]
    simtime_t dayLength;      // Usually 24 hours (86400s)
    simtime_t sunriseTime;    // e.g., 6 AM
    simtime_t sunsetTime;     // e.g., 6 PM

    // Seasonal variation
    double seasonalFactor;    // 0.5 (winter) to 1.0 (summer) [cite: 584, 612]

    // --- Realistic Behavior Parameters ---
    std::vector<double> weatherFactors;
    double chargingEfficiency;
    double selfDischargePower;

    // Internal variable to manage the update loop
    cMessage *updateTimer = nullptr;
    simtime_t updateInterval;

    // --- ADD THIS SIGNAL ---
    static simsignal_t residualEnergyCapacityChangedSignal;
    static simsignal_t batterySampleSignal;
    static simsignal_t powerHarvestedSignal;
    static simsignal_t powerConsumedSignal;

  protected:
    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;

    // Custom harvesting functions [cite: 604, 606]
    virtual void updateEnergyHarvesting();
    virtual double calculateSolarPower();
    virtual void scheduleTimer() override;

  public:
    virtual ~SolarEnergyStorage();
};

#endif
