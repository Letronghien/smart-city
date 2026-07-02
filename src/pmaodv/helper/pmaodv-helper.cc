/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
#include "pmaodv-helper.h"

#include "../model/pmaodv-routing-protocol.h"

namespace ns3
{

PmaodvHelper::PmaodvHelper()
{
    m_agentFactory.SetTypeId("ns3::pmaodv::RoutingProtocol");
}

PmaodvHelper*
PmaodvHelper::Copy() const
{
    return new PmaodvHelper(*this);
}

Ptr<Ipv4RoutingProtocol>
PmaodvHelper::Create(Ptr<Node> node) const
{
    Ptr<pmaodv::RoutingProtocol> agent = m_agentFactory.Create<pmaodv::RoutingProtocol>();
    node->AggregateObject(agent);
    return agent;
}

void
PmaodvHelper::Set(std::string name, const AttributeValue& value)
{
    m_agentFactory.Set(name, value);
}

} // namespace ns3
