/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
#ifndef PMAODV_HELPER_H
#define PMAODV_HELPER_H

#include "ns3/ipv4-routing-helper.h"
#include "ns3/node-container.h"
#include "ns3/node.h"
#include "ns3/object-factory.h"

namespace ns3
{

/**
 * \ingroup pmaodv
 * \brief Helper class for the PMAODV routing protocol.
 *
 * PLACEHOLDER: see model/pmaodv-routing-protocol.h. Create() will abort
 * with NS_FATAL_ERROR until the real PMAODV module is dropped in here.
 */
class PmaodvHelper : public Ipv4RoutingHelper
{
  public:
    PmaodvHelper();
    PmaodvHelper* Copy() const override;

    Ptr<Ipv4RoutingProtocol> Create(Ptr<Node> node) const override;

    void Set(std::string name, const AttributeValue& value);

  private:
    ObjectFactory m_agentFactory;
};

} // namespace ns3

#endif /* PMAODV_HELPER_H */
