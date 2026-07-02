/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/**
 * smart-city-sim.cc — Smart City IoT/UAV Routing Protocol Comparison
 *
 * Compares AODV | PMAODV | QMAODV | QS-QMAODV across three Smart City
 * scenarios (per DacTa_NghienCuu_SmartCity.docx, "Phien ban 3.0"):
 *   1 = Normal Monitoring   (40 nodes, 0-5 m/s,  20% mobile)
 *   2 = Peak Hour           (60 nodes, 5-15 m/s, 40% mobile)
 *   3 = Emergency Response  (40 nodes, 15-30 m/s, 50% mobile)
 *
 * QMAODV and QS-QMAODV are BOTH implemented as the same "qsqmaodv" module
 * (src/qsqmaodv/) — QMAODV is qsqmaodv configured with RewardW3=0 and all
 * advanced cross-layer mechanisms (ACK-silence decay, adaptive w3,
 * trend-aware epsilon) disabled. This ensures the measured difference
 * between the two protocols comes only from the cross-layer signal itself,
 * not from an independent implementation.
 *
 * PMAODV is currently a PLACEHOLDER (src/pmaodv/) that aborts at startup —
 * see src/pmaodv/model/pmaodv-routing-protocol.h for why, and README.md
 * for the TODO to source the real module from the VM's NS-3 install tree.
 *
 * Usage:
 *   ./ns3 run "scratch/smart-city-sim --scenario=1 --protocol=AODV --seed=1"
 *   ./ns3 run "scratch/smart-city-sim --scenario=3 --protocol=QSQMAODV --seed=1"
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/aodv-module.h"
#include "ns3/pmaodv-helper.h"
#include "ns3/qsqmaodv-helper.h"
#include "ns3/propagation-loss-model.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <vector>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("SmartCitySim");

namespace
{

// Routing control ports used for overhead/NRL classification.
// AODV (built-in) = 654, qsqmaodv (QMAODV preset + QS-QMAODV) = 655.
// TODO: add PMAODV's real control port here once the real module lands.
bool
IsControlPort(uint16_t port)
{
    return port == 654 || port == 655;
}

// Service traffic ports (spec section 3.2, "Tham so traffic").
constexpr uint16_t kSensorPort    = 9001; // environmental monitoring
constexpr uint16_t kCameraPort    = 9002; // camera surveillance
constexpr uint16_t kEmergencyPort = 9003; // emergency alert

/**
 * Per-scenario node composition and mobility parameters
 * (Bang 1/2/3 of the spec).
 */
struct ScenarioParams
{
    std::string name;
    uint32_t    numUav;
    uint32_t    numSensor;
    uint32_t    numCamera;
    uint32_t    numVehicle;
    uint32_t    numGateway;
    double      speedMin; // m/s, applies to UAV + vehicle
    double      speedMax;
};

ScenarioParams
GetScenarioParams(uint32_t scenario)
{
    switch (scenario)
    {
    case 1:
        return {"Normal Monitoring", 5, 20, 5, 8, 2, 0.0, 5.0};
    case 2:
        return {"Peak Hour", 8, 25, 10, 15, 2, 5.0, 15.0};
    case 3:
        return {"Emergency Response", 8, 15, 5, 10, 2, 15.0, 30.0};
    default:
        NS_FATAL_ERROR("Unknown --scenario=" << scenario << " (must be 1, 2, or 3)");
    }
}

/**
 * Hybrid path-loss model: aerial-involved links (UAV<->anything) use
 * LogDistance(exponent=2.3) + Nakagami-m fading (air-to-ground); pure
 * ground-ground links use LogDistance(exponent=3.2), per spec Bang 4.
 * Implemented by delegating to two internal LogDistance instances plus
 * a Nakagami instance, chaining CalcRxPower the same way NS-3's own
 * multi-model channel chaining works.
 */
class SmartCityPropagationLossModel : public PropagationLossModel
{
  public:
    static TypeId GetTypeId()
    {
        static TypeId tid = TypeId("ns3::SmartCityPropagationLossModel")
                                 .SetParent<PropagationLossModel>()
                                 .AddConstructor<SmartCityPropagationLossModel>();
        return tid;
    }

    SmartCityPropagationLossModel()
    {
        m_aerialLoss = CreateObject<LogDistancePropagationLossModel>();
        m_aerialLoss->SetAttribute("Exponent", DoubleValue(2.3));
        m_groundLoss = CreateObject<LogDistancePropagationLossModel>();
        m_groundLoss->SetAttribute("Exponent", DoubleValue(3.2));
        m_nakagami = CreateObject<NakagamiPropagationLossModel>();
    }

    void SetAerialNodeIds(std::set<uint32_t> ids) { m_aerialNodeIds = std::move(ids); }

  private:
    bool IsAerial(Ptr<MobilityModel> m) const
    {
        Ptr<Node> node = m->GetObject<Node>();
        return node && m_aerialNodeIds.count(node->GetId()) > 0;
    }

    double DoCalcRxPower(double txPowerDbm, Ptr<MobilityModel> a, Ptr<MobilityModel> b) const override
    {
        bool aerial = IsAerial(a) || IsAerial(b);
        if (aerial)
        {
            double afterPathLoss = m_aerialLoss->CalcRxPower(txPowerDbm, a, b);
            return m_nakagami->CalcRxPower(afterPathLoss, a, b);
        }
        return m_groundLoss->CalcRxPower(txPowerDbm, a, b);
    }

    int64_t DoAssignStreams(int64_t stream) override
    {
        int64_t used = m_aerialLoss->AssignStreams(stream);
        used += m_groundLoss->AssignStreams(stream + used);
        used += m_nakagami->AssignStreams(stream + used);
        return used;
    }

    Ptr<LogDistancePropagationLossModel> m_aerialLoss;
    Ptr<LogDistancePropagationLossModel> m_groundLoss;
    Ptr<NakagamiPropagationLossModel>    m_nakagami;
    std::set<uint32_t>                   m_aerialNodeIds;
};

std::vector<double> g_rrtSamplesMs;

void
RrtTraceSink(Time rrt)
{
    g_rrtSamplesMs.push_back(rrt.GetSeconds() * 1000.0);
}

} // namespace

int
main(int argc, char* argv[])
{
    // ====== CLI parameters ======
    uint32_t    scenario   = 1;
    std::string protocol   = "QSQMAODV"; // AODV | PMAODV | QMAODV | QSQMAODV
    uint32_t    seed       = 1;
    double      simTime    = 300.0;
    double      areaX      = 2000.0;
    double      areaY      = 2000.0;
    double      uavAltMin  = 50.0;
    double      uavAltMax  = 120.0;
    std::string csvFile    = "results/summary.csv";

    // Shared Q-learning framework (Bang 6): same for QMAODV and QS-QMAODV.
    double qAlpha   = 0.5;
    double qGamma   = 0.9;
    double qEpsilon = 0.5;

    // QMAODV reward weights (Bang 6: r = 0.6*ACK + 0.4*1/(delay+1)).
    double qmRewardW1 = 0.6;
    double qmRewardW2 = 0.4;

    // QS-QMAODV cross-layer reward weights (Bang 6b defaults).
    double qsRewardW1 = 0.45;
    double qsRewardW2 = 0.45;
    double qsRewardW3 = 0.10;

    CommandLine cmd(__FILE__);
    cmd.AddValue("scenario", "1=Normal, 2=Peak Hour, 3=Emergency", scenario);
    cmd.AddValue("protocol", "AODV|PMAODV|QMAODV|QSQMAODV", protocol);
    cmd.AddValue("seed", "RNG run number", seed);
    cmd.AddValue("simTime", "Simulation time (s)", simTime);
    cmd.AddValue("csvFile", "Output CSV file (appended)", csvFile);
    cmd.AddValue("qAlpha", "Q-learning rate (QMAODV & QS-QMAODV)", qAlpha);
    cmd.AddValue("qGamma", "Q-learning discount (QMAODV & QS-QMAODV)", qGamma);
    cmd.AddValue("qEpsilon", "Q-learning initial epsilon (QMAODV & QS-QMAODV)", qEpsilon);
    cmd.Parse(argc, argv);

    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(seed);

    ScenarioParams sp = GetScenarioParams(scenario);
    uint32_t numNodes = sp.numUav + sp.numSensor + sp.numCamera + sp.numVehicle + sp.numGateway;

    std::cout << "=== smart-city-sim === scenario=" << scenario << " (" << sp.name << ")"
              << " protocol=" << protocol << " seed=" << seed << " N=" << numNodes << "\n";

    // ====== Nodes: grouped, then combined in a fixed index order ======
    NodeContainer uavNodes, sensorNodes, cameraNodes, vehicleNodes, gatewayNodes;
    uavNodes.Create(sp.numUav);
    sensorNodes.Create(sp.numSensor);
    cameraNodes.Create(sp.numCamera);
    vehicleNodes.Create(sp.numVehicle);
    gatewayNodes.Create(sp.numGateway);

    NodeContainer allNodes;
    allNodes.Add(uavNodes);
    allNodes.Add(sensorNodes);
    allNodes.Add(cameraNodes);
    allNodes.Add(vehicleNodes);
    allNodes.Add(gatewayNodes);

    std::set<uint32_t> aerialIds;
    for (auto it = uavNodes.Begin(); it != uavNodes.End(); ++it)
    {
        aerialIds.insert((*it)->GetId());
    }

    // ====== WiFi 802.11g adhoc, 54 Mbps fixed rate (spec Bang 4: "802.11n, 54 Mbps";
    // 54 Mbps OFDM is the literal 802.11g rate used here for a reproducible fixed PHY rate) ======
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode", StringValue("ErpOfdmRate54Mbps"),
                                 "ControlMode", StringValue("ErpOfdmRate54Mbps"));

    Ptr<SmartCityPropagationLossModel> lossModel = CreateObject<SmartCityPropagationLossModel>();
    lossModel->SetAerialNodeIds(aerialIds);
    Ptr<YansWifiChannel> channel = CreateObject<YansWifiChannel>();
    channel->SetPropagationDelayModel(CreateObject<ConstantSpeedPropagationDelayModel>());
    channel->SetPropagationLossModel(lossModel);

    YansWifiPhyHelper wifiPhy;
    wifiPhy.SetChannel(channel);
    WifiMacHelper wifiMac;
    wifiMac.SetType("ns3::AdhocWifiMac");
    NetDeviceContainer devices = wifi.Install(wifiPhy, wifiMac, allNodes);

    // ====== Mobility ======
    MobilityHelper uavMobility;
    std::ostringstream velStr, xStr, yStr, zStr;
    velStr << "ns3::UniformRandomVariable[Min=" << sp.speedMin << "|Max=" << sp.speedMax << "]";
    xStr << "ns3::UniformRandomVariable[Min=0|Max=" << areaX << "]";
    yStr << "ns3::UniformRandomVariable[Min=0|Max=" << areaY << "]";
    zStr << "ns3::UniformRandomVariable[Min=" << uavAltMin << "|Max=" << uavAltMax << "]";
    uavMobility.SetPositionAllocator("ns3::RandomBoxPositionAllocator",
                                     "X", StringValue(xStr.str()),
                                     "Y", StringValue(yStr.str()),
                                     "Z", StringValue(zStr.str()));
    uavMobility.SetMobilityModel(
        "ns3::GaussMarkovMobilityModel",
        "Bounds", BoxValue(Box(0, areaX, 0, areaY, uavAltMin, uavAltMax)),
        "TimeStep", TimeValue(Seconds(0.5)),
        "Alpha", DoubleValue(0.85),
        "MeanVelocity", StringValue(velStr.str()),
        "MeanDirection", StringValue("ns3::UniformRandomVariable[Min=0|Max=6.283185307]"),
        "MeanPitch", StringValue("ns3::UniformRandomVariable[Min=-0.05|Max=0.05]"),
        "NormalVelocity", StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=1.0|Bound=2.0]"),
        "NormalDirection", StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.2|Bound=0.4]"),
        "NormalPitch", StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.02|Bound=0.04]"));
    uavMobility.Install(uavNodes);

    MobilityHelper vehicleMobility;
    std::ostringstream vehVelStr;
    vehVelStr << "ns3::UniformRandomVariable[Min=" << sp.speedMin << "|Max=" << sp.speedMax << "]";
    // RandomWaypointMobilityModel's "PositionAllocator" attribute needs an actual
    // Ptr<PositionAllocator> instance (PointerValue), not a TypeId name string —
    // build it explicitly via ObjectFactory and reuse it for the initial placement too.
    ObjectFactory vehPosFactory;
    vehPosFactory.SetTypeId("ns3::RandomRectanglePositionAllocator");
    vehPosFactory.Set("X", StringValue(xStr.str()));
    vehPosFactory.Set("Y", StringValue(yStr.str()));
    Ptr<PositionAllocator> vehPosAlloc = vehPosFactory.Create<PositionAllocator>();
    vehicleMobility.SetPositionAllocator(vehPosAlloc);
    vehicleMobility.SetMobilityModel(
        "ns3::RandomWaypointMobilityModel",
        "Speed", StringValue(vehVelStr.str()),
        "Pause", StringValue("ns3::ConstantRandomVariable[Constant=0.0]"),
        "PositionAllocator", PointerValue(vehPosAlloc));
    vehicleMobility.Install(vehicleNodes);

    // Static node types (sensor/camera/gateway) laid out on a grid, per spec Bang 4.
    MobilityHelper staticMobility;
    staticMobility.SetPositionAllocator("ns3::GridPositionAllocator",
                                        "MinX", DoubleValue(0.0),
                                        "MinY", DoubleValue(0.0),
                                        "DeltaX", DoubleValue(areaX / 10.0),
                                        "DeltaY", DoubleValue(areaY / 10.0),
                                        "GridWidth", UintegerValue(10),
                                        "LayoutType", StringValue("RowFirst"));
    staticMobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    NodeContainer staticNodes;
    staticNodes.Add(sensorNodes);
    staticNodes.Add(cameraNodes);
    staticNodes.Add(gatewayNodes);
    staticMobility.Install(staticNodes);

    // ====== Internet stack + routing protocol ======
    InternetStackHelper internet;
    if (protocol == "AODV")
    {
        AodvHelper aodv;
        internet.SetRoutingHelper(aodv);
    }
    else if (protocol == "PMAODV")
    {
        PmaodvHelper pmaodv;
        internet.SetRoutingHelper(pmaodv);
    }
    else if (protocol == "QMAODV")
    {
        // QMAODV = qsqmaodv module with w3=0 and all cross-layer mechanisms disabled.
        QsqmaodvHelper qsqmaodv;
        qsqmaodv.Set("Alpha", DoubleValue(qAlpha));
        qsqmaodv.Set("Gamma", DoubleValue(qGamma));
        qsqmaodv.Set("Epsilon", DoubleValue(qEpsilon));
        qsqmaodv.Set("RewardW1", DoubleValue(qmRewardW1));
        qsqmaodv.Set("RewardW2", DoubleValue(qmRewardW2));
        qsqmaodv.Set("RewardW3", DoubleValue(0.0));
        qsqmaodv.Set("EnableDecay", BooleanValue(false));
        qsqmaodv.Set("AdaptiveW3", BooleanValue(false));
        qsqmaodv.Set("TrendEps", BooleanValue(false));
        internet.SetRoutingHelper(qsqmaodv);
    }
    else if (protocol == "QSQMAODV")
    {
        QsqmaodvHelper qsqmaodv;
        qsqmaodv.Set("Alpha", DoubleValue(qAlpha));
        qsqmaodv.Set("Gamma", DoubleValue(qGamma));
        qsqmaodv.Set("Epsilon", DoubleValue(qEpsilon));
        qsqmaodv.Set("RewardW1", DoubleValue(qsRewardW1));
        qsqmaodv.Set("RewardW2", DoubleValue(qsRewardW2));
        qsqmaodv.Set("RewardW3", DoubleValue(qsRewardW3));
        qsqmaodv.Set("EnableDecay", BooleanValue(true));
        qsqmaodv.Set("AdaptiveW3", BooleanValue(true));
        qsqmaodv.Set("TrendEps", BooleanValue(true));
        internet.SetRoutingHelper(qsqmaodv);
    }
    else
    {
        NS_FATAL_ERROR("Unknown --protocol=" << protocol << ". Use AODV, PMAODV, QMAODV, or QSQMAODV.");
    }
    internet.Install(allNodes);

    Ipv4AddressHelper addresses;
    addresses.SetBase("10.0.0.0", "255.0.0.0");
    Ipv4InterfaceContainer interfaces = addresses.Assign(devices);

    // ====== RRT trace hook (QMAODV/QSQMAODV only — see qsqmaodv-routing-protocol.h) ======
    if (protocol == "QMAODV" || protocol == "QSQMAODV")
    {
        Config::ConnectWithoutContextFailSafe(
            "/NodeList/*/$ns3::qsqmaodv::RoutingProtocol/RouteRecoveryTime",
            MakeCallback(&RrtTraceSink));
    }

    // ====== Traffic: 3 service types on distinct ports (spec 3.2) ======
    uint32_t gwBase = sp.numUav + sp.numSensor + sp.numCamera + sp.numVehicle; // index of gateway 0 in allNodes
    auto GatewayAddr = [&](size_t i) {
        return interfaces.GetAddress(gwBase + (i % sp.numGateway));
    };

    ApplicationContainer sinkApps;
    for (uint32_t g = 0; g < sp.numGateway; ++g)
    {
        for (uint16_t port : {kSensorPort, kCameraPort, kEmergencyPort})
        {
            PacketSinkHelper sink("ns3::UdpSocketFactory",
                                  InetSocketAddress(Ipv4Address::GetAny(), port));
            sinkApps.Add(sink.Install(gatewayNodes.Get(g)));
        }
    }
    sinkApps.Start(Seconds(0.0));
    sinkApps.Stop(Seconds(simTime));

    // Environmental sensors: 256B @ 2 pkt/s, continuously on.
    {
        uint64_t bps = 256ULL * 8 * 2;
        size_t idx = 0;
        for (auto it = sensorNodes.Begin(); it != sensorNodes.End(); ++it, ++idx)
        {
            OnOffHelper app("ns3::UdpSocketFactory",
                            InetSocketAddress(GatewayAddr(idx), kSensorPort));
            app.SetConstantRate(DataRate(bps), 256);
            ApplicationContainer a = app.Install(*it);
            a.Start(Seconds(1.0 + idx * 0.01));
            a.Stop(Seconds(simTime));
        }
    }

    // Camera surveillance: 1024B @ 10 pkt/s, continuously on.
    {
        uint64_t bps = 1024ULL * 8 * 10;
        size_t idx = 0;
        for (auto it = cameraNodes.Begin(); it != cameraNodes.End(); ++it, ++idx)
        {
            OnOffHelper app("ns3::UdpSocketFactory",
                            InetSocketAddress(GatewayAddr(idx), kCameraPort));
            app.SetConstantRate(DataRate(bps), 1024);
            ApplicationContainer a = app.Install(*it);
            a.Start(Seconds(1.0 + idx * 0.01));
            a.Stop(Seconds(simTime));
        }
    }

    // Emergency alerts: 512B bursts, On~0.5s / Off~5s, from vehicle nodes.
    {
        uint64_t bps = 512ULL * 8 * 20; // rate while a burst is "on"
        size_t idx = 0;
        for (auto it = vehicleNodes.Begin(); it != vehicleNodes.End(); ++it, ++idx)
        {
            OnOffHelper app("ns3::UdpSocketFactory",
                            InetSocketAddress(GatewayAddr(idx), kEmergencyPort));
            // SetConstantRate() resets OnTime/OffTime to always-on, so it must run
            // BEFORE the burst pattern is applied, not after.
            app.SetConstantRate(DataRate(bps), 512);
            app.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=0.5]"));
            app.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=5.0]"));
            ApplicationContainer a = app.Install(*it);
            a.Start(Seconds(2.0 + idx * 0.01));
            a.Stop(Seconds(simTime));
        }
    }

    // ====== FlowMonitor ======
    FlowMonitorHelper fmHelper;
    Ptr<FlowMonitor> flowMon = fmHelper.InstallAll();

    Simulator::Stop(Seconds(simTime));
    Simulator::Run();

    // ====== Metrics: per-service PDR / delay / throughput + overhead/NRL ======
    flowMon->CheckForLostPackets();
    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(fmHelper.GetClassifier());
    FlowMonitor::FlowStatsContainer stats = flowMon->GetFlowStats();

    struct ServiceAgg
    {
        double txPkts = 0, rxPkts = 0, rxBytes = 0, delaySum = 0;
        uint32_t flows = 0;
    };
    ServiceAgg sensorAgg, cameraAgg, emergencyAgg;
    double ctrlPkts = 0, ctrlBytes = 0;

    for (auto& kv : stats)
    {
        Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(kv.first);
        const FlowMonitor::FlowStats& fs = kv.second;

        if (IsControlPort(t.destinationPort) || IsControlPort(t.sourcePort))
        {
            ctrlPkts += fs.txPackets;
            ctrlBytes += fs.txBytes;
            continue;
        }

        ServiceAgg* agg = nullptr;
        if (t.destinationPort == kSensorPort) agg = &sensorAgg;
        else if (t.destinationPort == kCameraPort) agg = &cameraAgg;
        else if (t.destinationPort == kEmergencyPort) agg = &emergencyAgg;
        if (!agg) continue;

        agg->txPkts += fs.txPackets;
        agg->rxPkts += fs.rxPackets;
        agg->rxBytes += fs.rxBytes;
        if (fs.rxPackets > 0)
        {
            agg->delaySum += fs.delaySum.GetSeconds() / fs.rxPackets;
            ++agg->flows;
        }
    }

    auto pdr = [](const ServiceAgg& a) { return a.txPkts > 0 ? a.rxPkts / a.txPkts * 100.0 : 0.0; };
    auto delayMs = [](const ServiceAgg& a) { return a.flows > 0 ? a.delaySum / a.flows * 1000.0 : 0.0; };
    auto tputKbps = [&](const ServiceAgg& a) { return a.rxBytes * 8.0 / simTime / 1000.0; };

    double totalTx = sensorAgg.txPkts + cameraAgg.txPkts + emergencyAgg.txPkts;
    double totalRx = sensorAgg.rxPkts + cameraAgg.rxPkts + emergencyAgg.rxPkts;
    double totalRxBytes = sensorAgg.rxBytes + cameraAgg.rxBytes + emergencyAgg.rxBytes;
    double pdrOverall = totalTx > 0 ? totalRx / totalTx * 100.0 : 0.0;
    // NRL = CtrlBytes / (RxPackets * avg packet size), normalized routing load per spec Bang 7.
    double nrl = totalRxBytes > 0 ? ctrlBytes / totalRxBytes * 100.0 : 0.0;

    double rrtMean = 0, rrtMin = 0, rrtMax = 0;
    if (!g_rrtSamplesMs.empty())
    {
        rrtMin = rrtMax = g_rrtSamplesMs[0];
        for (double v : g_rrtSamplesMs)
        {
            rrtMean += v;
            rrtMin = std::min(rrtMin, v);
            rrtMax = std::max(rrtMax, v);
        }
        rrtMean /= g_rrtSamplesMs.size();
    }

    std::cout << std::fixed << std::setprecision(4)
              << "PDR overall   : " << pdrOverall << " %\n"
              << "NRL           : " << nrl << " %\n"
              << "RRT mean      : " << rrtMean << " ms (" << g_rrtSamplesMs.size() << " samples)\n";

    // ====== CSV ======
    bool newFile = !std::ifstream(csvFile).good();
    std::ofstream ofs(csvFile, std::ios::app);
    if (newFile)
    {
        ofs << "Scenario,Protocol,Seed,SimTime,NumNodes,"
               "PDR_Sensor,PDR_Camera,PDR_Emergency,PDR_Overall,"
               "Delay_Sensor_ms,Delay_Camera_ms,Delay_Emergency_ms,"
               "Throughput_Sensor_kbps,Throughput_Camera_kbps,Throughput_Emergency_kbps,"
               "CtrlPackets,CtrlBytes,NRL,"
               "RRT_Mean_ms,RRT_Min_ms,RRT_Max_ms,RRT_Samples\n";
    }
    ofs << std::fixed << std::setprecision(6)
        << scenario << "," << protocol << "," << seed << "," << simTime << "," << numNodes << ","
        << pdr(sensorAgg) << "," << pdr(cameraAgg) << "," << pdr(emergencyAgg) << "," << pdrOverall << ","
        << delayMs(sensorAgg) << "," << delayMs(cameraAgg) << "," << delayMs(emergencyAgg) << ","
        << tputKbps(sensorAgg) << "," << tputKbps(cameraAgg) << "," << tputKbps(emergencyAgg) << ","
        << (uint64_t)ctrlPkts << "," << (uint64_t)ctrlBytes << "," << nrl << ","
        << rrtMean << "," << rrtMin << "," << rrtMax << "," << g_rrtSamplesMs.size() << "\n";
    ofs.close();

    Simulator::Destroy();
    NS_LOG_UNCOND("[" << protocol << "] scenario " << scenario << " done -> " << csvFile);
    return 0;
}
