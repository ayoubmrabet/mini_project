import inet.power.storage.SimpleEpEnergyStorage;

simple SolarEnergyStorage extends SimpleEpEnergyStorage
{
    parameters:
        @class(SolarEnergyStorage);
        @signal[residualEnergyCapacityChanged](type="double");
        @signal[batterySample](type="double");
        @signal[powerHarvestedSignal](type="double");
        @signal[powerConsumedSignal](type="double");
        @statistic[residualEnergyCapacitySampled](title="Residual Energy Capacity Sampled"; source="batterySample"; record=vector,last);
        @statistic[powerHarvested](title="Power Harvested"; source="powerHarvestedSignal"; record=vector,last; unit=W);
        @statistic[powerConsumed](title="Power Consumed"; source="powerConsumedSignal"; record=vector,last; unit=W);

        // Custom harvesting parameters defined in your C++ code
        double solarPeakPower @unit(W) = default(100mW);
        double panelEfficiency = default(0.2);

        // Time tracking parameters
        double dayLength @unit(s) = default(86400s);
        double sunriseTime @unit(s) = default(21600s);
        double sunsetTime @unit(s) = default(64800s);

        // Seasonal variation
        double seasonalFactor = default(1.0);

        // --- Realistic Behavior Parameters ---
        string weatherPattern = default("1.0"); // Space-separated multipliers per day
        double chargingEfficiency = default(0.85); // 85% of solar makes it to battery
        double selfDischargePower @unit(W) = default(0.5mW); // Baseline leakage
}