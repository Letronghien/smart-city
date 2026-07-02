/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
#include "qsqmaodv-helper.h"
#include "../model/qsqmaodv-routing-protocol.h"
#include "ns3/ipv4-list-routing.h"
#include "ns3/names.h"
#include "ns3/node-list.h"
#include "ns3/ptr.h"

namespace ns3
{

QsqmaodvHelper::QsqmaodvHelper()
{
    m_agentFactory.SetTypeId("ns3::qsqmaodv::RoutingProtocol");
}

QsqmaodvHelper* QsqmaodvHelper::Copy() const
{
    return new QsqmaodvHelper(*this);
}

Ptr<Ipv4RoutingProtocol> QsqmaodvHelper::Create(Ptr<Node> node) const
{
    Ptr<qsqmaodv::RoutingProtocol> agent =
        m_agentFactory.Create<qsqmaodv::RoutingProtocol>();
    node->AggregateObject(agent);
    return agent;
}

void QsqmaodvHelper::Set(std::string name, const AttributeValue& value)
{
    m_agentFactory.Set(name, value);
}

} // namespace ns3
