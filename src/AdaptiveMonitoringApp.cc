#include "AdaptiveMonitoringApp.h"
#include "inet/common/ModuleAccess.h"
#include "omnetpp/cparimpl.h"

Define_Module(AdaptiveMonitoringApp);

simsignal_t AdaptiveMonitoringApp::intervalSignal = registerSignal("intervalSignal");

void AdaptiveMonitoringApp::initialize(int stage)
{
    // Let the base UDP app initialize first
    inet::UdpBasicApp::initialize(stage);

    if (stage == inet::INITSTAGE_LOCAL) {
        // Force the parameter to be mutable at runtime (C++ bypass)
        cPar& p = par("adaptiveInterval");
        p.impl()->setIsMutable(true);

        // Read parameters from omnetpp.ini
        lowBatteryThreshold = par("lowBatteryThreshold").doubleValue();
        criticalBatteryThreshold = par("criticalBatteryThreshold").doubleValue();

        normalInterval = par("normalInterval").doubleValue();
        lowPowerInterval = par("lowPowerInterval").doubleValue();
        criticalInterval = par("criticalInterval").doubleValue();

        // This is the cross-layer link
        cModule *node = inet::findContainingNode(this);
        energyStorage = omnetpp::check_and_cast<inet::power::IEpEnergyStorage *>(node->getSubmodule("energyStorage"));
    }
    else if (stage == inet::INITSTAGE_APPLICATION_LAYER) {
        // Stage 1: selfMsg is now guaranteed to be initialized by UdpBasicApp
        par("adaptiveInterval").setDoubleValue(par("sendInterval").doubleValue());
        emit(intervalSignal, par("adaptiveInterval").doubleValue());
    }
}

void AdaptiveMonitoringApp::checkBatteryLevel()
{
    if (energyStorage) {
        // Get current capacity and maximum capacity
        double current = energyStorage->getResidualEnergyCapacity().get();
        double max = energyStorage->getNominalEnergyCapacity().get();

        // Calculate the percentage (0.0 to 1.0)
        if (max > 0) {
            batteryLevel = current / max;
        } else {
            batteryLevel = 0;
        }
    }
}

void AdaptiveMonitoringApp::adjustSamplingRate()
{
    // Update our battery percentage
    checkBatteryLevel();

    simtime_t newInterval;

    // The core decision-making logic
    if (batteryLevel > lowBatteryThreshold) {
        newInterval = normalInterval;
    }
    else if (batteryLevel > criticalBatteryThreshold) {
        newInterval = lowPowerInterval;
    }
    else {
        newInterval = criticalInterval;
    }

    // ALWAYS emit for recording so the user sees a continuous line in the graph
    emit(intervalSignal, newInterval.dbl());

    // If the interval changed, update our volatile parameter and reschedule the timer
    if (par("adaptiveInterval").doubleValue() != newInterval.dbl()) {
        par("adaptiveInterval").setDoubleValue(newInterval.dbl());
        
        // Reschedule the base class timer (self-message) to apply the change immediately
        if (selfMsg && selfMsg->isScheduled()) {
            cancelEvent(selfMsg);
            scheduleAt(simTime() + newInterval, selfMsg);
        }

        EV_INFO << "Battery at " << (batteryLevel * 100) << "%. Send interval changed to " << newInterval << "s\n";
    }
}

void AdaptiveMonitoringApp::handleMessageWhenUp(cMessage *msg)
{
    // If this is the internal timer telling the app to send the next packet
    if (msg->isSelfMessage()) {
        // Before we do anything, check the battery and adjust our rate
        adjustSamplingRate();
    }

    // Let the base UdpBasicApp handle the actual packet creation and sending
    inet::UdpBasicApp::handleMessageWhenUp(msg);
}

double AdaptiveMonitoringApp::predictEnergyAvailable()
{
    // This is a placeholder for objective 2 (Energy prediction)
    // For now, we rely strictly on the current battery level.
    // You could implement an Exponential Moving Average (EMA) here later to predict tomorrow's sun!
    return batteryLevel;
}
