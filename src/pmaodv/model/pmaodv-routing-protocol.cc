/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
#include "pmaodv-routing-protocol.h"

#include "ns3/fatal-error.h"
#include "ns3/log.h"

namespace ns3
{
namespace pmaodv
{

NS_LOG_COMPONENT_DEFINE("PmaodvRoutingProtocol");

TypeId
RoutingProtocol::GetTypeId()
{
    static TypeId tid = TypeId("ns3::pmaodv::RoutingProtocol")
                             .SetParent<Ipv4RoutingProtocol>()
                             .SetGroupName("Pmaodv")
                             .AddConstructor<RoutingProtocol>();
    return tid;
}

RoutingProtocol::RoutingProtocol()
{
    NS_FATAL_ERROR(
        "PMAODV placeholder: the real PMAODV module source has not been integrated yet. "
        "It is prior published work of the research group and is believed to still live "
        "inside an existing NS-3 install on the VM (e.g. "
        "~/ns-allinone-3.40/ns-3.40/src/pmaodv). Export it from there and replace the "
        "contents of src/pmaodv/ in this project before running --protocol=PMAODV.");
}

RoutingProtocol::~RoutingProtocol()
{
}

Ptr<Ipv4Route>
RoutingProtocol::RouteOutput(Ptr<Packet>, const Ipv4Header&, Ptr<NetDevice>, Socket::SocketErrno&)
{
    return nullptr;
}

bool
RoutingProtocol::RouteInput(Ptr<const Packet>,
                             const Ipv4Header&,
                             Ptr<const NetDevice>,
                             const UnicastForwardCallback&,
                             const MulticastForwardCallback&,
                             const LocalDeliverCallback&,
                             const ErrorCallback&)
{
    return false;
}

void
RoutingProtocol::NotifyInterfaceUp(uint32_t)
{
}

void
RoutingProtocol::NotifyInterfaceDown(uint32_t)
{
}

void
RoutingProtocol::NotifyAddAddress(uint32_t, Ipv4InterfaceAddress)
{
}

void
RoutingProtocol::NotifyRemoveAddress(uint32_t, Ipv4InterfaceAddress)
{
}

void
RoutingProtocol::SetIpv4(Ptr<Ipv4>)
{
}

void
RoutingProtocol::PrintRoutingTable(Ptr<OutputStreamWrapper>, Time::Unit) const
{
}

} // namespace pmaodv
} // namespace ns3
