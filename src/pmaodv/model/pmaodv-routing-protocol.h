/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/**
 * PLACEHOLDER MODULE — PMAODV real source not yet integrated.
 *
 * This class exists only so scratch/smart-city-sim.cc compiles with
 * --protocol=PMAODV wired up. It intentionally aborts at Create() time
 * with a message pointing at where the real module needs to come from.
 *
 * PMAODV (Probabilistic Multipath AODV) is prior published work of the
 * research group; its NS-3 module source is not present in any git repo
 * examined so far and is believed to exist only inside an existing NS-3
 * install on the VM (e.g. ~/ns-allinone-3.40/ns-3.40/src/pmaodv). Replace
 * the contents of this src/pmaodv/ directory with the real module
 * (helper + model .h/.cc) once it has been exported from the VM.
 */
#ifndef PMAODV_ROUTING_PROTOCOL_H
#define PMAODV_ROUTING_PROTOCOL_H

#include "ns3/ipv4-routing-protocol.h"

namespace ns3
{
namespace pmaodv
{

/**
 * \ingroup pmaodv
 * \brief Placeholder for the real PMAODV routing protocol (source pending).
 */
class RoutingProtocol : public Ipv4RoutingProtocol
{
  public:
    static TypeId GetTypeId();

    RoutingProtocol();
    ~RoutingProtocol() override;

    Ptr<Ipv4Route> RouteOutput(Ptr<Packet> p,
                               const Ipv4Header& header,
                               Ptr<NetDevice> oif,
                               Socket::SocketErrno& sockerr) override;

    bool RouteInput(Ptr<const Packet> p,
                    const Ipv4Header& header,
                    Ptr<const NetDevice> idev,
                    const UnicastForwardCallback& ucb,
                    const MulticastForwardCallback& mcb,
                    const LocalDeliverCallback& lcb,
                    const ErrorCallback& ecb) override;

    void NotifyInterfaceUp(uint32_t interface) override;
    void NotifyInterfaceDown(uint32_t interface) override;
    void NotifyAddAddress(uint32_t interface, Ipv4InterfaceAddress address) override;
    void NotifyRemoveAddress(uint32_t interface, Ipv4InterfaceAddress address) override;
    void SetIpv4(Ptr<Ipv4> ipv4) override;
    void PrintRoutingTable(Ptr<OutputStreamWrapper> stream,
                           Time::Unit unit = Time::S) const override;
};

} // namespace pmaodv
} // namespace ns3

#endif /* PMAODV_ROUTING_PROTOCOL_H */
