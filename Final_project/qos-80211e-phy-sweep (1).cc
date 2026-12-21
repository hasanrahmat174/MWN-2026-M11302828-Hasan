/*
 * qos-two-experiments-80211e.cc
 *
 * Two independent experiments for an IEEE 802.11e/WMM infrastructure WLAN:
 *   1) --experiment=phy    : vary PHY DataMode; keep offered loads fixed.
 *   2) --experiment=source : vary the same UDP offered rate at all four STAs;
 *                            default PHY DataMode is 6 Mbps to expose EDCA
 *                            differentiation when the channel becomes busy.
 *
 * Topology: 1 AP + 4 STAs, 802.11g, 2.4 GHz, channel 1, 20 MHz.
 *
 * PHY experiment traffic mapping:
 *   STA1 VoIP/AC_VO, STA2 Video/AC_VI, STA3 Web/AC_BE, STA4 Web/AC_BK
 *   Offered rates: 0.5, 2, 3, 1 Mbps.
 *
 * Source experiment mapping (separate from PHY experiment):
 *   STA1 Voice/AC_VO, STA2 Video/AC_VI, STA3 Data/AC_BE, STA4 Background/AC_BK
 *   All four stations use --sourceRateKbps at each point.
 *
 * Example:
 *   ./ns3 run "scratch/qos-two-experiments-80211e --experiment=phy --rate=6 --run=1"
 *   ./ns3 run "scratch/qos-two-experiments-80211e-fixed --experiment=source --sourceRateKbps=1000 --sourcePhyRateMbps=6 --packetSize=512 --run=1"
 *
 * Output: CSV + FlowMonitor XML + AP-side PCAP.
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"

#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

using namespace ns3;

int
main(int argc, char* argv[])
{
    std::string experiment = "source";
    uint32_t phyRateMbps = 6;
    uint32_t sourceRateKbps = 100;
    uint32_t sourcePhyRateMbps = 6;
    uint32_t runNumber = 1;
    uint32_t packetSize = 512;

    CommandLine cmd(__FILE__);
    cmd.AddValue("experiment", "Experiment type: source or phy", experiment);
    cmd.AddValue("rate", "PHY Data Rate for phy experiment: 6, 12, 24, 54 Mbps", phyRateMbps);
    cmd.AddValue("sourceRateKbps", "Per-STA offered rate for source experiment: 0..12000 Kbps", sourceRateKbps);
    cmd.AddValue("sourcePhyRateMbps", "PHY DataMode for source experiment: 6, 12, 24, or 54 Mbps", sourcePhyRateMbps);
    cmd.AddValue("run", "Random run number: 1..2", runNumber);
    cmd.AddValue("packetSize", "UDP packet size in bytes (64..1472; e.g. 256, 512, 1024, 1472)", packetSize);
    cmd.Parse(argc, argv);

    if (experiment != "phy" && experiment != "source")
    {
        std::cerr << "Invalid --experiment. Use phy or source.\n";
        return 1;
    }
    if (experiment == "phy" && phyRateMbps != 6 && phyRateMbps != 12 &&
        phyRateMbps != 24 && phyRateMbps != 54)
    {
        std::cerr << "Invalid --rate. Use 6, 12, 24, or 54.\n";
        return 1;
    }
    if (packetSize < 64 || packetSize > 1472)
    {
        std::cerr << "Invalid --packetSize. Use 64..1472 bytes.\n";
        return 1;
    }
    if (experiment == "source" && sourceRateKbps > 12000)
    {
        std::cerr << "Invalid --sourceRateKbps. Use 0..12000.\n";
        return 1;
    }
    if (experiment == "source" && sourcePhyRateMbps != 6 &&
        sourcePhyRateMbps != 12 && sourcePhyRateMbps != 24 && sourcePhyRateMbps != 54)
    {
        std::cerr << "Invalid --sourcePhyRateMbps. Use 6, 12, 24, or 54.\n";
        return 1;
    }
    if (runNumber < 1 || runNumber > 2)
    {
        std::cerr << "Invalid --run. Use 1..2.\n";
        return 1;
    }

    RngSeedManager::SetSeed(12345);
    RngSeedManager::SetRun(runNumber);

    const double simulationStop = 101.0;
    const double trafficStart = 5.0;
    const double trafficStop = 95.0;
    const double measurementDuration = trafficStop - trafficStart;
    const uint16_t ports[4] = {5001, 5002, 5003, 5004};

    std::array<uint8_t, 4> tosValues{};
    std::array<std::string, 4> appNames{};
    std::array<double, 4> offeredMbps{};

    if (experiment == "phy")
    {
        // Retain the original four-STA research configuration.
        tosValues = {0xC0, 0xA0, 0x00, 0x20};
        appNames = {"VoIP", "Video", "Web_STA3", "Web_STA4"};
        offeredMbps = {0.5, 2.0, 3.0, 1.0};
    }
    else
    {
        // Separate source-rate experiment: all STAs receive the same offered
        // load so the effect of EDCA priority can be compared fairly. The
        // source PHY rate is configurable; use 6 Mbps first to reach channel
        // saturation at a lower aggregate offered load. STA4 is Background.
        tosValues = {0xC0, 0xA0, 0x00, 0x20};
        appNames = {"Voice", "Video", "Data", "Background"};
        const double commonRate = static_cast<double>(sourceRateKbps) / 1000.0;
        offeredMbps = {commonRate, commonRate, commonRate, commonRate};
    }

    NodeContainer staNodes;
    staNodes.Create(4);
    NodeContainer apNode;
    apNode.Create(1);

    YansWifiChannelHelper channel;
    channel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    channel.AddPropagationLoss("ns3::LogDistancePropagationLossModel",
                               "Exponent", DoubleValue(3.0),
                               "ReferenceLoss", DoubleValue(40.05));

    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());
    phy.Set("ChannelSettings", StringValue("{1, 20, BAND_2_4GHZ, 0}"));
    phy.Set("TxPowerStart", DoubleValue(16.0));
    phy.Set("TxPowerEnd", DoubleValue(16.0));

    const uint32_t selectedRate = (experiment == "phy") ? phyRateMbps : sourcePhyRateMbps;
    const std::string dataMode = "ErpOfdmRate" + std::to_string(selectedRate) + "Mbps";

    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode", StringValue(dataMode),
                                 "ControlMode", StringValue("ErpOfdmRate6Mbps"));

    const Ssid ssid("80211e-two-experiments");
    WifiMacHelper mac;
    mac.SetType("ns3::StaWifiMac",
                "Ssid", SsidValue(ssid),
                "QosSupported", BooleanValue(true),
                "ActiveProbing", BooleanValue(false));
    NetDeviceContainer staDevices = wifi.Install(phy, mac, staNodes);

    mac.SetType("ns3::ApWifiMac",
                "Ssid", SsidValue(ssid),
                "QosSupported", BooleanValue(true));
    NetDeviceContainer apDevice = wifi.Install(phy, mac, apNode);

    Ptr<ListPositionAllocator> positions = CreateObject<ListPositionAllocator>();
    positions->Add(Vector(5.0, 0.0, 0.0));
    positions->Add(Vector(0.0, 5.0, 0.0));
    positions->Add(Vector(-5.0, 0.0, 0.0));
    positions->Add(Vector(0.0, -5.0, 0.0));
    positions->Add(Vector(0.0, 0.0, 0.0));

    MobilityHelper mobility;
    mobility.SetPositionAllocator(positions);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(staNodes);
    mobility.Install(apNode);

    InternetStackHelper internet;
    internet.Install(staNodes);
    internet.Install(apNode);

    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer apIf = address.Assign(apDevice);
    address.Assign(staDevices);
    const Ipv4Address apAddress = apIf.GetAddress(0);

    for (uint32_t i = 0; i < 4; ++i)
    {
        Address sinkAddress(InetSocketAddress(Ipv4Address::GetAny(), ports[i]));
        PacketSinkHelper sink("ns3::UdpSocketFactory", sinkAddress);
        ApplicationContainer sinkApp = sink.Install(apNode.Get(0));
        sinkApp.Start(Seconds(0.0));
        sinkApp.Stop(Seconds(100.0));

        // At 0 Kbps no source is installed; the CSV still contains a zero row.
        if (offeredMbps[i] > 0.0)
        {
            Address remote(InetSocketAddress(apAddress, ports[i]));
            OnOffHelper source("ns3::UdpSocketFactory", remote);
            source.SetAttribute("DataRate", DataRateValue(DataRate(
                static_cast<uint64_t>(offeredMbps[i] * 1000000.0))));
            source.SetAttribute("PacketSize", UintegerValue(packetSize));
            source.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1]"));
            source.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));
            source.SetAttribute("Tos", UintegerValue(tosValues[i]));

            ApplicationContainer sourceApp = source.Install(staNodes.Get(i));
            sourceApp.Start(Seconds(trafficStart));
            sourceApp.Stop(Seconds(trafficStop));
        }

        std::cout << "STA" << (i + 1) << " " << appNames[i]
                  << ": offered=" << offeredMbps[i] << " Mbps, ToS=0x"
                  << std::hex << static_cast<uint32_t>(tosValues[i]) << std::dec << "\n";
    }

    FlowMonitorHelper flowHelper;
    Ptr<FlowMonitor> monitor = flowHelper.InstallAll();
    phy.EnablePcap("qos-two-exp-ap", apDevice.Get(0));

    Simulator::Stop(Seconds(simulationStop));
    Simulator::Run();
    monitor->CheckForLostPackets();

    std::string stem;
    if (experiment == "phy")
    {
        stem = "qos_phy_rate_" + std::to_string(phyRateMbps) + "Mbps_run_" + std::to_string(runNumber);
    }
    else
    {
        stem = "qos_source_rate_" + std::to_string(sourceRateKbps) + "Kbps_phy_" +
               std::to_string(sourcePhyRateMbps) + "Mbps_run_" + std::to_string(runNumber);
    }
    stem += "_pkt_" + std::to_string(packetSize) + "B";
    const std::string csvName = stem + ".csv";
    const std::string xmlName = stem + ".xml";

    std::array<uint64_t, 4> txPackets{};
    std::array<uint64_t, 4> rxPackets{};
    std::array<uint64_t, 4> rxBytes{};
    std::array<uint64_t, 4> lostPackets{};
    std::array<double, 4> delaySumSeconds{};
    std::array<double, 4> jitterSumSeconds{};

    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowHelper.GetClassifier());
    const auto stats = monitor->GetFlowStats();
    for (const auto& entry : stats)
    {
        const auto tuple = classifier->FindFlow(entry.first);
        for (uint32_t i = 0; i < 4; ++i)
        {
            if (tuple.destinationPort == ports[i])
            {
                const auto& s = entry.second;
                txPackets[i] += s.txPackets;
                rxPackets[i] += s.rxPackets;
                rxBytes[i] += s.rxBytes;
                lostPackets[i] += s.lostPackets;
                delaySumSeconds[i] += s.delaySum.GetSeconds();
                jitterSumSeconds[i] += s.jitterSum.GetSeconds();
                break;
            }
        }
    }

    std::ofstream csv(csvName);
    csv << "experiment,phy_rate_mbps,source_rate_kbps,packet_size_bytes,run,sta,traffic,edca,offered_mbps,"
           "tx_packets,rx_packets,lost_packets,throughput_mbps,mean_delay_ms,mean_jitter_ms,packet_loss_percent\n";
    csv << std::fixed << std::setprecision(6);

    const char* edcaNames[4] = {"AC_VO", "AC_VI", "AC_BE", "AC_BK"};
    for (uint32_t i = 0; i < 4; ++i)
    {
        const double throughput = (rxBytes[i] * 8.0) / (measurementDuration * 1e6);
        const double meanDelay = (rxPackets[i] > 0)
            ? (delaySumSeconds[i] / rxPackets[i]) * 1000.0 : 0.0;
        const double meanJitter = (rxPackets[i] > 1)
            ? (jitterSumSeconds[i] / (rxPackets[i] - 1)) * 1000.0 : 0.0;
        // Use Tx-Rx so the reported loss ratio cannot exceed 100%.
        // FlowMonitor's lostPackets counter can be temporarily inconsistent
        // with txPackets when packets remain in queues at simulation end.
        const uint64_t effectiveLost = (txPackets[i] > rxPackets[i])
            ? (txPackets[i] - rxPackets[i]) : 0;
        const double packetLoss = (txPackets[i] > 0)
            ? (static_cast<double>(effectiveLost) / txPackets[i]) * 100.0 : 0.0;

        csv << experiment << "," << selectedRate << "," << sourceRateKbps << "," << packetSize << "," << runNumber << ","
            << (i + 1) << "," << appNames[i] << "," << edcaNames[i] << "," << offeredMbps[i] << ","
            << txPackets[i] << "," << rxPackets[i] << "," << lostPackets[i] << ","
            << throughput << "," << meanDelay << "," << meanJitter << "," << packetLoss << "\n";

        std::cout << "\nSTA" << (i + 1) << " (" << appNames[i] << ")"
                  << "\n  Tx packets   : " << txPackets[i]
                  << "\n  Rx packets   : " << rxPackets[i]
                  << "\n  Throughput   : " << throughput << " Mbps"
                  << "\n  Mean delay   : " << meanDelay << " ms"
                  << "\n  Mean jitter  : " << meanJitter << " ms"
                  << "\n  Packet loss  : " << packetLoss << " %\n";
    }

    csv.close();
    monitor->SerializeToXmlFile(xmlName, true, true);
    std::cout << "\nExperiment: " << experiment
              << "\nPHY rate: " << selectedRate << " Mbps"
              << "\nSource rate per STA: " << sourceRateKbps << " Kbps (source experiment)"
              << "\nAggregate offered load: " << (4.0 * sourceRateKbps / 1000.0) << " Mbps (four STAs)"
              << "\nPacket size: " << packetSize << " bytes"
              << "\nRun: " << runNumber
              << "\nCSV: " << csvName
              << "\nXML: " << xmlName
              << "\nPCAP prefix: qos-two-exp-ap\n";

    Simulator::Destroy();
    return 0;
}
