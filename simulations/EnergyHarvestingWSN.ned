import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;
import inet.node.inet.SensorNode;
import inet.physicallayer.wireless.ieee80211.packetlevel.Ieee80211ScalarRadioMedium;
import inet.visualizer.canvas.integrated.IntegratedCanvasVisualizer;


network EnergyHarvestingWSN
{
    parameters:
        int numSensors = default(30); // 30 nodes in the forest [cite: 531]
        @display("bgb=300,300;bgi=forest,s");      // 300m x 300m forest area [cite: 530]

    submodules:
        visualizer: IntegratedCanvasVisualizer;
        configurator: Ipv4NetworkConfigurator;
        radioMedium: Ieee80211ScalarRadioMedium;
        // The Solar-Powered Sensor Nodes
        sensor[numSensors]: SensorNode {
            @display("i=device/sensor;is=s");
        }

        // The Base Station (Sink)
        sink: SensorNode {
            @display("i=device/server;is=l");
        }
}

