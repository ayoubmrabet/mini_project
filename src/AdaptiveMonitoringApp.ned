import inet.applications.udpapp.UdpBasicApp;

simple AdaptiveMonitoringApp extends UdpBasicApp
{
    parameters:
        @class(AdaptiveMonitoringApp);
        @signal[intervalSignal](type="double");
        @statistic[sendInterval](title="Adaptive Send Interval"; source="intervalSignal"; record=vector);

        // Battery Thresholds
        double lowBatteryThreshold = default(0.2);
        double criticalBatteryThreshold = default(0.1);

        // Transmission Intervals
        double normalInterval @unit(s) = default(60s);
        double lowPowerInterval @unit(s) = default(300s);
        double criticalInterval @unit(s) = default(600s);

        // Volatile parameter for runtime adaptation (unique name to avoid conflict)
        volatile double adaptiveInterval @unit(s) = default(60s);
}