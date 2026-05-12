#include "SolarEnergyStorage.h"
#include "inet/common/Units.h"
#include <cmath>

Define_Module(SolarEnergyStorage);

simsignal_t SolarEnergyStorage::residualEnergyCapacityChangedSignal = registerSignal("residualEnergyCapacityChanged");
simsignal_t SolarEnergyStorage::batterySampleSignal = registerSignal("batterySample");
simsignal_t SolarEnergyStorage::powerHarvestedSignal = registerSignal("powerHarvestedSignal");
simsignal_t SolarEnergyStorage::powerConsumedSignal = registerSignal("powerConsumedSignal");

SolarEnergyStorage::~SolarEnergyStorage() {
    if (updateTimer) {
        cancelAndDelete(updateTimer);
        updateTimer = nullptr;
    }
}

void SolarEnergyStorage::initialize(int stage)
{
    // Let the base class initialize first
    inet::power::SimpleEpEnergyStorage::initialize(stage);

    if (stage == inet::INITSTAGE_LOCAL) {
        // Read parameters from omnetpp.ini
        solarPeakPower = par("solarPeakPower").doubleValue();
        panelEfficiency = par("panelEfficiency").doubleValue();
        dayLength = par("dayLength").doubleValue();
        sunriseTime = par("sunriseTime").doubleValue();
        sunsetTime = par("sunsetTime").doubleValue();
        seasonalFactor = par("seasonalFactor").doubleValue();

        // Realistic Behavior Parsing
        chargingEfficiency = par("chargingEfficiency").doubleValue();
        selfDischargePower = par("selfDischargePower").doubleValue();
        
        // Parse space-separated weather pattern string
        std::string patternStr = par("weatherPattern").stringValue();
        cStringTokenizer tokenizer(patternStr.c_str());
        while (tokenizer.hasMoreTokens()) {
            weatherFactors.push_back(atof(tokenizer.nextToken()));
        }
        if (weatherFactors.empty()) weatherFactors.push_back(1.0);

        // We will recalculate energy every 900 simulated seconds (15 minutes)
        updateInterval = 900.0;
        updateTimer = new cMessage("updateEnergy");

        // Start the harvesting loop
        scheduleAt(simTime() + updateInterval, updateTimer);
        
        // Emit initial value
        emit(residualEnergyCapacityChangedSignal, residualCapacity.get());
    }
}

void SolarEnergyStorage::handleMessage(cMessage *msg)
{
    if (msg == updateTimer) {
        updateEnergyHarvesting();
        // Schedule the next update
        scheduleAt(simTime() + updateInterval, updateTimer);
    } else {
        // Pass any other messages to the base class
        inet::power::SimpleEpEnergyStorage::handleMessage(msg);
    }
}

double SolarEnergyStorage::calculateSolarPower()
{
    // Find out what time it is currently within the 24-hour day cycle
    double currentTimeInDay = fmod(simTime().dbl(), dayLength.dbl());

    // If it is night time, there is no power
    if (currentTimeInDay < sunriseTime.dbl() || currentTimeInDay > sunsetTime.dbl()) {
        return 0.0;
    }

    // Identify current weather multiplier based on Day #
    int currentDay = (int)(simTime().dbl() / 86400.0);
    double weatherMultiplier = weatherFactors[currentDay % weatherFactors.size()];

    // It is daytime. Calculate the duration of the sunlight.
    double daylightDuration = sunsetTime.dbl() - sunriseTime.dbl();

    // Time since the sun came up
    double timeSinceSunrise = currentTimeInDay - sunriseTime.dbl();

    // Calculate the sinusoidal waveform of the sun
    double sineWave = std::sin(M_PI * (timeSinceSunrise / daylightDuration));

    // Calculate the final power output with weather factor
    double currentPower = solarPeakPower * seasonalFactor * panelEfficiency * sineWave * weatherMultiplier;

    return currentPower;
}
void SolarEnergyStorage::updateEnergyHarvesting()
{
    double currentPowerW = calculateSolarPower();
    simtime_t duration = simTime() - lastResidualCapacityUpdate;

    // 1. Calculate energy harvested during this specific window
    double intervalHarvestJ = currentPowerW * duration.dbl() * chargingEfficiency;

    // 2. Track capacity BEFORE INET update
    double capacityBeforeUpdate = residualCapacity.get();

    // 3. Update continuous generation
    totalPowerGeneration = inet::units::values::W(currentPowerW * chargingEfficiency);

    // 4. Update continuous consumption (RADIO LOAD + HARDWARE LEAKAGE)
    // We add selfDischargePower to the total power reported by radio/consumers
    double radioPowerW = computeTotalPowerConsumption().get();
    totalPowerConsumption = inet::units::values::W(radioPowerW + selfDischargePower);

    // 5. Trigger INET math update
    updateResidualCapacity();
    scheduleTimer();

    // 6. Calculate True Average Power for recording
    double netChangeJ = residualCapacity.get() - capacityBeforeUpdate;
    double actualConsumedJ = intervalHarvestJ - netChangeJ;
    double averagePowerConsumedW = (duration > 0) ? (actualConsumedJ / duration.dbl()) : totalPowerConsumption.get();

    // Emit signals
    emit(batterySampleSignal, residualCapacity.get());
    emit(powerHarvestedSignal, currentPowerW);
    emit(powerConsumedSignal, averagePowerConsumedW);

    EV_INFO << "Battery: " << residualCapacity.get() << " J | Sun: " << currentPowerW << " W | Total Load: " << (radioPowerW + selfDischargePower) << " W\n";
}

void SolarEnergyStorage::scheduleTimer()
{
    // SAFETY GUARD: Prevent simtime_t overflow
    // If net power is extremely close to zero, the base class will try to calculate
    // a time-to-empty/full that is thousands of years long, causing a crash.
    double netPower = std::abs(totalPowerGeneration.get() - totalPowerConsumption.get());
    
    if (netPower < 1e-6) {
        // Power is balanced or near zero. Don't schedule a prediction timer.
        // Our 15-minute update loop will handle the next check.
        if (timer && timer->isScheduled()) {
            cancelEvent(timer);
        }
    } else {
        // Power is significant, let the base class handle the prediction
        inet::power::SimpleEpEnergyStorage::scheduleTimer();
    }
}
