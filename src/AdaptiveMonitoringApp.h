#ifndef ADAPTIVEMONITORINGAPP_H
#define ADAPTIVEMONITORINGAPP_H

#include "inet/applications/udpapp/UdpBasicApp.h"
#include "inet/power/contract/IEpEnergyStorage.h"

// --- ADD THESE TWO LINES ---
#include <omnetpp.h>
using namespace omnetpp;
// ---------------------------

class AdaptiveMonitoringApp : public inet::UdpBasicApp
{
  protected:
    double batteryLevel;

    // Thresholds (e.g., 0.2 for 20%, 0.1 for 10%)
    double lowBatteryThreshold;
    double criticalBatteryThreshold;

    // Transmission rates
    simtime_t normalInterval;
    simtime_t lowPowerInterval;
    simtime_t criticalInterval;

    // A pointer to look at the node's battery
    inet::power::IEpEnergyStorage *energyStorage;

    // --- ADD THIS SIGNAL ---
    static simsignal_t intervalSignal;

  protected:
    virtual void initialize(int stage) override;
    virtual void handleMessageWhenUp(cMessage *msg) override;

    virtual void adjustSamplingRate();
    virtual void checkBatteryLevel();
    virtual double predictEnergyAvailable();
};

#endif
