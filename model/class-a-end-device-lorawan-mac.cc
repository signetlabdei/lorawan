/*
 * Copyright (c) 2017 University of Padova
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Davide Magrin <magrinda@dei.unipd.it>
 *         Martina Capuzzo <capuzzom@dei.unipd.it>
 *
 * Modified by: Peggy Anderson <peggy.anderson@usask.ca>
 *              qiuyukang <b612n@qq.com>
 */

#include "class-a-end-device-lorawan-mac.h"

#include "end-device-lora-phy.h"
#include "lora-tag.h"

#include "ns3/log.h"
#include "ns3/simulator.h"

namespace ns3
{
namespace lorawan
{

NS_LOG_COMPONENT_DEFINE("ClassAEndDeviceLorawanMac");

NS_OBJECT_ENSURE_REGISTERED(ClassAEndDeviceLorawanMac);

TypeId
ClassAEndDeviceLorawanMac::GetTypeId()
{
    static TypeId tid = TypeId("ns3::ClassAEndDeviceLorawanMac")
                            .SetParent<EndDeviceLorawanMac>()
                            .SetGroupName("lorawan")
                            .AddConstructor<ClassAEndDeviceLorawanMac>();
    return tid;
}

ClassAEndDeviceLorawanMac::ClassAEndDeviceLorawanMac()
    : // LoraWAN defaults
      m_receiveDelay1(Seconds(1)),
      m_rx1DrOffset(0),
      m_receiveDelay2(Seconds(2)),
      m_busy(false)
{
    NS_LOG_FUNCTION(this);
    // Void the RX2 event
    m_secondReceiveWindow = EventId();
    m_secondReceiveWindow.Cancel();
}

ClassAEndDeviceLorawanMac::~ClassAEndDeviceLorawanMac()
{
    NS_LOG_FUNCTION_NOARGS();
}

uint8_t
ClassAEndDeviceLorawanMac::GetFirstReceiveWindowDataRate()
{
    return m_replyDataRateMatrix.at(m_dataRate).at(m_rx1DrOffset);
}

void
ClassAEndDeviceLorawanMac::SetSecondReceiveWindowDataRate(uint8_t dataRate)
{
    m_secondReceiveWindowDataRate = dataRate;
}

uint8_t
ClassAEndDeviceLorawanMac::GetSecondReceiveWindowDataRate() const
{
    return m_secondReceiveWindowDataRate;
}

void
ClassAEndDeviceLorawanMac::SetSecondReceiveWindowFrequency(uint32_t frequencyHz)
{
    m_secondReceiveWindowFrequencyHz = frequencyHz;
}

uint32_t
ClassAEndDeviceLorawanMac::GetSecondReceiveWindowFrequency() const
{
    return m_secondReceiveWindowFrequencyHz;
}

Time
ClassAEndDeviceLorawanMac::GetNextClassTransmissionDelay() const
{
    NS_LOG_FUNCTION(this);
    if (m_busy) // device is in the process of sending and opening RX windows
    {
        NS_LOG_WARN("Attempting to send when device is still busy, postponed by 5s.");
        return Seconds(5);
    }
    return Time();
}

void
ClassAEndDeviceLorawanMac::SendToPhy(Ptr<Packet> packetToSend)
{
    NS_LOG_DEBUG("PacketToSend: " << packetToSend);

    // Lock the MAC layer during the TX -> RX1 -> RX2 process
    NS_ASSERT_MSG(!m_busy, "Trying to send while device is already marked busy");
    m_busy = true;

    /////////////////////////
    // Prepare TX parameters
    /////////////////////////

    auto sf = GetSfFromDataRate(m_dataRate);
    auto bw = GetBandwidthFromDataRate(m_dataRate);
    // see SX1272/73 Datasheet, Section 4.1.1.6, Rev. 4, Jan. 2019
    auto ldro = bool((sf == 11 || sf == 12) && bw == 125'000);

    // Craft LoraTxParameters object
    LoraTxParameters params;
    params.spreadingFactor = sf;
    params.bandwidthHz = bw;
    params.codingRate = m_codingRate;
    params.lowDataRateOptimize = ldro;
    params.preambleLenSymb = m_nPreambleSymbols;
    params.implicitHeader = m_headerDisabled;
    params.crcEnabled = true;

    // Select random frequency channel
    Ptr<LogicalLoraChannel> txChannel = GetRandomChannelForTx();

    ///////////////////////////////////////////////
    // Register packet transmission for duty cycle
    ///////////////////////////////////////////////

    // Compute tx duration for duty-cycle management
    Time duration = LoraPhy::GetTimeOnAir(packetToSend->GetSize(), params);
    // Register the tx duration into the LogicalLoraChannelHelper
    m_channelHelper->AddEvent(duration, txChannel);
    // Store tx duration and current time for aggregated duty-cycle computation
    m_lastTxDuration = duration;
    m_lastTxStartTime = Now();

    /////////////////////////////////////////
    // Store dynamic RX1 window parameters //
    /////////////////////////////////////////

    // Switch the PHY to the channel so that it will listen here for downlink
    m_firstReceiveWindowFrequencyHz = txChannel->GetFrequency();

    /////////////////////
    // Init transmission
    /////////////////////

    // Check that the PHY layer is in an expected state
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::SLEEP ||
                      phyState == EndDeviceLoraPhy::State::STANDBY,
                  "Busy PHY device (not in SLEEP or STANDBY state): phyState=" << phyState);
    // Wake up PHY layer and directly send the packet
    m_phy->Send(packetToSend, txChannel->GetFrequency(), IQPolarity::UP, params, m_txPowerDbm);
}

void
ClassAEndDeviceLorawanMac::TxFinished(Ptr<const Packet> packet)
{
    NS_LOG_FUNCTION(this << packet);
    // We should always be in STANDBY mode at this point, as this function is meant to be
    // invoked as a callback by the PHY on transmission end
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::STANDBY,
                  "Unexpected PHY state on TX conclusion: phyState=" << phyState);
    // Switch the PHY to sleep
    DynamicCast<EndDeviceLoraPhy>(m_phy)->SetSleepMode();

    // Schedule the opening of the first receive window
    Simulator::Schedule(m_receiveDelay1, &ClassAEndDeviceLorawanMac::OpenFirstReceiveWindow, this);

    // Schedule the opening of the second receive window
    m_secondReceiveWindow = Simulator::Schedule(m_receiveDelay2,
                                                &ClassAEndDeviceLorawanMac::OpenSecondReceiveWindow,
                                                this);
}

void
ClassAEndDeviceLorawanMac::OpenFirstReceiveWindow()
{
    NS_LOG_FUNCTION(this);
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    if (phyState == EndDeviceLoraPhy::State::OFF)
    {
        NS_LOG_DEBUG("Receive windows canceled because PHY device is OFF");
        m_secondReceiveWindow.Cancel();
        return;
    }
    // We should always be in SLEEP mode at this point
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::SLEEP,
                  "Unexpected PHY state on RX1 opening: phyState=" << phyState);

    // Gather the parameters required for the first reception window
    auto rx1DataRate = GetFirstReceiveWindowDataRate();
    NS_LOG_DEBUG("m_dataRate=" << unsigned(m_dataRate)
                               << ", m_rx1DrOffset=" << unsigned(m_rx1DrOffset)
                               << ", rx1DataRate=" << unsigned(rx1DataRate));
    // Request a timed reception from the PHY
    DynamicCast<EndDeviceLoraPhy>(m_phy)->ReceiveSingle(
        m_firstReceiveWindowFrequencyHz,
        IQPolarity::DOWN,
        GetSfFromDataRate(rx1DataRate),
        GetBandwidthFromDataRate(rx1DataRate),
        m_receiveWindowDurationInSymbols,
        MakeCallback(&ClassAEndDeviceLorawanMac::CloseFirstReceiveWindow, this));
}

void
ClassAEndDeviceLorawanMac::CloseFirstReceiveWindow()
{
    NS_LOG_FUNCTION(this);
    // We should always be in STANDBY mode at this point, as this function is meant to be
    // invoked as a callback by the PHY on reception timeout
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::STANDBY,
                  "Unexpected PHY state on RX1 closure: phyState=" << phyState);
    DynamicCast<EndDeviceLoraPhy>(m_phy)->SetSleepMode();
}

void
ClassAEndDeviceLorawanMac::OpenSecondReceiveWindow()
{
    NS_LOG_FUNCTION(this);
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    if (phyState == EndDeviceLoraPhy::State::OFF)
    {
        NS_LOG_DEBUG("Second receive window canceled because PHY device is OFF");
        return;
    }
    // Return immediately if a reception started on RX1 has not concluded yet
    else if (phyState == EndDeviceLoraPhy::State::RX_ACTIVE)
    {
        NS_LOG_DEBUG("Active reception in RX1, second reception window canceled");
        return;
    }
    // We should always be in SLEEP mode at this point
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::SLEEP,
                  "Unexpected PHY state on RX2 opening: phyState=" << phyState);

    // Gather the parameters required for the second reception window
    NS_LOG_DEBUG("m_secondReceiveWindowFrequencyHz=" << m_secondReceiveWindowFrequencyHz
                                                     << ", m_secondReceiveWindowDataRate="
                                                     << unsigned(m_secondReceiveWindowDataRate));
    // Request a timed reception from the PHY
    DynamicCast<EndDeviceLoraPhy>(m_phy)->ReceiveSingle(
        m_secondReceiveWindowFrequencyHz,
        IQPolarity::DOWN,
        GetSfFromDataRate(m_secondReceiveWindowDataRate),
        GetBandwidthFromDataRate(m_secondReceiveWindowDataRate),
        m_receiveWindowDurationInSymbols,
        MakeCallback(&ClassAEndDeviceLorawanMac::CloseSecondReceiveWindow, this));
}

void
ClassAEndDeviceLorawanMac::CloseSecondReceiveWindow()
{
    NS_LOG_FUNCTION(this);
    // We should always be in STANDBY mode at this point, as this function is meant to be
    // invoked as a callback by the PHY on reception timeout
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::STANDBY,
                  "Unexpected PHY state on RX2 closure: phyState=" << phyState);
    DynamicCast<EndDeviceLoraPhy>(m_phy)->SetSleepMode();

    // We are here if no reception happened
    ManageRetransmissions(NONE);
    // Open the context to new transmissions
    m_busy = false;
}

void
ClassAEndDeviceLorawanMac::ManageRetransmissions(RxOutcome outcome)
{
    NS_LOG_FUNCTION(this << outcome);

    bool recv = (outcome == RECV || outcome == ACK); // We received something
    bool needsAck = m_txContext.needsAck;            // We were waiting for acknowledgement
    bool gotAck = (outcome == ACK);                  // We got acknowledgement
    bool canReTx = (m_txContext.nbTxLeft > 0 && !m_nextTx.IsPending()); // We can retransmit
    NS_LOG_DEBUG("recv=" << recv << ", needsAck=" << needsAck << ", gotAck=" << gotAck
                         << ", canReTx=" << canReTx);

    // Condition to schedule retransmission:
    // either we did not receive or we weren't acknowledged + we can retransmit
    if ((!recv || (needsAck && !gotAck)) && canReTx)
    {
        if (outcome == RECV)
        {
            NS_LOG_DEBUG("Received packet without ACK: rescheduling transmission.");
        }
        else if (outcome == FAIL)
        {
            NS_LOG_DEBUG("Reception failed: rescheduling transmission.");
        }
        else if (outcome == NONE)
        {
            NS_LOG_DEBUG("No reception initiated by PHY: rescheduling transmission.");
        }
        NS_LOG_INFO("We have " << unsigned(m_txContext.nbTxLeft) << " retransmissions left.");
        double retransmitTimeout = m_uniformRV->GetValue(1, 3);
        PostponeTransmission(Seconds(retransmitTimeout), m_txContext.packet);
        return;
    }

    // Tracing: end of re-transmission process
    uint8_t txs = m_nbTrans - m_txContext.nbTxLeft;
    // Acknowledgement success of confirmed txs
    if (recv && needsAck && gotAck)
    {
        m_confirmedTxOutcomeCallback(txs, true, m_txContext.firstAttempt, m_txContext.packet);
        NS_LOG_DEBUG("Received ACK packet after "
                     << unsigned(txs) << " transmissions: stopping retransmission process");
    }
    // Acknowledgement failure of confirmed txs
    // (either exhausted all reTxs or new pkt scheduled while busy)
    else if (needsAck && !gotAck && !canReTx)
    {
        m_confirmedTxOutcomeCallback(txs, false, m_txContext.firstAttempt, m_txContext.packet);
        NS_LOG_DEBUG("Ack failure: no more retransmission opportunities. Used "
                     << unsigned(txs) << " transmissions.");
    }

    // Exhaust remaining re-transmissions
    m_txContext.nbTxLeft = 0;

    // Update uplink frame counter
    m_fCnt++;
    // Update ADRACKCnt only if nothing was received
    if (!recv)
    {
        m_adrAckCnt++;
    }
}

void
ClassAEndDeviceLorawanMac::Receive(Ptr<const Packet> packet)
{
    NS_LOG_FUNCTION(this << packet);

    // We should always be in STANDBY mode at this point, as this function is meant to be invoked as
    // a callback by the PHY on reception end
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::STANDBY,
                  "Unexpected PHY state on RX end: phyState=" << phyState);

    // Work on a copy of the packet
    Ptr<Packet> packetCopy = packet->Copy();

    // Remove simulated MIC (currently we do not check it)
    packetCopy->RemoveAtEnd(4);

    // Remove the Mac Header to get some information
    LorawanMacHeader mHdr;
    packetCopy->RemoveHeader(mHdr);
    NS_ASSERT_MSG(!mHdr.IsUplink(), "Received uplink package, check PHY polarity");
    NS_LOG_DEBUG("Downlink Mac Header: " << mHdr);
    // Remove the Frame Header
    LoraFrameHeader fHdr;
    fHdr.SetAsDownlink();
    packetCopy->RemoveHeader(fHdr);
    NS_LOG_DEBUG("Downlink Frame Header: " << fHdr);

    /// TODO: early packet filtering at PHY layer

    // Determine whether this packet is for us
    if (m_address != fHdr.GetAddress())
    {
        NS_LOG_DEBUG("The message is intended for another recipient.");
        FailedReception(packet);
        return;
    }

    // Set PHY to sleep
    DynamicCast<EndDeviceLoraPhy>(m_phy)->SetSleepMode();

    NS_LOG_INFO("The message is for us!");
    // If it exists, cancel the second receive window event
    m_secondReceiveWindow.Cancel();
    // Open the context to new transmissions
    m_busy = false;
    // Reset ADR backoff counter
    m_adrAckCnt = 0;
    // Clear commands to be re-sent until downlink rx (i.e., RXParamSetupAns,
    // RXTimingSetupAns, TXParamSetupAns, and DlChannelAns)
    m_macCommandList.clear();

    // Link quality metadata
    LoraTag tag;
    packet->PeekPacketTag(tag);
    /// @see ns3::lorawan::AdrComponent::RxPowerToSNR
    m_lastRxSnr = tag.GetReceivePower() + 174 - 10 * log10(125000) - 6;

    // Parse the MAC commands
    ApplyMACCommands(fHdr);
    // Manage acknowledgement and retransmission
    ManageRetransmissions(fHdr.GetAck() ? ACK : RECV);

    // Pass the packet up to the NetDevice
    if (!m_receiveCallback.IsNull())
    {
        m_receiveCallback(packetCopy);
    }
    // Call the trace source
    m_receivedPacket(packet);
}

void
ClassAEndDeviceLorawanMac::FailedReception(Ptr<const Packet> packet)
{
    NS_LOG_FUNCTION(this << packet);
    // We should always be in STANDBY mode at this point, as this function is meant to be
    // invoked as a callback by the PHY on reception end
    auto phyState = DynamicCast<EndDeviceLoraPhy>(m_phy)->GetState();
    NS_ASSERT_MSG(phyState == EndDeviceLoraPhy::State::STANDBY,
                  "Unexpected PHY state on RX end: phyState=" << phyState);
    // Switch to sleep after a failed reception
    DynamicCast<EndDeviceLoraPhy>(m_phy)->SetSleepMode();

    // Nothing valid was received; if we are past the 2nd RX window, we can reschedule
    if (m_secondReceiveWindow.IsExpired())
    {
        ManageRetransmissions(FAIL);
        // Open the context to new transmissions
        m_busy = false;
    }
}

void
ClassAEndDeviceLorawanMac::OnRxParamSetupReq(uint8_t rx1DrOffset,
                                             uint8_t rx2DataRate,
                                             double frequencyHz)
{
    NS_LOG_FUNCTION(this << unsigned(rx1DrOffset) << unsigned(rx2DataRate)
                         << uint32_t(frequencyHz));

    // Adapted from: github.com/Lora-net/SWL2001.git v4.3.1
    // For the time being, this implementation is valid for the EU868 region

    bool rx1DrOffsetAck = true;
    bool rx2DataRateAck = true;
    bool channelAck = true;

    if (rx1DrOffset >= m_replyDataRateMatrix.at(m_dataRate).size())
    {
        NS_LOG_WARN("Invalid rx1DrOffset");
        rx1DrOffsetAck = false;
    }

    if (!GetSfFromDataRate(rx2DataRate) || !GetBandwidthFromDataRate(rx2DataRate))
    {
        NS_LOG_WARN("Invalid rx2DataRate");
        rx2DataRateAck = false;
    }

    if (!m_channelHelper->IsFrequencyValid(frequencyHz))
    {
        NS_LOG_WARN("Invalid rx2 frequency");
        channelAck = false;
    }

    if (rx1DrOffsetAck && rx2DataRateAck && channelAck)
    {
        m_rx1DrOffset = rx1DrOffset;
        m_secondReceiveWindowDataRate = rx2DataRate;
        m_secondReceiveWindowFrequencyHz = frequencyHz;
    }

    NS_LOG_INFO("Adding RxParamSetupAns reply");
    m_macCommandList.emplace_back(
        Create<RxParamSetupAns>(rx1DrOffsetAck, rx2DataRateAck, channelAck));
}

} /* namespace lorawan */
} /* namespace ns3 */
