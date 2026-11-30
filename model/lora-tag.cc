/*
 * Copyright (c) 2017 University of Padova
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Davide Magrin <magrinda@dei.unipd.it>
 */

#include "lora-tag.h"

namespace ns3
{
namespace lorawan
{

NS_OBJECT_ENSURE_REGISTERED(LoraTag);

TypeId
LoraTag::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::LoraTag").SetParent<Tag>().SetGroupName("lorawan").AddConstructor<LoraTag>();
    return tid;
}

TypeId
LoraTag::GetInstanceTypeId() const
{
    return GetTypeId();
}

LoraTag::LoraTag()
    : m_sf(0),
      m_destroyedBy(0),
      m_receivePower(0),
      m_dataRate(0),
      m_frequencyHz(0),
      m_txCrcError(false)
{
}

LoraTag::~LoraTag()
{
}

uint32_t
LoraTag::GetSerializedSize() const
{
    // Each datum about a spreading factor is 1 byte + receivePower (the size of a double) +
    // frequency (4 bytes) + CRC bool in 1 additional byte
    return 3 + sizeof(double) + 4 + 1;
}

void
LoraTag::Serialize(TagBuffer i) const
{
    i.WriteU8(m_sf);
    i.WriteU8(m_destroyedBy);
    i.WriteDouble(m_receivePower);
    i.WriteU8(m_dataRate);
    i.WriteU32(m_frequencyHz);
    i.WriteU8(m_txCrcError);
}

void
LoraTag::Deserialize(TagBuffer i)
{
    m_sf = i.ReadU8();
    m_destroyedBy = i.ReadU8();
    m_receivePower = i.ReadDouble();
    m_dataRate = i.ReadU8();
    m_frequencyHz = i.ReadU32();
    m_txCrcError = i.ReadU8();
}

void
LoraTag::Print(std::ostream& os) const
{
    os << "sf=" << (unsigned)m_sf << ", destroyedBy=" << (unsigned)m_destroyedBy
       << ", receivePower=" << m_receivePower << "dBm, dataRate=" << (unsigned)m_dataRate
       << ", frequencyHz=" << m_frequencyHz << "Hz, txCrcError=" << m_txCrcError;
}

uint8_t
LoraTag::GetSpreadingFactor() const
{
    return m_sf;
}

uint8_t
LoraTag::GetDestroyedBy() const
{
    return m_destroyedBy;
}

double
LoraTag::GetReceivePower() const
{
    return m_receivePower;
}

void
LoraTag::SetDestroyedBy(uint8_t sf)
{
    m_destroyedBy = sf;
}

void
LoraTag::SetSpreadingFactor(uint8_t sf)
{
    m_sf = sf;
}

void
LoraTag::SetReceivePower(double receivePower)
{
    m_receivePower = receivePower;
}

void
LoraTag::SetFrequency(uint32_t frequencyHz)
{
    m_frequencyHz = frequencyHz;
}

uint32_t
LoraTag::GetFrequency() const
{
    return m_frequencyHz;
}

bool
LoraTag::GetTxCrcError() const
{
    return m_txCrcError;
}

void
LoraTag::SetTxCrcError(bool txCrcError)
{
    m_txCrcError = txCrcError;
}

uint8_t
LoraTag::GetDataRate() const
{
    return m_dataRate;
}

void
LoraTag::SetDataRate(uint8_t dataRate)
{
    m_dataRate = dataRate;
}

} // namespace lorawan
} // namespace ns3
