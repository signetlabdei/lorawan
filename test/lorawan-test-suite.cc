/*
 * Copyright (c) 2017 University of Padova
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Davide Magrin <magrinda@dei.unipd.it>
 */

// An essential include is test.h
#include "ns3/basic-energy-source-helper.h"
#include "ns3/constant-position-mobility-model.h"
#include "ns3/log.h"
#include "ns3/propagation-delay-model.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/simulator.h"
#include "ns3/test.h"

// Include headers of classes to test
#include "ns3/class-a-end-device-lorawan-mac.h"
#include "ns3/lora-net-device.h"
#include "ns3/lora-radio-energy-model-helper.h"
#include "ns3/lora-utils.h"
#include "ns3/lorawan-mac-helper.h"
#include "ns3/periodic-sender.h"
#include "ns3/simple-end-device-lora-phy.h"
#include "ns3/simple-gateway-lora-phy.h"

using namespace ns3;
using namespace lorawan;

NS_LOG_COMPONENT_DEFINE("LorawanTestSuite");

/**
 * @ingroup lorawan
 *
 * It tests interference computations in a number of possible scenarios using the
 * LoraInterferenceHelper class
 */
class InterferenceTest : public TestCase
{
  public:
    InterferenceTest();           //!< Default constructor
    ~InterferenceTest() override; //!< Destructor

  private:
    void DoRun() override;
};

// Add some help text to this case to describe what it is intended to test
InterferenceTest::InterferenceTest()
    : TestCase("Verify that LoraInterferenceHelper works as expected")
{
}

// Reminder that the test case should clean up after itself
InterferenceTest::~InterferenceTest()
{
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
InterferenceTest::DoRun()
{
    NS_LOG_DEBUG("InterferenceTest");

    LoraInterferenceHelper interferenceHelper;

    uint32_t frequencyHz = 868100000;
    uint32_t differentFrequencyHz = 868300000;

    Ptr<LoraInterferenceHelper::Event> event;
    Ptr<LoraInterferenceHelper::Event> event1;

    // Test overlap duration
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    event1 = interferenceHelper.Add(Seconds(1), 14, 12, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.GetOverlapTime(event, event1),
                          Seconds(1),
                          "Overlap computation didn't give the expected result");
    interferenceHelper.ClearAllEvents();

    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    event1 = interferenceHelper.Add(Seconds(1.5), 14, 12, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.GetOverlapTime(event, event1),
                          Seconds(1.5),
                          "Overlap computation didn't give the expected result");
    interferenceHelper.ClearAllEvents();

    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    event1 = interferenceHelper.Add(Seconds(3), 14, 12, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.GetOverlapTime(event, event1),
                          Seconds(2),
                          "Overlap computation didn't give the expected result");
    interferenceHelper.ClearAllEvents();

    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    event1 = interferenceHelper.Add(Seconds(2), 14, 12, nullptr, frequencyHz);
    // Because of some strange behavior, this test would get stuck if we used the same syntax of the
    // previous ones. This works instead.
    bool retval = interferenceHelper.GetOverlapTime(event, event1) == Seconds(2);
    NS_TEST_EXPECT_MSG_EQ(retval, true, "Overlap computation didn't give the expected result");
    interferenceHelper.ClearAllEvents();

    // Perfect overlap, packet survives
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14, 12, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    // Perfect overlap, packet survives
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 - 7, 7, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    // Perfect overlap, packet destroyed
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 - 6, 7, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          7,
                          "Packet was not destroyed by interference as expected");
    interferenceHelper.ClearAllEvents();

    // Partial overlap, packet survives
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(1), 14 - 6, 7, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    // Different frequencys
    // Packet would be destroyed if they were on the same frequency, but survives
    // since they are on different frequencies
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14, 7, nullptr, differentFrequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    // Different SFs
    // Packet would be destroyed if they both were SF7, but survives thanks to spreading factor
    // semi-orthogonality
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 16, 8, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    // Spreading factor imperfect orthogonality
    // Different SFs are orthogonal only up to a point
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 17, 8, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          8,
                          "Packet was not destroyed by interference as expected");
    interferenceHelper.ClearAllEvents();

    // If a more 'distant' spreading factor is used, isolation gets better
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 17, 10, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet was destroyed by interference while it should have survived");
    interferenceHelper.ClearAllEvents();

    // Cumulative interference
    // Same spreading factor interference is cumulative
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 16, 8, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 16, 8, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 16, 8, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          8,
                          "Packet was not destroyed by interference as expected");
    interferenceHelper.ClearAllEvents();

    // Cumulative interference
    // Interference is not cumulative between different SFs
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 16, 8, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 16, 9, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 16, 10, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();
}

/**
 * @ingroup lorawan
 *
 * This tests that the CROCE collision matrix is applied by LoraInterferenceHelper
 */
class CroceInterferenceTest : public TestCase
{
  public:
    CroceInterferenceTest();           //!< Default constructor
    ~CroceInterferenceTest() override; //!< Destructor

  private:
    void DoRun() override;
};

CroceInterferenceTest::CroceInterferenceTest()
    : TestCase("Verify that the CROCE collision matrix is applied by LoraInterferenceHelper")
{
}

CroceInterferenceTest::~CroceInterferenceTest()
{
}

void
CroceInterferenceTest::DoRun()
{
    NS_LOG_DEBUG("CroceInterferenceTest");

    auto previousMatrix = LoraInterferenceHelper::collisionMatrix;
    LoraInterferenceHelper::collisionMatrix = LoraInterferenceHelper::CROCE;
    LoraInterferenceHelper interferenceHelper;

    uint32_t frequencyHz = 868100000;
    Ptr<LoraInterferenceHelper::Event> event;

    // Same SF: the packet needs an SIR of at least 1 dB
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 - 1.5, 7, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 - 0.5, 7, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          7,
                          "Packet was not destroyed by interference as expected");
    interferenceHelper.ClearAllEvents();

    // SF7 packet, SF8 interferer: -8 dB (GOURSAUD would allow -16 dB)
    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 7.5, 8, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 8.5, 8, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          8,
                          "Packet was not destroyed by interference as expected");
    interferenceHelper.ClearAllEvents();

    // The matrix is not symmetric: SF12 packet with SF7 interferer needs -25 dB,
    // SF7 packet with SF12 interferer needs -9 dB
    event = interferenceHelper.Add(Seconds(2), 14, 12, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 24.5, 7, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          0,
                          "Packet did not survive interference as expected");
    interferenceHelper.ClearAllEvents();

    event = interferenceHelper.Add(Seconds(2), 14, 12, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 25.5, 7, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          7,
                          "Packet was not destroyed by interference as expected");
    interferenceHelper.ClearAllEvents();

    event = interferenceHelper.Add(Seconds(2), 14, 7, nullptr, frequencyHz);
    interferenceHelper.Add(Seconds(2), 14 + 9.5, 12, nullptr, frequencyHz);
    NS_TEST_EXPECT_MSG_EQ(interferenceHelper.IsDestroyedByInterference(event),
                          12,
                          "Packet was not destroyed by interference as expected");
    interferenceHelper.ClearAllEvents();

    LoraInterferenceHelper::collisionMatrix = previousMatrix;
}

/**
 * @ingroup lorawan
 *
 * It tests LoraDeviceAddress comparison operators overrides and generation of new addresses with
 * LoraDeviceAddressGenerator
 */
class LorawanAddressTest : public TestCase
{
  public:
    LorawanAddressTest();           //!< Default constructor
    ~LorawanAddressTest() override; //!< Destructor

  private:
    void DoRun() override;
};

// Add some help text to this case to describe what it is intended to test
LorawanAddressTest::LorawanAddressTest()
    : TestCase("Verify that LoraDeviceAddress works as expected")
{
}

// Reminder that the test case should clean up after itself
LorawanAddressTest::~LorawanAddressTest()
{
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
LorawanAddressTest::DoRun()
{
    NS_LOG_DEBUG("LorawanAddressTest");

    //////////////////////////////////////
    // Test the LoraDeviceAddress class //
    //////////////////////////////////////

    // Address equality
    LoraDeviceAddress firstAddress(0xFFFFFFFF);
    LoraDeviceAddress secondAddress(0xFFFFFFFF);
    NS_TEST_EXPECT_MSG_EQ((firstAddress == secondAddress), true, "Addresses don't match");

    // Address ordering
    LoraDeviceAddress bigAddress(0xFFFFFF00);
    LoraDeviceAddress smallAddress(0xFFF00000);
    NS_TEST_EXPECT_MSG_EQ((bigAddress > smallAddress),
                          true,
                          "> function for addresses doesn't work correctly");

    // Setting and getting
    LoraDeviceAddress referenceAddress(0xFFFFFFFF);
    LoraDeviceAddress address(0x00000000);
    NS_TEST_EXPECT_MSG_EQ((address != referenceAddress), true, "Different addresses match!");
    address.SetNwkAddr(0xFFFFFFF);
    address.SetNwkID(0b1111111);
    NS_TEST_EXPECT_MSG_EQ((address == referenceAddress),
                          true,
                          "Addresses set to be equal don't match");

    // Serialization and deserialization
    uint8_t buffer[4];
    LoraDeviceAddress toSerialize(0x0F0F0F0F);
    toSerialize.Serialize(buffer);
    LoraDeviceAddress deserialized = LoraDeviceAddress::Deserialize(buffer);
    NS_TEST_EXPECT_MSG_EQ((toSerialize == deserialized),
                          true,
                          "Serialization + Deserialization doesn't yield an equal address");

    ///////////////////////////////////
    // Test the address generator class
    ///////////////////////////////////

    LoraDeviceAddressGenerator addressGenerator;
    for (int i = 0; i < 200; i++)
    {
        addressGenerator.NextAddress();
    }
    // After 200 iterations, the address should be 0xC9
    NS_TEST_EXPECT_MSG_EQ((addressGenerator.GetNextAddress() == LoraDeviceAddress(0xC9)),
                          true,
                          "LoraDeviceAddressGenerator doesn't increment as expected");
}

/**
 * @ingroup lorawan
 *
 * It tests serialization/deserialization of LoRaWAN headers (the LorawanMacHeader and
 * LoraFrameHeader classes) on packets
 */
class HeaderTest : public TestCase
{
  public:
    HeaderTest();           //!< Default constructor
    ~HeaderTest() override; //!< Destructor

  private:
    void DoRun() override;
};

// Add some help text to this case to describe what it is intended to test
HeaderTest::HeaderTest()
    : TestCase("Verify that LorawanMacHeader and LoraFrameHeader work as expected")
{
}

// Reminder that the test case should clean up after itself
HeaderTest::~HeaderTest()
{
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
HeaderTest::DoRun()
{
    NS_LOG_DEBUG("HeaderTest");

    //////////////////////////////////
    // Test the LorawanMacHeader class //
    //////////////////////////////////
    LorawanMacHeader macHdr;
    macHdr.SetFType(LorawanMacHeader::CONFIRMED_DATA_DOWN);
    macHdr.SetMajor(1);

    Buffer macBuf;
    macBuf.AddAtStart(100);
    Buffer::Iterator macSerialized = macBuf.Begin();
    macHdr.Serialize(macSerialized);

    macHdr.Deserialize(macSerialized);

    NS_TEST_EXPECT_MSG_EQ((macHdr.GetFType() == LorawanMacHeader::CONFIRMED_DATA_DOWN),
                          true,
                          "FType changes in the serialization/deserialization process");
    NS_TEST_EXPECT_MSG_EQ((macHdr.GetMajor() == 1),
                          true,
                          "FType changes in the serialization/deserialization process");

    ////////////////////////////////////
    // Test the LoraFrameHeader class //
    ////////////////////////////////////
    LoraFrameHeader frameHdr;
    frameHdr.SetAsDownlink();
    frameHdr.SetAck(true);
    frameHdr.SetAdr(false);
    frameHdr.SetFCnt(1);
    frameHdr.SetAddress(LoraDeviceAddress(56, 1864));
    frameHdr.AddLinkCheckAns(10, 1);

    // Serialization
    Buffer buf;
    buf.AddAtStart(100);
    Buffer::Iterator serialized = buf.Begin();
    frameHdr.Serialize(serialized);

    // Deserialization
    frameHdr.Deserialize(serialized);

    Ptr<LinkCheckAns> command = DynamicCast<LinkCheckAns>(frameHdr.GetCommands().at(0));
    uint8_t margin = command->GetMargin();
    uint8_t gwCnt = command->GetGwCnt();

    NS_TEST_EXPECT_MSG_EQ(frameHdr.GetAck(),
                          true,
                          "ACK bit changes in the serialization/deserialization process");
    NS_TEST_EXPECT_MSG_EQ(frameHdr.GetAdr(),
                          false,
                          "ADR bit changes in the serialization/deserialization process");
    NS_TEST_EXPECT_MSG_EQ(frameHdr.GetFCnt(),
                          1,
                          "FCnt changes in the serialization/deserialization process");
    NS_TEST_EXPECT_MSG_EQ((frameHdr.GetAddress() == LoraDeviceAddress(56, 1864)),
                          true,
                          "Address changes in the serialization/deserialization process");
    NS_TEST_EXPECT_MSG_EQ(margin,
                          10,
                          "Margin changes in the serialization/deserialization process");
    NS_TEST_EXPECT_MSG_EQ(gwCnt, 1, "GwCnt changes in the serialization/deserialization process");

    /////////////////////////////////////////////////
    // Test a combination of the two above classes //
    /////////////////////////////////////////////////
    Ptr<Packet> pkt = Create<Packet>(10);
    pkt->AddHeader(frameHdr);
    pkt->AddHeader(macHdr);

    // Length = Payload + FrameHeader + MacHeader
    //        = 10 + (8+3) + 1 = 22
    NS_TEST_EXPECT_MSG_EQ((pkt->GetSize()), 22, "Wrong size of packet + headers");

    LorawanMacHeader macHdr1;

    pkt->RemoveHeader(macHdr1);

    NS_TEST_EXPECT_MSG_EQ((pkt->GetSize()), 21, "Wrong size of packet + headers - macHeader");

    LoraFrameHeader frameHdr1;
    frameHdr1.SetAsDownlink();

    pkt->RemoveHeader(frameHdr1);
    Ptr<LinkCheckAns> linkCheckAns = DynamicCast<LinkCheckAns>(frameHdr1.GetCommands().at(0));

    NS_TEST_EXPECT_MSG_EQ((pkt->GetSize()),
                          10,
                          "Wrong size of packet + headers - macHeader - frameHeader");

    // Verify contents of removed MAC header
    NS_TEST_EXPECT_MSG_EQ(macHdr1.GetFType(),
                          macHdr.GetFType(),
                          "Removed header contents don't match");
    NS_TEST_EXPECT_MSG_EQ(macHdr1.GetMajor(),
                          macHdr.GetMajor(),
                          "Removed header contents don't match");

    // Verify contents of removed frame header
    NS_TEST_EXPECT_MSG_EQ(frameHdr1.GetAck(),
                          frameHdr.GetAck(),
                          "Removed header contents don't match");
    NS_TEST_EXPECT_MSG_EQ(frameHdr1.GetAdr(),
                          frameHdr.GetAdr(),
                          "Removed header contents don't match");
    NS_TEST_EXPECT_MSG_EQ(frameHdr1.GetFCnt(),
                          frameHdr.GetFCnt(),
                          "Removed header contents don't match");
    NS_TEST_EXPECT_MSG_EQ((frameHdr1.GetAddress() == frameHdr.GetAddress()),
                          true,
                          "Removed header contents don't match");
    NS_TEST_EXPECT_MSG_EQ(linkCheckAns->GetMargin(),
                          10,
                          "Removed header's MAC command contents don't match");
    NS_TEST_EXPECT_MSG_EQ(linkCheckAns->GetGwCnt(),
                          1,
                          "Removed header's MAC command contents don't match");
}

/**
 * @ingroup lorawan
 *
 * It tests a number of cases related to SimpleGatewayLoraPhy's parallel reception paths
 */
class ReceivePathTest : public TestCase
{
  public:
    ReceivePathTest();           //!< Default constructor
    ~ReceivePathTest() override; //!< Destructor

  private:
    void DoRun() override;
    /**
     * Reset counters and gateway PHY for new sub test case.
     *
     * @param rxPathNb Number of reception paths to be created on the gateway PHY
     */
    void Reset(uint8_t rxPathNb);
    /**
     * Callback for tracing OccupiedReceptionPaths.
     *
     * @param oldValue The old value.
     * @param newValue The new value.
     */
    void OccupiedReceptionPaths(int oldValue, int newValue);
    /**
     * Callback for tracing LostPacketBecauseNoMoreReceivers.
     *
     * @param packet The packet lost.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void NoMoreDemodulators(Ptr<const Packet> packet, uint32_t node);
    /**
     * Callback for tracing LostPacketBecauseInterference.
     *
     * @param packet The packet lost.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void Interference(Ptr<const Packet> packet, uint32_t node);
    /**
     * Callback for tracing ReceivedPacket.
     *
     * @param packet The packet received.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void ReceivedPacket(Ptr<const Packet> packet, uint32_t node);

    Ptr<SimpleGatewayLoraPhy> gatewayPhy; //!< PHY layer of a gateway to be tested

    int m_noMoreDemodulatorsCalls = 0;   //!< Counter for LostPacketBecauseNoMoreReceivers calls
    int m_interferenceCalls = 0;         //!< Counter for LostPacketBecauseInterference calls
    int m_receivedPacketCalls = 0;       //!< Counter for ReceivedPacket calls
    int m_maxOccupiedReceptionPaths = 0; //!< Max number of concurrent OccupiedReceptionPaths
};

// Add some help text to this case to describe what it is intended to test
ReceivePathTest::ReceivePathTest()
    : TestCase("Verify that ReceivePaths work as expected")
{
}

// Reminder that the test case should clean up after itself
ReceivePathTest::~ReceivePathTest()
{
}

void
ReceivePathTest::Reset(uint8_t rxPathNb)
{
    m_noMoreDemodulatorsCalls = 0;
    m_interferenceCalls = 0;
    m_receivedPacketCalls = 0;
    m_maxOccupiedReceptionPaths = 0;

    // The following tests are designed around GOURSAUD signal-to-interference matrix
    LoraInterferenceHelper::collisionMatrix = LoraInterferenceHelper::GOURSAUD;

    gatewayPhy = CreateObject<SimpleGatewayLoraPhy>();

    gatewayPhy->AddFrequency(868'100'000);
    gatewayPhy->AddFrequency(868'300'000);
    gatewayPhy->AddFrequency(868'500'000);

    for (uint8_t i = 0; i < rxPathNb; i++)
    {
        gatewayPhy->AddReceptionPath();
    }

    // From GatewayLoraPhy
    gatewayPhy->TraceConnectWithoutContext(
        "LostPacketBecauseNoMoreReceivers",
        MakeCallback(&ReceivePathTest::NoMoreDemodulators, this));
    gatewayPhy->TraceConnectWithoutContext(
        "OccupiedReceptionPaths",
        MakeCallback(&ReceivePathTest::OccupiedReceptionPaths, this));

    // From LoraPhy
    gatewayPhy->TraceConnectWithoutContext("LostPacketBecauseInterference",
                                           MakeCallback(&ReceivePathTest::Interference, this));
    gatewayPhy->TraceConnectWithoutContext("ReceivedPacket",
                                           MakeCallback(&ReceivePathTest::ReceivedPacket, this));
}

void
ReceivePathTest::OccupiedReceptionPaths(int oldValue, int newValue)
{
    NS_LOG_FUNCTION(oldValue << newValue);

    if (m_maxOccupiedReceptionPaths < newValue)
    {
        m_maxOccupiedReceptionPaths = newValue;
    }
}

void
ReceivePathTest::NoMoreDemodulators(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_noMoreDemodulatorsCalls++;
}

void
ReceivePathTest::Interference(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_interferenceCalls++;
}

void
ReceivePathTest::ReceivedPacket(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_receivedPacketCalls++;
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
ReceivePathTest::DoRun()
{
    NS_LOG_DEBUG("ReceivePathTest");

    Ptr<Packet> packet = Create<Packet>();

    ///////////////////////////////////////////////////////////
    // If no ReceptionPath is configured, no packet is received
    ///////////////////////////////////////////////////////////

    Reset(0);

    Simulator::Schedule(Seconds(1),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(1));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 1, "Unexpected value");

    //////////////////////////////////////////////////////////////////////////////
    // A ReceptionPath can receive a packet of any SF without any preconfiguration
    //////////////////////////////////////////////////////////////////////////////

    Reset(1);

    Simulator::Schedule(Seconds(1),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(1));
    Simulator::Schedule(Seconds(3),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        8,
                        14,
                        Seconds(1));
    Simulator::Schedule(Seconds(5),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        9,
                        14,
                        Seconds(1));
    Simulator::Schedule(Seconds(7),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        10,
                        14,
                        Seconds(1));
    Simulator::Schedule(Seconds(9),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        11,
                        14,
                        Seconds(1));
    Simulator::Schedule(Seconds(11),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        12,
                        14,
                        Seconds(1));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_receivedPacketCalls, 6, "Unexpected value");

    ///////////////////////////////////////////////////////////////////////////////////////
    // Schedule two overlapping reception events. Each packet should be received correctly.
    ///////////////////////////////////////////////////////////////////////////////////////

    Reset(2);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(3),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        9,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_receivedPacketCalls, 2, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_maxOccupiedReceptionPaths, 2, "Unexpected value");

    //////////////////////////////////////////////////////////////////////////////////
    // Interference between packets on the same frequency and different ReceptionPaths
    //////////////////////////////////////////////////////////////////////////////////

    Reset(2);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(3),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls, 2, "Unexpected value");

    /////////////////////////////////////////////////////////////
    // Three receptions where only two receivePaths are available
    /////////////////////////////////////////////////////////////

    Reset(2);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(3),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 1, "Unexpected value");

    ///////////////////////////////////////////////////////////////////////////
    // Packets that are on different frequencys do not interfere
    ///////////////////////////////////////////////////////////////////////////

    Reset(2);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls, 0, "Unexpected value");

    ///////////////////////////////////////////////////////////////////////////
    // Full capacity (siw packets, on six SFs, distributed over 3 frequencies)
    ///////////////////////////////////////////////////////////////////////////

    Reset(6);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        8,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        9,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        10,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        11,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        12,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_receivedPacketCalls, 6, "Unexpected value");

    ///////////////////////////////////////////////////////////////////////////
    // Full capacity + 1
    ///////////////////////////////////////////////////////////////////////////

    Reset(6);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        8,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        9,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        10,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        11,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        12,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        10,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 1, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_receivedPacketCalls, 6, "Unexpected value");

    ////////////////////////////////////
    // Receive Paths are correctly freed
    ////////////////////////////////////

    Reset(6);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        8,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        9,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        10,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        11,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        12,
                        14,
                        Seconds(4));

    Simulator::Schedule(Seconds(8),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(8),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        8,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(8),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        9,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(8),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'300'000,
                        IQPolarity::UP,
                        10,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(8),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        11,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(8),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'500'000,
                        IQPolarity::UP,
                        12,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_receivedPacketCalls, 12, "Unexpected value");

    /////////////////////////////////////////////////////////////
    // Receive Paths stay occupied exactly for the necessary time
    /////////////////////////////////////////////////////////////

    Reset(2);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));
    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        8,
                        14,
                        Seconds(4));

    // This packet will find no free ReceptionPaths
    Simulator::Schedule(Seconds(2 + 4) - NanoSeconds(1),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        9,
                        14,
                        Seconds(4));

    // This packet will find a free ReceptionPath
    Simulator::Schedule(Seconds(2 + 4) + NanoSeconds(1),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        10,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 1, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_receivedPacketCalls, 3, "Unexpected value");

    ////////////////////////////////////////////////////
    // Only one ReceivePath locks on the incoming packet
    ////////////////////////////////////////////////////

    Reset(6);

    Simulator::Schedule(Seconds(2),
                        &SimpleGatewayLoraPhy::StartReceive,
                        gatewayPhy,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        7,
                        14,
                        Seconds(4));

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_noMoreDemodulatorsCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls, 0, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_receivedPacketCalls, 1, "Unexpected value");
    NS_TEST_EXPECT_MSG_EQ(m_maxOccupiedReceptionPaths, 1, "Unexpected value");
}

/**
 * @ingroup lorawan
 *
 * It tests functionality of the LogicalLoraChannel, SubBand and LogicalLoraChannelHelper classes
 */
class LogicalLoraChannelTest : public TestCase
{
  public:
    LogicalLoraChannelTest();           //!< Default constructor
    ~LogicalLoraChannelTest() override; //!< Destructor

  private:
    void DoRun() override;
};

// Add some help text to this case to describe what it is intended to test
LogicalLoraChannelTest::LogicalLoraChannelTest()
    : TestCase("Verify that LogicalLoraChannel and LogicalLoraChannelHelper work as expected")
{
}

// Reminder that the test case should clean up after itself
LogicalLoraChannelTest::~LogicalLoraChannelTest()
{
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
LogicalLoraChannelTest::DoRun()
{
    NS_LOG_DEBUG("LogicalLoraChannelTest");

    /////////////////////////////
    // Test LogicalLoraChannel //
    /////////////////////////////

    // Setup
    Ptr<LogicalLoraChannel> channel1 = Create<LogicalLoraChannel>(868000000, 0, 5);
    Ptr<LogicalLoraChannel> channel2 = Create<LogicalLoraChannel>(868000000, 0, 5);
    Ptr<LogicalLoraChannel> channel3 = Create<LogicalLoraChannel>(868100000, 0, 5);
    Ptr<LogicalLoraChannel> channel4 = Create<LogicalLoraChannel>(868001000, 0, 5);

    // Equality between channels
    // Test the == and != operators
    NS_TEST_EXPECT_MSG_EQ(channel1, channel2, "== operator doesn't work as expected");
    NS_TEST_EXPECT_MSG_NE(channel1, channel3, "!= operator doesn't work as expected");
    NS_TEST_EXPECT_MSG_NE(channel1, channel4, "!= operator doesn't work as expected");

    //////////////////
    // Test SubBand //
    //////////////////
    // Setup

    auto subBand = Create<SubBand>(868000000, 868600000, 0.01, 14);
    Ptr<LogicalLoraChannel> channel5 = Create<LogicalLoraChannel>(870000000, 0, 5);

    // Test Contains
    NS_TEST_EXPECT_MSG_EQ(subBand->Contains(channel3),
                          true,
                          "Contains does not behave as expected");
    NS_TEST_EXPECT_MSG_EQ(subBand->Contains(channel3->GetFrequency()),
                          true,
                          "Contains does not behave as expected");
    NS_TEST_EXPECT_MSG_EQ(subBand->Contains(channel5),
                          false,
                          "Contains does not behave as expected");

    ///////////////////////////////////
    // Test LogicalLoraChannelHelper //
    ///////////////////////////////////

    // Setup
    auto channelHelper = Create<LogicalLoraChannelHelper>(16);
    auto subBand1 = Create<SubBand>(869400000, 869650000, 0.10, 27);
    channel1 = Create<LogicalLoraChannel>(868100000, 0, 5);
    channel2 = Create<LogicalLoraChannel>(868300000, 0, 5);
    channel3 = Create<LogicalLoraChannel>(869525000, 0, 5);

    // Channel diagram
    //
    // Channels      1     2                              3
    // SubBands  868 ----- 1% ----- 868.6      869 ----- 10% ----- 869.4

    // Add SubBands and LogicalLoraChannels to the helper
    channelHelper->AddSubBand(subBand);
    channelHelper->AddSubBand(subBand1);
    channelHelper->SetChannel(0, channel1);
    channelHelper->SetChannel(1, channel2);
    channelHelper->SetChannel(2, channel3);

    // Duty Cycle tests
    // (high level duty cycle behavior)
    ///////////////////////////////////

    channelHelper->AddEvent(Seconds(2), channel1);
    Time expectedTimeOff = Seconds(2 / 0.01);

    // Wait time is computed correctly
    NS_TEST_EXPECT_MSG_EQ(channelHelper->GetWaitTime(channel1),
                          expectedTimeOff,
                          "Wait time doesn't behave as expected");

    // Duty Cycle involves the whole SubBand, not just a channel
    NS_TEST_EXPECT_MSG_EQ(channelHelper->GetWaitTime(channel2),
                          expectedTimeOff,
                          "Wait time doesn't behave as expected");

    // Other bands are not affected by this transmission
    NS_TEST_EXPECT_MSG_EQ(channelHelper->GetWaitTime(channel3),
                          Time(0),
                          "Wait time affects other subbands");
}

/**
 * @ingroup lorawan
 *
 * It tests the correctness of the LoraPhy::GetTimeOnAir calculator against a number of pre-sourced
 * time values of known scenarios
 */
class TimeOnAirTest : public TestCase
{
  public:
    TimeOnAirTest();           //!< Default constructor
    ~TimeOnAirTest() override; //!< Destructor

  private:
    void DoRun() override;
};

// Add some help text to this case to describe what it is intended to test
TimeOnAirTest::TimeOnAirTest()
    : TestCase(
          "Verify that LoraPhy's function to compute the time on air of a packet works as expected")
{
}

// Reminder that the test case should clean up after itself
TimeOnAirTest::~TimeOnAirTest()
{
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
TimeOnAirTest::DoRun()
{
    NS_LOG_DEBUG("TimeOnAirTest");

    Ptr<Packet> packet;
    Time duration;

    // Starting parameters
    packet = Create<Packet>(10);
    LoraTxParameters txParams;
    txParams.spreadingFactor = 7;
    txParams.bandwidthHz = 125'000;
    txParams.codingRate = CodingRate::CR_4_5;
    txParams.lowDataRateOptimize = false;
    txParams.preambleLenSymb = 8;
    txParams.implicitHeader = false;
    txParams.crcEnabled = true;

    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.041216, 0.0001, "Unexpected duration");

    txParams.spreadingFactor = 8;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.072192, 0.0001, "Unexpected duration");

    txParams.implicitHeader = true;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.072192, 0.0001, "Unexpected duration");

    txParams.codingRate = CodingRate::CR_4_6;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.078336, 0.0001, "Unexpected duration");

    txParams.preambleLenSymb = 10;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.082432, 0.0001, "Unexpected duration");

    txParams.lowDataRateOptimize = true;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.082432, 0.0001, "Unexpected duration");

    txParams.spreadingFactor = 10;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.280576, 0.0001, "Unexpected duration");

    txParams.bandwidthHz = 250000;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.14028, 0.0001, "Unexpected duration");

    txParams.bandwidthHz = 500000;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.070144, 0.0001, "Unexpected duration");

    txParams.implicitHeader = false;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.082432, 0.0001, "Unexpected duration");

    txParams.preambleLenSymb = 8;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.078336, 0.0001, "Unexpected duration");

    txParams.spreadingFactor = 12;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.264192, 0.0001, "Unexpected duration");

    packet = Create<Packet>(50);
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 0.657408, 0.0001, "Unexpected duration");

    txParams.bandwidthHz = 125000;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 2.629632, 0.0001, "Unexpected duration");

    txParams.codingRate = CodingRate::CR_4_5;
    duration = LoraPhy::GetTimeOnAir(packet->GetSize(), txParams);
    NS_TEST_EXPECT_MSG_EQ_TOL(duration.GetSeconds(), 2.301952, 0.0001, "Unexpected duration");
}

/**
 * @ingroup lorawan
 *
 * It tests sending packets over a LoRa physical channel between multiple devices and the resulting
 * possible outcomes
 */
class PhyConnectivityTest : public TestCase
{
  public:
    PhyConnectivityTest();           //!< Default constructor
    ~PhyConnectivityTest() override; //!< Destructor

    /**
     * Reset counters and end devices' PHYs for new sub test case.
     */
    void Reset();

    /**
     * Callback for tracing ReceivedPacket.
     *
     * @param packet The packet received.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void ReceivedPacket(Ptr<const Packet> packet, uint32_t node);

    /**
     * Callback for tracing LostPacketBecauseUnderSensitivity.
     *
     * @param packet The packet lost.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void UnderSensitivity(Ptr<const Packet> packet, uint32_t node);

    /**
     * Callback for tracing LostPacketBecauseInterference.
     *
     * @param packet The packet lost.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void Interference(Ptr<const Packet> packet, uint32_t node);

    /**
     * Callback for tracing LostPacketBecauseWrongFrequency.
     *
     * @param packet The packet lost.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void WrongFrequency(Ptr<const Packet> packet, uint32_t node);

    /**
     * Callback for tracing LostPacketBecauseWrongSpreadingFactor.
     *
     * @param packet The packet lost.
     * @param node The receiver node id if any, 0 otherwise.
     */
    void WrongSf(Ptr<const Packet> packet, uint32_t node);

    /**
     * Compare two packets to check if they are equal.
     *
     * @param packet1 A first packet.
     * @param packet2 A second packet.
     * @return True if their unique identifiers are equal,
     * @return false otherwise.
     */
    bool IsSamePacket(Ptr<Packet> packet1, Ptr<Packet> packet2);

  private:
    void DoRun() override;

    Ptr<LoraChannel> channel;           //!< The LoRa channel used for tests
    Ptr<SimpleEndDeviceLoraPhy> edPhy1; //!< The first end device's PHY layer used in tests
    Ptr<SimpleEndDeviceLoraPhy> edPhy2; //!< The second end device's PHY layer used in tests
    Ptr<SimpleEndDeviceLoraPhy> edPhy3; //!< The third end device's PHY layer used in tests

    Ptr<Packet> m_latestReceivedPacket; //!< Pointer to track the last received packet
    int m_receivedPacketCalls = 0;      //!< Counter for ReceivedPacket calls
    int m_underSensitivityCalls = 0;    //!< Counter for LostPacketBecauseUnderSensitivity calls
    int m_interferenceCalls = 0;        //!< Counter for LostPacketBecauseInterference calls
    int m_wrongSfCalls = 0;             //!< Counter for LostPacketBecauseWrongSpreadingFactor calls
    int m_wrongFrequencyCalls = 0;      //!< Counter for LostPacketBecauseWrongFrequency calls
};

// Add some help text to this case to describe what it is intended to test
PhyConnectivityTest::PhyConnectivityTest()
    : TestCase("Verify that PhyConnectivity works as expected")
{
}

// Reminder that the test case should clean up after itself
PhyConnectivityTest::~PhyConnectivityTest()
{
}

void
PhyConnectivityTest::ReceivedPacket(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_receivedPacketCalls++;

    m_latestReceivedPacket = packet->Copy();
}

void
PhyConnectivityTest::UnderSensitivity(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_underSensitivityCalls++;
}

void
PhyConnectivityTest::Interference(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_interferenceCalls++;
}

void
PhyConnectivityTest::WrongSf(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_wrongSfCalls++;
}

void
PhyConnectivityTest::WrongFrequency(Ptr<const Packet> packet, uint32_t node)
{
    NS_LOG_FUNCTION(packet << node);

    m_wrongFrequencyCalls++;
}

bool
PhyConnectivityTest::IsSamePacket(Ptr<Packet> packet1, Ptr<Packet> packet2)
{
    return packet1->GetUid() == packet2->GetUid();
}

void
PhyConnectivityTest::Reset()
{
    m_receivedPacketCalls = 0;
    m_underSensitivityCalls = 0;
    m_interferenceCalls = 0;
    m_wrongSfCalls = 0;
    m_wrongFrequencyCalls = 0;

    Ptr<LogDistancePropagationLossModel> loss = CreateObject<LogDistancePropagationLossModel>();
    loss->SetPathLossExponent(3.76);
    loss->SetReference(1, 7.7);

    Ptr<PropagationDelayModel> delay = CreateObject<ConstantSpeedPropagationDelayModel>();

    // Create the channel
    channel = CreateObject<LoraChannel>(loss, delay);

    // Connect PHYs
    edPhy1 = CreateObject<SimpleEndDeviceLoraPhy>();
    edPhy2 = CreateObject<SimpleEndDeviceLoraPhy>();
    edPhy3 = CreateObject<SimpleEndDeviceLoraPhy>();

    Ptr<ConstantPositionMobilityModel> mob1 = CreateObject<ConstantPositionMobilityModel>();
    Ptr<ConstantPositionMobilityModel> mob2 = CreateObject<ConstantPositionMobilityModel>();
    Ptr<ConstantPositionMobilityModel> mob3 = CreateObject<ConstantPositionMobilityModel>();

    mob1->SetPosition(Vector(0.0, 0.0, 0.0));
    mob2->SetPosition(Vector(10.0, 0.0, 0.0));
    mob3->SetPosition(Vector(20.0, 0.0, 0.0));

    edPhy1->SetMobility(mob1);
    edPhy2->SetMobility(mob2);
    edPhy3->SetMobility(mob3);

    channel->Add(edPhy1);
    channel->Add(edPhy2);
    channel->Add(edPhy3);

    edPhy1->SetChannel(channel);
    edPhy2->SetChannel(channel);
    edPhy3->SetChannel(channel);

    edPhy1->TraceConnectWithoutContext("ReceivedPacket",
                                       MakeCallback(&PhyConnectivityTest::ReceivedPacket, this));
    edPhy2->TraceConnectWithoutContext("ReceivedPacket",
                                       MakeCallback(&PhyConnectivityTest::ReceivedPacket, this));
    edPhy3->TraceConnectWithoutContext("ReceivedPacket",
                                       MakeCallback(&PhyConnectivityTest::ReceivedPacket, this));

    edPhy1->TraceConnectWithoutContext("LostPacketBecauseUnderSensitivity",
                                       MakeCallback(&PhyConnectivityTest::UnderSensitivity, this));
    edPhy2->TraceConnectWithoutContext("LostPacketBecauseUnderSensitivity",
                                       MakeCallback(&PhyConnectivityTest::UnderSensitivity, this));
    edPhy3->TraceConnectWithoutContext("LostPacketBecauseUnderSensitivity",
                                       MakeCallback(&PhyConnectivityTest::UnderSensitivity, this));

    edPhy1->TraceConnectWithoutContext("LostPacketBecauseInterference",
                                       MakeCallback(&PhyConnectivityTest::Interference, this));
    edPhy2->TraceConnectWithoutContext("LostPacketBecauseInterference",
                                       MakeCallback(&PhyConnectivityTest::Interference, this));
    edPhy3->TraceConnectWithoutContext("LostPacketBecauseInterference",
                                       MakeCallback(&PhyConnectivityTest::Interference, this));

    edPhy1->TraceConnectWithoutContext("LostPacketBecauseWrongFrequency",
                                       MakeCallback(&PhyConnectivityTest::WrongFrequency, this));
    edPhy2->TraceConnectWithoutContext("LostPacketBecauseWrongFrequency",
                                       MakeCallback(&PhyConnectivityTest::WrongFrequency, this));
    edPhy3->TraceConnectWithoutContext("LostPacketBecauseWrongFrequency",
                                       MakeCallback(&PhyConnectivityTest::WrongFrequency, this));

    edPhy1->TraceConnectWithoutContext("LostPacketBecauseWrongSpreadingFactor",
                                       MakeCallback(&PhyConnectivityTest::WrongSf, this));
    edPhy2->TraceConnectWithoutContext("LostPacketBecauseWrongSpreadingFactor",
                                       MakeCallback(&PhyConnectivityTest::WrongSf, this));
    edPhy3->TraceConnectWithoutContext("LostPacketBecauseWrongSpreadingFactor",
                                       MakeCallback(&PhyConnectivityTest::WrongSf, this));
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
PhyConnectivityTest::DoRun()
{
    NS_LOG_DEBUG("PhyConnectivityTest");

    // Setup
    ////////

    uint8_t buffer[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    LoraTxParameters txParams;
    txParams.spreadingFactor = 12;
    txParams.bandwidthHz = 125'000;
    txParams.codingRate = CodingRate::CR_4_5;
    txParams.lowDataRateOptimize = true;
    txParams.preambleLenSymb = 8;
    txParams.implicitHeader = false;
    txParams.crcEnabled = true;

    Reset();

    // Testing
    //////////

    // Basic packet delivery test
    /////////////////////////////

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy1,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy2,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy3,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(
        m_receivedPacketCalls,
        2,
        "Channel skipped some PHYs when delivering a packet"); // All PHYs except the sender

    Reset();

    // Sleeping PHYs do not receive the packet

    edPhy1->SetSleepMode();

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy2,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy3,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(
        m_receivedPacketCalls,
        1,
        "Packet was received by a PHY in SLEEP mode"); // All PHYs in Rx except the sender

    Reset();

    // Packet that arrives under sensitivity is received correctly if the spreading factor increases

    txParams.spreadingFactor = 7;

    DynamicCast<ConstantPositionMobilityModel>(edPhy1->GetMobility())
        ->SetPosition(Vector(2990, 0, 0));

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy1,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy2,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(
        m_underSensitivityCalls,
        1,
        "Packet that should have been lost because of low receive power was received");

    Reset();

    // Try again using a packet with higher spreading factor
    txParams.spreadingFactor = 8;

    DynamicCast<ConstantPositionMobilityModel>(edPhy1->GetMobility())
        ->SetPosition(Vector(2990, 0, 0));

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy1,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy2,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_underSensitivityCalls,
                          0,
                          "Packets that should have arrived above sensitivity were under it");

    Reset();

    // Packets can be destroyed by interference

    txParams.spreadingFactor = 12;

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy2,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy1,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy3,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_interferenceCalls,
                          1,
                          "Packets that should be destroyed by interference weren't");

    Reset();

    // Packets can be lost because the PHY is not listening on the right frequency

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy1,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy2,
                        Create<Packet>(buffer, 10),
                        868'300'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(m_wrongFrequencyCalls,
                          1,
                          "Packets were received even though PHY was on a different frequency");

    Reset();

    // Packets can be lost because the PHY is not listening for the right spreading factor

    txParams.spreadingFactor = 8; // Send with 8, listening for 12

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy1,
                        868'100'000,
                        IQPolarity::UP,
                        12,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy2,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(
        m_wrongSfCalls,
        1,
        "Packets were received even though PHY was listening for a different spreading factor.");

    Reset();

    // Sending of packets
    /////////////////////

    // The very same packet arrives at the other PHY

    auto packet = Create<Packet>(buffer, 10);

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy1,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy2,
                        packet,
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(IsSamePacket(packet, m_latestReceivedPacket),
                          true,
                          "Packet changed contents when going through the channel");

    Reset();

    // Correct state transitions
    ////////////////////////////

    // PHY switches to STANDBY after TX and RX

    Simulator::Schedule(Seconds(2),
                        &EndDeviceLoraPhy::ReceiveSingle,
                        edPhy1,
                        868'100'000,
                        IQPolarity::UP,
                        txParams.spreadingFactor,
                        txParams.bandwidthHz,
                        8,
                        EndDeviceLoraPhy::RxTimeoutCallback());

    Simulator::Schedule(Seconds(2) + MilliSeconds(1),
                        &SimpleEndDeviceLoraPhy::Send,
                        edPhy2,
                        Create<Packet>(buffer, 10),
                        868'100'000,
                        IQPolarity::UP,
                        txParams,
                        14);

    Simulator::Stop(Hours(2));
    Simulator::Run();
    Simulator::Destroy();

    NS_TEST_EXPECT_MSG_EQ(edPhy1->GetState(),
                          SimpleEndDeviceLoraPhy::State::STANDBY,
                          "State didn't switch to STANDBY as expected");
    NS_TEST_EXPECT_MSG_EQ(edPhy2->GetState(),
                          SimpleEndDeviceLoraPhy::State::STANDBY,
                          "State didn't switch to STANDBY as expected");
}

/**
 * @ingroup lorawan
 *
 * It tests the functionalities of the MAC layer of LoRaWAN devices
 *
 * @todo Not implemented yet.
 */
class LorawanMacTest : public TestCase
{
  public:
    LorawanMacTest();           //!< Default constructor
    ~LorawanMacTest() override; //!< Destructor

  private:
    void DoRun() override;
};

// Add some help text to this case to describe what it is intended to test
LorawanMacTest::LorawanMacTest()
    : TestCase("Verify that the MAC layer of end devices behaves as expected")
{
}

// Reminder that the test case should clean up after itself
LorawanMacTest::~LorawanMacTest()
{
}

// This method is the pure virtual method from class TestCase that every
// TestCase must implement
void
LorawanMacTest::DoRun()
{
    NS_LOG_DEBUG("LorawanMacTest");
}

/**
 * @ingroup lorawan
 *
 * It tests the functionalities of LoRaWAN MAC commands received by devices.
 *
 * This means testing that (i) settings in the downlink MAC commands are correctly applied/rejected
 * by the device, and that (ii) the correct answer (if expected) is produced by the device.
 */
class MacCommandTest : public TestCase
{
  public:
    MacCommandTest();           //!< Default constructor
    ~MacCommandTest() override; //!< Destructor

  private:
    /**
     * Have this class' MAC layer receive a downlink packet carrying the input MAC command. After,
     * trigger a new empty uplink packet send that can then be used to examine the MAC command
     * answers in the header.
     *
     * @tparam T  \explicit The type of MAC command to create.
     * @tparam Ts \deduced Types of the constructor arguments.
     * @param  [in] args MAC command constructor arguments.
     * @return The list of MAC commands produced by the device as an answer.
     */
    template <typename T, typename... Ts>
    std::vector<Ptr<MacCommand>> RunMacCommand(Ts&&... args);

    /**
     * This function resets the state of the MAC layer used for tests. Use it before each call of
     * RunMacCommand. Otherwise, on consecutive calls the MAC layer will not send due to duty-cycle
     * limitations.
     */
    void Reset();

    void DoRun() override;

    Ptr<ClassAEndDeviceLorawanMac> m_mac; //!< The end device's MAC layer used in tests.
};

MacCommandTest::MacCommandTest()
    : TestCase("Test functionality of MAC commands when received by a device")
{
}

MacCommandTest::~MacCommandTest()
{
    m_mac = nullptr;
}

template <typename T, typename... Ts>
std::vector<Ptr<MacCommand>>
MacCommandTest::RunMacCommand(Ts&&... args)
{
    Ptr<Packet> pkt;
    LoraFrameHeader fhdr;
    LorawanMacHeader mhdr;
    // Prepare DL packet with input command
    pkt = Create<Packet>(0);
    fhdr.SetAsDownlink();
    auto cmd = Create<T>(args...);
    fhdr.AddCommand(cmd);
    pkt->AddHeader(fhdr);
    mhdr.SetFType(LorawanMacHeader::UNCONFIRMED_DATA_DOWN);
    pkt->AddHeader(mhdr);
    pkt->AddAtEnd(Create<Packet>(4)); // MIC
    // Trigger MAC layer reception
    DynamicCast<LorawanMac>(m_mac)->Receive(pkt);
    // Trigger MAC layer send
    pkt = Create<Packet>(0);
    m_mac->Send(pkt);
    // Retrieve uplink MAC commands
    pkt->RemoveHeader(mhdr);
    fhdr.SetAsUplink();
    pkt->RemoveHeader(fhdr);
    return fhdr.GetCommands();
}

void
MacCommandTest::Reset()
{
    // Reset MAC state
    LorawanMacHelper macHelper;
    macHelper.SetRegion(LorawanMacHelper::EU);
    macHelper.SetDeviceType(LorawanMacHelper::ED_A);
    /// @todo Create should not require a node in input.
    m_mac = DynamicCast<ClassAEndDeviceLorawanMac>(macHelper.Install(nullptr, nullptr));
    NS_TEST_EXPECT_MSG_NE(m_mac, nullptr, "Failed to initialize MAC layer object.");
    auto phy = CreateObject<SimpleEndDeviceLoraPhy>();
    phy->SetChannel(CreateObject<LoraChannel>());
    phy->SetMobility(CreateObject<ConstantPositionMobilityModel>());
    m_mac->SetPhy(phy);
}

void
MacCommandTest::DoRun()
{
    NS_LOG_DEBUG("MacCommandTest");

    Reset();
    // LinkCheckAns: get connectivity metrics of last uplink LinkCheckReq command
    {
        uint8_t margin = 20; // best reception margin [dB] from demodulation floor
        uint8_t gwCnt = 3;   // number of gateways that received last uplink
        auto answers = RunMacCommand<LinkCheckAns>(margin, gwCnt);
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetLastKnownLinkMarginDb()),
                              unsigned(margin),
                              "m_lastKnownMarginDb differs from Margin field of LinkCheckAns");
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetLastKnownGatewayCount()),
                              unsigned(gwCnt),
                              "m_lastKnownGatewayCount differs GwCnt field of LinkCheckAns");
        NS_TEST_EXPECT_MSG_EQ(answers.size(),
                              0,
                              "Unexpected uplink MAC command answer(s) to LinkCheckAns");
    }

    Reset();
    // LinkAdrReq: change data rate, TX power, redundancy, or channel mask
    {
        uint8_t dataRate = 5;
        uint8_t txPower = 2;
        uint16_t chMask = 0b101;
        uint8_t chMaskCntl = 0;
        uint8_t nbTrans = 13;
        auto answers = RunMacCommand<LinkAdrReq>(dataRate, txPower, chMask, chMaskCntl, nbTrans);
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetDataRate()),
                              unsigned(dataRate),
                              "m_dataRate does not match DataRate field of LinkAdrReq");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetTransmissionPowerDbm(),
                              14 - txPower * 2,
                              "m_txPowerDbm does not match txPower field of LinkAdrReq");
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetMaxNumberOfTransmissions()),
                              unsigned(nbTrans),
                              "m_nbTrans does not match nbTrans field of LinkAdrReq");
        auto channels = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
        for (size_t i = 0; i < channels.size(); i++)
        {
            const auto& c = channels.at(i + 16 * chMaskCntl);
            bool actual = (c) ? c->IsEnabledForUplink() : false;
            bool expected = (chMask & 0b1 << i);
            NS_TEST_EXPECT_MSG_EQ(actual, expected, "Channel " << i << " state != chMask");
        }
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto laa = DynamicCast<LinkAdrAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(laa, nullptr, "LinkAdrAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(laa->GetChannelMaskAck(), true, "ChannelMaskAck expected to be true");
        NS_TEST_EXPECT_MSG_EQ(laa->GetDataRateAck(), true, "DataRateAck expected to be true");
        NS_TEST_EXPECT_MSG_EQ(laa->GetPowerAck(), true, "PowerAck expected to be true");
    }

    Reset();
    // LinkAdrReq: ADR bit off, only change channel mask
    {
        uint8_t dataRate = 5;
        uint8_t txPower = 2;
        uint16_t chMask = 0b010;
        uint8_t chMaskCntl = 0;
        uint8_t nbTrans = 13;
        m_mac->SetUplinkAdrBit(false);
        auto answers = RunMacCommand<LinkAdrReq>(dataRate, txPower, chMask, chMaskCntl, nbTrans);
        NS_TEST_EXPECT_MSG_NE(unsigned(m_mac->GetDataRate()),
                              unsigned(dataRate),
                              "m_dataRate expected to differ from DataRate field of LinkAdrReq");
        NS_TEST_EXPECT_MSG_NE(m_mac->GetTransmissionPowerDbm(),
                              14 - txPower * 2,
                              "m_txPowerDbm expected to not match txPower field of LinkAdrReq");
        NS_TEST_EXPECT_MSG_NE(unsigned(m_mac->GetMaxNumberOfTransmissions()),
                              unsigned(nbTrans),
                              "m_nbTrans expected to differ from nbTrans field of LinkAdrReq");
        auto channels = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
        for (size_t i = 0; i < channels.size(); i++)
        {
            const auto& c = channels.at(i + 16 * chMaskCntl);
            bool actual = (c) ? c->IsEnabledForUplink() : false;
            bool expected = (chMask & 0b1 << i);
            NS_TEST_EXPECT_MSG_EQ(actual, expected, "Channel " << i << " state != chMask");
        }
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto laa = DynamicCast<LinkAdrAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(laa, nullptr, "LinkAdrAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(laa->GetChannelMaskAck(), true, "ChannelMaskAck expected to be true");
        NS_TEST_EXPECT_MSG_EQ(laa->GetDataRateAck(), false, "DataRateAck expected to be false");
        NS_TEST_EXPECT_MSG_EQ(laa->GetPowerAck(), false, "PowerAck expected to be false");
    }

    Reset();
    // LinkAdrReq: invalid chMask, data rate and power
    { // WARNING: default values are manually set here
        uint8_t dataRate = 12;
        uint8_t txPower = 8;
        uint16_t chMask = 0b0;
        uint8_t chMaskCntl = 0;
        uint8_t nbTrans = 6;
        auto answers = RunMacCommand<LinkAdrReq>(dataRate, txPower, chMask, chMaskCntl, nbTrans);
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetDataRate()),
                              0,
                              "m_dataRate expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetTransmissionPowerDbm(),
                              14,
                              "m_txPowerDbm expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetMaxNumberOfTransmissions()),
                              1,
                              "m_nbTrans expected to be default value");
        auto channels = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
        for (size_t i = 0; i < channels.size(); i++)
        {
            const auto& c = channels.at(i + 16 * chMaskCntl);
            bool actual = (c) ? c->IsEnabledForUplink() : false;
            bool expected = (uint16_t(0b111) & 0b1 << i);
            NS_TEST_EXPECT_MSG_EQ(actual, expected, "Channel " << i << " state != default");
        }
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto laa = DynamicCast<LinkAdrAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(laa, nullptr, "LinkAdrAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(laa->GetChannelMaskAck(), false, "ChannelMaskAck != false");
        NS_TEST_EXPECT_MSG_EQ(laa->GetDataRateAck(), false, "DataRateAck expected to be false");
        NS_TEST_EXPECT_MSG_EQ(laa->GetPowerAck(), false, "PowerAck expected to be false");
    }

    Reset();
    // LinkAdrReq: invalid chMask, valid data rate and power
    { // WARNING: default values are manually set here
        uint8_t dataRate = 1;
        uint8_t txPower = 7;
        uint16_t chMask = 0b1000; // enable only non-exisitng channel
        uint8_t chMaskCntl = 0;
        uint8_t nbTrans = 3;
        auto answers = RunMacCommand<LinkAdrReq>(dataRate, txPower, chMask, chMaskCntl, nbTrans);
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetDataRate()),
                              0,
                              "m_dataRate expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetTransmissionPowerDbm(),
                              14,
                              "m_txPowerDbm expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetMaxNumberOfTransmissions()),
                              1,
                              "m_nbTrans expected to be default value");
        auto channels = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
        for (size_t i = 0; i < channels.size(); i++)
        {
            const auto& c = channels.at(i + 16 * chMaskCntl);
            bool actual = (c) ? c->IsEnabledForUplink() : false;
            bool expected = (uint16_t(0b111) & 0b1 << i);
            NS_TEST_EXPECT_MSG_EQ(actual, expected, "Channel " << i << " state != default");
        }
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto laa = DynamicCast<LinkAdrAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(laa, nullptr, "LinkAdrAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(laa->GetChannelMaskAck(), false, "ChannelMaskAck != false");
        NS_TEST_EXPECT_MSG_EQ(laa->GetDataRateAck(), true, "DataRateAck expected to be true");
        NS_TEST_EXPECT_MSG_EQ(laa->GetPowerAck(), true, "PowerAck expected to be true");
    }

    Reset();
    // LinkAdrReq: fringe parameter values
    { // WARNING: default values are manually set here
        uint8_t dataRate = 0xF;
        uint8_t txPower = 0xF;  // 0x0F ignores config
        uint16_t chMask = 0b0;  // should be ignored because chMaskCntl is 6
        uint8_t chMaskCntl = 6; // all channels on
        uint8_t nbTrans = 0;    // restore default 1
        // Set device params to values different from default
        m_mac->SetDataRate(3);
        m_mac->SetTransmissionPowerDbm(12);
        m_mac->SetMaxNumberOfTransmissions(15);
        auto channels = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
        channels.at(0)->DisableForUplink();
        auto answers = RunMacCommand<LinkAdrReq>(dataRate, txPower, chMask, chMaskCntl, nbTrans);
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetDataRate()),
                              3,
                              "m_dataRate expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetTransmissionPowerDbm(),
                              12,
                              "m_txPowerDbm expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetMaxNumberOfTransmissions()),
                              1,
                              "m_nbTrans expected to be default value");
        for (size_t i = 0; i < channels.size(); i++)
        {
            const auto& c = channels.at(i);
            bool actual = (c) ? c->IsEnabledForUplink() : false;
            bool expected = (uint16_t(0b111) & 0b1 << i);
            NS_TEST_EXPECT_MSG_EQ(actual, expected, "Channel " << i << " state != default");
        }
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto laa = DynamicCast<LinkAdrAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(laa, nullptr, "LinkAdrAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(laa->GetChannelMaskAck(), true, "ChannelMaskAck != true");
        NS_TEST_EXPECT_MSG_EQ(laa->GetDataRateAck(), true, "DataRateAck expected to be true");
        NS_TEST_EXPECT_MSG_EQ(laa->GetPowerAck(), true, "PowerAck expected to be true");
    }

    Reset();
    // DutyCycleReq: duty cycle to 100%
    {
        uint8_t maxDutyCycle = 0;
        auto answers = RunMacCommand<DutyCycleReq>(maxDutyCycle);
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetAggregatedDutyCycle(),
                              1 / std::pow(2, maxDutyCycle),
                              "m_aggregatedDutyCycle != 1");
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto dca = DynamicCast<DutyCycleAns>(answers.at(0));
        NS_TEST_EXPECT_MSG_NE(dca, nullptr, "DutyCycleAns was expected, cmd type cast failed");
    }

    Reset();
    // DutyCycleReq: duty cycle to 12.5%
    {
        uint8_t maxDutyCycle = 3;
        auto answers = RunMacCommand<DutyCycleReq>(maxDutyCycle);
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetAggregatedDutyCycle(),
                              1 / std::pow(2, maxDutyCycle),
                              "m_aggregatedDutyCycle != 1");
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto dca = DynamicCast<DutyCycleAns>(answers.at(0));
        NS_TEST_EXPECT_MSG_NE(dca, nullptr, "DutyCycleAns was expected, cmd type cast failed");
    }

    Reset();
    // RxParamSetupReq: set rx1Dr, rx2Dr, frequency
    {
        uint8_t rx1DrOffset = 5;
        uint8_t rx2DataRate = 5;
        double frequencyHz = 863500000;
        m_mac->SetDataRate(5);
        auto answers = RunMacCommand<RxParamSetupReq>(rx1DrOffset, rx2DataRate, frequencyHz);
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetFirstReceiveWindowDataRate()),
                              unsigned(5 - rx1DrOffset),
                              "Rx1DataRate does not match rx1DrOffset from RxParamSetupReq");
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetSecondReceiveWindowDataRate()),
                              unsigned(rx2DataRate),
                              "Rx2DataRate does not match rx2DataRate from RxParamSetupReq");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetSecondReceiveWindowFrequency(),
                              frequencyHz,
                              "Rx2 frequency does not match frequency from RxParamSetupReq");
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto rpsa = DynamicCast<RxParamSetupAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(rpsa, nullptr, "RxParamSetupAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(rpsa->GetRx1DrOffsetAck(), true, "Rx1DrOffsetAck != true");
        NS_TEST_EXPECT_MSG_EQ(rpsa->GetRx2DataRateAck(), true, "Rx2DataRateAck != true");
        NS_TEST_EXPECT_MSG_EQ(rpsa->GetChannelAck(), true, "ChannelAck expected to be true");
    }

    Reset();
    // RxParamSetupReq: invalid rx1Dr, rx2Dr, frequency
    { // WARNING: default values are manually set here
        uint8_t rx1DrOffset = 6;
        uint8_t rx2DataRate = 12;
        double frequencyHz = 871000000;
        m_mac->SetDataRate(5);
        auto answers = RunMacCommand<RxParamSetupReq>(rx1DrOffset, rx2DataRate, frequencyHz);
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetFirstReceiveWindowDataRate()),
                              5,
                              "Rx1DataRate expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(unsigned(m_mac->GetSecondReceiveWindowDataRate()),
                              0,
                              "Rx2DataRate expected to be default value");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetSecondReceiveWindowFrequency(),
                              869525000,
                              "Rx2 frequency expected to be default value");
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto rpsa = DynamicCast<RxParamSetupAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(rpsa, nullptr, "RxParamSetupAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(rpsa->GetRx1DrOffsetAck(), false, "Rx1DrOffsetAck != false");
        NS_TEST_EXPECT_MSG_EQ(rpsa->GetRx2DataRateAck(), false, "Rx2DataRateAck != false");
        NS_TEST_EXPECT_MSG_EQ(rpsa->GetChannelAck(), false, "ChannelAck expected to be false");
    }

    Reset();
    // DevStatusReq: get default values
    { // WARNING: default values are manually set here
        auto answers = RunMacCommand<DevStatusReq>();
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto dsa = DynamicCast<DevStatusAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(dsa, nullptr, "DevStatusAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(unsigned(dsa->GetBattery()), 0, "Battery expected == 0 (ext power)");
        NS_TEST_EXPECT_MSG_EQ(unsigned(dsa->GetMargin()), 31, "Margin expected to be 31 (default)");
    }

    Reset();
    // NewChannelReq: add a new channel
    {
        uint8_t chIndex = 4;
        double frequencyHz = 865100000;
        uint8_t minDataRate = 1;
        uint8_t maxDataRate = 4;
        auto answers = RunMacCommand<NewChannelReq>(chIndex, frequencyHz, minDataRate, maxDataRate);
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        auto c = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray().at(chIndex);
        NS_TEST_ASSERT_MSG_NE(c, nullptr, "Channel at chIndex slot expected not to be nullptr");
        NS_TEST_EXPECT_MSG_EQ(c->GetFrequency(),
                              frequencyHz,
                              "Channel frequency expected to equal NewChannelReq frequency");
        NS_TEST_EXPECT_MSG_EQ(c->GetMinimumDataRate(),
                              unsigned(minDataRate),
                              "Channel minDataRate expected to equal NewChannelReq minDataRate");
        NS_TEST_EXPECT_MSG_EQ(c->GetMaximumDataRate(),
                              unsigned(maxDataRate),
                              "Channel maxDataRate expected to equal NewChannelReq maxDataRate");
        auto nca = DynamicCast<NewChannelAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(nca, nullptr, "NewChannelAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(nca->GetDataRateRangeOk(), true, "DataRateRangeOk != true");
        NS_TEST_EXPECT_MSG_EQ(nca->GetChannelFrequencyOk(), true, "ChannelFrequencyOk != true");
    }

    Reset();
    // NewChannelReq: invalid new channel
    { // WARNING: default values are manually set here
        uint8_t chIndex = 1;
        double frequencyHz = 862000000;
        uint8_t minDataRate = 14;
        uint8_t maxDataRate = 13;
        auto answers = RunMacCommand<NewChannelReq>(chIndex, frequencyHz, minDataRate, maxDataRate);
        NS_TEST_ASSERT_MSG_EQ(answers.size(), 1, "1 answer cmd was expected, found 0 or >1");
        double defaultFrequenciesHz[3] = {868100000, 868300000, 868500000};
        auto channels = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
        for (size_t i = 0; i < channels.size(); i++)
        {
            const auto& c = channels.at(i);
            if (i > 2)
            {
                NS_TEST_ASSERT_MSG_EQ(c, nullptr, "Channel " << i << "expected to be nullptr");
                continue;
            }
            NS_TEST_EXPECT_MSG_EQ(c->GetFrequency(),
                                  defaultFrequenciesHz[i],
                                  "Channel frequency expected to equal NewChannelReq frequency");
            NS_TEST_EXPECT_MSG_EQ(unsigned(c->GetMinimumDataRate()),
                                  0,
                                  "Channel " << i << " minDataRate expected to be default");
            NS_TEST_EXPECT_MSG_EQ(unsigned(c->GetMaximumDataRate()),
                                  5,
                                  "Channel " << i << " maxDataRate expected to be default");
            NS_TEST_EXPECT_MSG_EQ(c->IsEnabledForUplink(),
                                  true,
                                  "Channel " << i << " state expected to be active by default");
        }
        auto nca = DynamicCast<NewChannelAns>(answers.at(0));
        NS_TEST_ASSERT_MSG_NE(nca, nullptr, "NewChannelAns was expected, cmd type cast failed");
        NS_TEST_EXPECT_MSG_EQ(nca->GetDataRateRangeOk(), false, "DataRateRangeOk != false");
        NS_TEST_EXPECT_MSG_EQ(nca->GetChannelFrequencyOk(), false, "ChannelFrequencyOk != false");
    }
}

/**
 * @ingroup lorawan
 *
 * It tests the correct execution of the ADR backoff procedure of LoRaWAN devices.
 * (See, LoRaWAN L2 1.0.4 Specifications (2020), Section 4.3.1.1)
 */
class AdrBackoffTest : public TestCase
{
  public:
    AdrBackoffTest();           //!< Default constructor
    ~AdrBackoffTest() override; //!< Destructor

  private:
    /**
     * Create and send an empty app payload unconfirmed frame through the MAC layer to increment
     * of the FCnt and ADRACKCnt and eventually activate the ADR backoff procedure configurations of
     * the MAC layer. The packet is sent after a delay (simulated time is fast-forwarded to the
     * event) such that the device does not incur any duty-cycle limitation. The sent packet FHDR is
     * returned as argument for validation purposes.
     *
     * @param after Delay to schedule the packet after to avoid duty-cycle limitations
     * @param fhdr [out] FHDR of the constructed frame passed to PHY by the MAC
     */
    void SendUplink(Time after, LoraFrameHeader& fhdr);

    /**
     * Create and schedule the PHY reception of a downlink transmission configured for the LoRaWAN
     * MAC first reception window. This is used to test resetting the ADR backoff procedure.
     *
     * @note This does not call Simulator::Run(), enabling preemptive scheduling, but must be
     * manually timed to happen during the first reception window
     *
     * It constrains the device to a single uplink channel to force-out the first reception window
     * frequency. The downlink spreading factor is taken from the current MAC configuration.
     *
     * @param after Delay to schedule the packet after (must target the first reception window)
     */
    void ScheduleRx1Downlink(Time after);

    /**
     * This function resets the simulation and device MAC layer, use before test sub-cases.
     */
    void Reset();

    void DoRun() override;

    Ptr<ClassAEndDeviceLorawanMac> m_mac; //!< The end device's MAC layer used in tests.
};

AdrBackoffTest::AdrBackoffTest()
    : TestCase("Test the ADR backoff procedure of the LoRaWAN MAC protocol")
{
}

AdrBackoffTest::~AdrBackoffTest()
{
    m_mac = nullptr;
}

void
AdrBackoffTest::SendUplink(Time after, LoraFrameHeader& fhdr)
{
    Ptr<Packet> pkt;
    LorawanMacHeader mhdr;
    // Send packet through the MAC layer
    pkt = Create<Packet>(0);
    Simulator::Schedule(after, &ClassAEndDeviceLorawanMac::Send, m_mac, pkt);
    Simulator::Run();
    // Retrieve uplink FHDR
    pkt->RemoveHeader(mhdr);
    fhdr.SetAsUplink();
    pkt->RemoveHeader(fhdr);
    NS_LOG_LOGIC("FHDR: " << fhdr);
}

void
AdrBackoffTest::ScheduleRx1Downlink(Time after)
{
    Ptr<Packet> pkt;
    LoraFrameHeader fhdr;
    LorawanMacHeader mhdr;
    // Prepare DL packet
    pkt = Create<Packet>(0);
    fhdr.SetAsDownlink();
    pkt->AddHeader(fhdr);
    mhdr.SetFType(LorawanMacHeader::UNCONFIRMED_DATA_DOWN);
    pkt->AddHeader(mhdr);
    pkt->AddAtEnd(Create<Packet>(4)); // MIC
    // Force the next RX1 window channel frequency
    auto chVec = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
    chVec.at(1)->DisableForUplink();
    chVec.at(2)->DisableForUplink();
    // Schedule MAC layer reception through PHY
    auto phy = DynamicCast<SimpleEndDeviceLoraPhy>(m_mac->GetPhy());
    Simulator::Schedule(after,
                        &SimpleEndDeviceLoraPhy::StartReceive,
                        phy,
                        pkt,
                        chVec.at(0)->GetFrequency(),
                        IQPolarity::DOWN,
                        12,
                        -100,
                        MilliSeconds(10));
}

void
AdrBackoffTest::Reset()
{
    Simulator::Destroy();
    // Reset MAC state
    LorawanMacHelper macHelper;
    macHelper.SetRegion(LorawanMacHelper::EU);
    macHelper.SetDeviceType(LorawanMacHelper::ED_A);
    /// @todo Install should not require a node in input.
    m_mac = DynamicCast<ClassAEndDeviceLorawanMac>(macHelper.Install(nullptr, nullptr));
    NS_TEST_EXPECT_MSG_NE(m_mac, nullptr, "Failed to initialize MAC layer object.");
    auto phy = CreateObject<SimpleEndDeviceLoraPhy>();
    phy->SetChannel(CreateObject<LoraChannel>());
    phy->SetMobility(CreateObject<ConstantPositionMobilityModel>());
    m_mac->SetPhy(phy);
}

void
AdrBackoffTest::DoRun()
{
    NS_LOG_DEBUG("AdrBackoffTest");

    Reset();
    // Full ADR Backoff procedure
    {
        LoraFrameHeader fhdr;
        auto llch = m_mac->GetLogicalLoraChannelHelper();
        auto ADR_ACK_LIMIT = EndDeviceLorawanMac::ADR_ACK_LIMIT;
        auto ADR_ACK_DELAY = EndDeviceLorawanMac::ADR_ACK_DELAY;
        // Custom config to force full ADR backoff
        {
            // Tx parameters to furthest settings from default
            m_mac->SetDataRate(5);
            m_mac->SetTransmissionPowerDbm(0);
            m_mac->SetMaxNumberOfTransmissions(8);
            auto chVec = llch->GetRawChannelArray();
            chVec.at(0)->DisableForUplink();
            chVec.at(1)->DisableForUplink();
            chVec.at(2)->DisableForUplink();
            // Provide additional non-default channel for uplinks
            auto nonDefaultChannel = Create<LogicalLoraChannel>(869850000, 0, 5);
            llch->SetChannel(3, nonDefaultChannel);
        }
        // 7 total backoff steps: 1 tx power + 5 data rate + 1 nbtrans & channels
        for (uint32_t fCnt = 0; fCnt <= ADR_ACK_LIMIT + ADR_ACK_DELAY * 7U; ++fCnt)
        {
            SendUplink(Minutes(20), fhdr);
            NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), fCnt, "Unexpected FCnt value in uplink FHDR");
            NS_TEST_EXPECT_MSG_EQ(fhdr.GetAdrAckReq(),
                                  fCnt >= ADR_ACK_LIMIT,
                                  "Unexpected ADRACKReq value in FHDR of uplink fCnt=" << fCnt);
            uint8_t step = (fCnt >= ADR_ACK_LIMIT) ? (fCnt - ADR_ACK_LIMIT) / ADR_ACK_DELAY : 0;
            NS_TEST_EXPECT_MSG_EQ(m_mac->GetTransmissionPowerDbm(),
                                  (step > 0) ? 14 : 0,
                                  "Unexpected tx power on uplink fCnt=" << fCnt);
            uint8_t expectedDr = (step == 0) ? 5 : (step < 7) ? 5 - (step - 1) : 0;
            NS_TEST_EXPECT_MSG_EQ(m_mac->GetDataRate(),
                                  expectedDr,
                                  "Unexpected data rate on uplink fCnt=" << fCnt);
            const auto chVec = llch->GetRawChannelArray();
            for (uint8_t i = 0; i < 3; ++i)
            {
                NS_TEST_EXPECT_MSG_EQ(chVec.at(i)->IsEnabledForUplink(),
                                      step >= 7,
                                      "Unexpected activation state of channel "
                                          << unsigned(i) << " on uplink fCnt=" << fCnt);
            }
            NS_TEST_EXPECT_MSG_EQ(
                chVec.at(3)->IsEnabledForUplink(),
                true,
                "Unexpected activation state of channel 3 on uplink fCnt=" << fCnt);
        }
    }

    Reset();
    // ADRACKReq back to false after downlink
    {
        LoraFrameHeader fhdr;
        auto ADR_ACK_LIMIT = EndDeviceLorawanMac::ADR_ACK_LIMIT;
        // Trigger ADRACKReq
        for (uint16_t fCnt = 0; fCnt <= ADR_ACK_LIMIT + 5; ++fCnt)
        {
            SendUplink(Minutes(20), fhdr);
            NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), fCnt, "Unexpected FCnt value in uplink FHDR");
            NS_TEST_EXPECT_MSG_EQ(fhdr.GetAdrAckReq(),
                                  fCnt >= ADR_ACK_LIMIT,
                                  "Unexpected ADRACKReq value in FHDR of uplink fCnt=" << fCnt);
        }
        // Receive downlink for the next packet RX window
        ScheduleRx1Downlink(Minutes(20) + Seconds(2.3));
        // Trigger reception windows with new uplink
        SendUplink(Minutes(20), fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(),
                              ADR_ACK_LIMIT + 5 + 1,
                              "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(
            fhdr.GetAdrAckReq(),
            true,
            "Unexpected ADRACKReq value in FHDR of uplink fCnt=" << fhdr.GetFCnt());
        // Next uplink should have ADRACKReq unset because a downlink was received
        SendUplink(Minutes(20), fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(),
                              ADR_ACK_LIMIT + 5 + 2,
                              "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(
            fhdr.GetAdrAckReq(),
            false,
            "Unexpected ADRACKReq value in FHDR of uplink fCnt=" << fhdr.GetFCnt());
    }
}

/**
 * @ingroup lorawan
 *
 * It tests the correct execution of the retransmissions in LoRaWAN devices.
 * (See, LoRaWAN L2 1.0.4 Specifications (2020), Section 4.3.1.3)
 */
class RetransmissionTest : public TestCase
{
    using State = EndDeviceLoraPhy::State; //!< PHY state

  public:
    RetransmissionTest();           //!< Default constructor
    ~RetransmissionTest() override; //!< Destructor

  private:
    /**
     * Create and send an empty app payload unconfirmed frame through the MAC layer NbTrans times.
     * The sent packet FHDR is returned as argument for validation purposes.
     *
     * @param fhdr [out] FHDR of the constructed frame passed to PHY by the MAC
     */
    void SendUplink(LoraFrameHeader& fhdr);

    /**
     * Create a downlink transmission configured for the LoRaWAN MAC first reception window, and
     * arrange for the PHY to receive it as soon as the first reception window following the
     * given uplink transmission opens. This is used to test stopping the retransmission process.
     *
     * @note This does not call Simulator::Run(), enabling preemptive scheduling. The reception
     * is triggered by the PHY state trace rather than at a fixed simulation time, because the
     * retransmission backoff is random.
     *
     * It constrains the device to a single uplink channel to force-out the first reception window
     * frequency. The downlink spreading factor is taken from the current MAC configuration.
     *
     * @param afterTx Index (starting from 1) of the uplink transmission whose first reception
     * window receives the downlink
     * @param ack Whether to set the ACK flag in the frame header
     */
    void ScheduleRx1Downlink(uint8_t afterTx, bool ack = false);

    /**
     * Arrange for a new empty packet to be sent through the MAC layer at a given delay after
     * the start of the given uplink transmission. This is used to test interrupting the
     * retransmission process.
     *
     * @param afterTx Index (starting from 1) of the uplink transmission to schedule relative to
     * @param delay Delay from the start of that uplink transmission
     */
    void ScheduleNewSend(uint8_t afterTx, Time delay);

    /**
     * Callback for tracing changes in the LoRa PHY state, used to deliver the downlink
     * set up by ScheduleRx1Downlink() when the first reception window opens.
     *
     * @param prev old PHY state
     * @param curr new PHY state
     */
    void PhyStateChange(State prev, State curr);

    /**
     * Callback for tracing MAC layer SentNewPacket.
     *
     * @param packet The packet sent.
     */
    void MacSentNewPacket(Ptr<const Packet> packet);

    /**
     * Callback for tracing the outcome of MAC layer's confirmed packet retransmission and
     * acknowledgement.
     *
     * @note This callback only traces confirmed packets, unused otherwise.
     *
     * @param txCount Number of transmissions attempted during the process.
     * @param ack Whether the retransmission process led to acknowledgement.
     * @param firstAttempt Timestamp of the initial transmission attempt.
     * @param packet The packet being retransmitted.
     */
    void MacConfirmedTransmissionOutcome(uint8_t txCount,
                                         bool ack,
                                         Time firstAttempt,
                                         Ptr<Packet> packet);

    /**
     * Callback for tracing PHY layer StartSending.
     *
     * @param packet The packet being sent.
     * @param node The sender node id if any, 0 otherwise.
     */
    void PhyStartSending(Ptr<const Packet> packet, uint32_t node);

    /**
     * Callback for tracing PHY layer ReceivedPacket.
     *
     * @param packet The packet being received.
     * @param node The sender node id if any, 0 otherwise.
     */
    void PhyReceivedPacket(Ptr<const Packet> packet, uint32_t node);

    /**
     * This function resets the simulation and device MAC layer, use before test sub-cases.
     */
    void Reset();

    void DoRun() override;

    Ptr<ClassAEndDeviceLorawanMac> m_mac; //!< The end device's MAC layer used in tests.
    Ptr<Packet> m_packet;                 //!< Target packet for tracing

    int m_macSentNewPacketCalls = 0;  //!< Counter for MacSentNewPacket calls
    int m_macConfirmedTxOutcome = 0;  //!< Counter for MacConfirmedTransmissionOutcome calls
    int m_phyStartSendingCalls = 0;   //!< Counter for PhyStartSending calls
    int m_phyReceivedPacketCalls = 0; //!< Counter for PhyReceivedPacket calls

    uint8_t m_numTransmissions = 0;   //!< Number of confirmed packet transmissions
    bool m_successfullyAcked = false; //!< Acknowledgement of confirmed packet

    Ptr<Packet> m_dlPacket;     //!< Downlink packet to receive in RX1, if any
    uint32_t m_dlFrequency = 0; //!< Frequency of the downlink packet in Hz
    uint8_t m_dlAfterTx = 0;    //!< Uplink transmission index after which to receive downlink
    bool m_dlArmed = false;     //!< Whether the downlink is to be received in the next RX window

    uint8_t m_sendAfterTx = 0; //!< Uplink transmission index after which to send a new packet
    Time m_sendDelay;          //!< Delay of the new packet send from the uplink start
};

RetransmissionTest::RetransmissionTest()
    : TestCase("Test the retransmission process of the LoRaWAN MAC protocol")
{
}

RetransmissionTest::~RetransmissionTest()
{
    m_mac = nullptr;
}

void
RetransmissionTest::SendUplink(LoraFrameHeader& fhdr)
{
    Ptr<Packet> pkt;
    LorawanMacHeader mhdr;
    // Send packet through the MAC layer
    pkt = Create<Packet>(0);
    m_packet = pkt;
    Simulator::ScheduleNow(&ClassAEndDeviceLorawanMac::Send, m_mac, pkt);
    Simulator::Run();
    // Retrieve uplink FHDR
    pkt->RemoveHeader(mhdr);
    fhdr.SetAsUplink();
    pkt->RemoveHeader(fhdr);
    NS_LOG_LOGIC("Frame Header: " << fhdr);
}

void
RetransmissionTest::ScheduleRx1Downlink(uint8_t afterTx, bool ack)
{
    LoraFrameHeader fhdr;
    LorawanMacHeader mhdr;
    // Prepare DL packet
    m_dlPacket = Create<Packet>(0);
    fhdr.SetAsDownlink();
    fhdr.SetAck(ack);
    m_dlPacket->AddHeader(fhdr);
    mhdr.SetFType(LorawanMacHeader::UNCONFIRMED_DATA_DOWN);
    m_dlPacket->AddHeader(mhdr);
    m_dlPacket->AddAtEnd(Create<Packet>(4)); // MIC
    // Force the next RX1 window channel frequency
    auto chVec = m_mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
    chVec.at(1)->DisableForUplink();
    chVec.at(2)->DisableForUplink();
    m_dlFrequency = chVec.at(0)->GetFrequency();
    m_dlAfterTx = afterTx;
}

void
RetransmissionTest::ScheduleNewSend(uint8_t afterTx, Time delay)
{
    m_sendAfterTx = afterTx;
    m_sendDelay = delay;
}

void
RetransmissionTest::PhyStateChange(State prev, State curr)
{
    // The first RX_ENABLED state after the target uplink is the opening of RX1
    if (m_dlArmed && curr == State::RX_ENABLED)
    {
        m_dlArmed = false;
        auto phy = DynamicCast<SimpleEndDeviceLoraPhy>(m_mac->GetPhy());
        Simulator::ScheduleNow(&SimpleEndDeviceLoraPhy::StartReceive,
                               phy,
                               m_dlPacket,
                               m_dlFrequency,
                               IQPolarity::DOWN,
                               m_mac->GetSfFromDataRate(m_mac->GetDataRate()),
                               -100,
                               MilliSeconds(10));
    }
}

void
RetransmissionTest::MacSentNewPacket(Ptr<const Packet> packet)
{
    m_macSentNewPacketCalls++;
}

void
RetransmissionTest::MacConfirmedTransmissionOutcome(uint8_t txCount,
                                                    bool ack,
                                                    Time firstAttempt,
                                                    Ptr<Packet> packet)
{
    m_macConfirmedTxOutcome++;
    if (m_packet == packet)
    {
        m_numTransmissions = txCount;
        m_successfullyAcked = ack;
    }
}

void
RetransmissionTest::PhyStartSending(Ptr<const Packet> packet, uint32_t node)
{
    m_phyStartSendingCalls++;
    if (m_dlPacket && m_phyStartSendingCalls == m_dlAfterTx)
    {
        m_dlArmed = true;
    }
    if (m_phyStartSendingCalls == m_sendAfterTx)
    {
        Simulator::Schedule(m_sendDelay,
                            &ClassAEndDeviceLorawanMac::Send,
                            m_mac,
                            Create<Packet>(0));
    }
}

void
RetransmissionTest::PhyReceivedPacket(Ptr<const Packet> packet, uint32_t node)
{
    m_phyReceivedPacketCalls++;
}

void
RetransmissionTest::Reset()
{
    m_macSentNewPacketCalls = 0;
    m_macConfirmedTxOutcome = 0;
    m_phyStartSendingCalls = 0;
    m_phyReceivedPacketCalls = 0;
    m_numTransmissions = 0;
    m_successfullyAcked = false;
    m_dlPacket = nullptr;
    m_dlFrequency = 0;
    m_dlAfterTx = 0;
    m_dlArmed = false;
    m_sendAfterTx = 0;
    m_sendDelay = Time();
    Simulator::Destroy();
    // Reset MAC state
    LorawanMacHelper macHelper;
    macHelper.SetRegion(LorawanMacHelper::EU);
    macHelper.SetDeviceType(LorawanMacHelper::ED_A);
    m_mac = DynamicCast<ClassAEndDeviceLorawanMac>(macHelper.Install(nullptr, nullptr));
    m_mac->SetDataRate(5);
    m_mac->TraceConnectWithoutContext("SentNewPacket",
                                      MakeCallback(&RetransmissionTest::MacSentNewPacket, this));
    m_mac->TraceConnectWithoutContext(
        "ConfirmedTransmissionOutcome",
        MakeCallback(&RetransmissionTest::MacConfirmedTransmissionOutcome, this));
    NS_TEST_EXPECT_MSG_NE(m_mac, nullptr, "Failed to initialize MAC layer object.");
    auto phy = CreateObject<SimpleEndDeviceLoraPhy>();
    phy->SetChannel(CreateObject<LoraChannel>());
    phy->SetMobility(CreateObject<ConstantPositionMobilityModel>());
    phy->TraceConnectWithoutContext("StartSending",
                                    MakeCallback(&RetransmissionTest::PhyStartSending, this));
    phy->TraceConnectWithoutContext("ReceivedPacket",
                                    MakeCallback(&RetransmissionTest::PhyReceivedPacket, this));
    phy->TraceConnectWithoutContext("EndDeviceState",
                                    MakeCallback(&RetransmissionTest::PhyStateChange, this));
    m_mac->SetPhy(phy);
}

void
RetransmissionTest::DoRun()
{
    NS_LOG_DEBUG("RetransmissionTest");

    Reset();
    // Unconfirmed send yields the correct number of retransmissions (base case)
    { // WARNING: default values are manually set here
        m_mac->SetFType(LorawanMacHeader::UNCONFIRMED_DATA_UP);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected MAC frame counter value");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              1,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              0,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
    }

    Reset();
    // Unconfirmed send yields the correct number of retransmissions
    {
        uint8_t nbTrans = 4;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::UNCONFIRMED_DATA_UP);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              nbTrans,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              0,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
    }

    Reset();
    // Unconfirmed send yields the correct number of retransmissions (limit case)
    {
        uint8_t nbTrans = 15;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::UNCONFIRMED_DATA_UP);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected MAC frame counter value");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              nbTrans,
                              "Unexpected number of physical layer transmissions");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              0,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
    }

    Reset();
    // Unconfirmed send interrupted in-between retransmissions
    {
        uint8_t nbTrans = 9;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::UNCONFIRMED_DATA_UP);
        ScheduleNewSend(1, Seconds(2.5)); // after RX2 closes, before reTx
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              2,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              1 + nbTrans,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              2,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              0,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
    }

    Reset();
    // Unconfirmed send retransmissions interrupted while MAC layer busy
    {
        uint8_t nbTrans = 8;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::UNCONFIRMED_DATA_UP);
        ScheduleNewSend(2, MilliSeconds(500)); // while waiting for RX1
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              2,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              2 + nbTrans,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              2,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              0,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
    }

    Reset();
    // Unconfirmed send retransmissions interrupted after downlink
    {
        uint8_t nbTrans = 3;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::UNCONFIRMED_DATA_UP);
        ScheduleRx1Downlink(1);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              1,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              1,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              0,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
    }

    Reset();
    // Unconfirmed send retransmissions interrupted after downlink (different params)
    {
        uint8_t nbTrans = 13;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::UNCONFIRMED_DATA_UP);
        ScheduleRx1Downlink(7);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              7,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              1,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              0,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
    }

    Reset();
    // Confirmed yields the correct number of unacknowledged retransmissions
    {
        uint8_t nbTrans = 7;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::CONFIRMED_DATA_UP);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              nbTrans,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              1,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
        NS_TEST_EXPECT_MSG_EQ(m_numTransmissions,
                              nbTrans,
                              "Unexpected number of transmissions for confirmed packet");
        NS_TEST_EXPECT_MSG_EQ(m_successfullyAcked,
                              false,
                              "Unexpected acknowledgment state for confirmed packet");
    }

    Reset();
    // Confirmed send retransmissions interrupted in-between retransmissions
    {
        uint8_t nbTrans = 6;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::CONFIRMED_DATA_UP);
        ScheduleNewSend(2, Seconds(2.5)); // after RX2 closes, before reTx
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              2,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              2 + nbTrans,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              2,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              2,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
        NS_TEST_EXPECT_MSG_EQ(m_numTransmissions,
                              2,
                              "Unexpected number of transmissions for confirmed packet");
        NS_TEST_EXPECT_MSG_EQ(m_successfullyAcked,
                              false,
                              "Unexpected acknowledgment state for confirmed packet");
    }

    Reset();
    // Confirmed send retransmissions interrupted interrupted while MAC layer busy
    {
        uint8_t nbTrans = 9;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::CONFIRMED_DATA_UP);
        ScheduleNewSend(3, MilliSeconds(500)); // while waiting for RX1
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              2,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              3 + nbTrans,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              0,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              2,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              2,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
        NS_TEST_EXPECT_MSG_EQ(m_numTransmissions,
                              3,
                              "Unexpected number of transmissions for confirmed packet");
        NS_TEST_EXPECT_MSG_EQ(m_successfullyAcked,
                              false,
                              "Unexpected acknowledgment state for confirmed packet");
    }

    Reset();
    // Confirmed send retransmissions not interrupted after downlink without ACK
    {
        uint8_t nbTrans = 10;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::CONFIRMED_DATA_UP);
        ScheduleRx1Downlink(8);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              nbTrans,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              1,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              1,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
        NS_TEST_EXPECT_MSG_EQ(m_numTransmissions,
                              nbTrans,
                              "Unexpected number of transmissions for confirmed packet");
        NS_TEST_EXPECT_MSG_EQ(m_successfullyAcked,
                              false,
                              "Unexpected acknowledgment state for confirmed packet");
    }

    Reset();
    // Confirmed send retransmissions interrupted after downlink with ACK
    {
        uint8_t nbTrans = 14;
        m_mac->SetMaxNumberOfTransmissions(nbTrans);
        m_mac->SetFType(LorawanMacHeader::CONFIRMED_DATA_UP);
        ScheduleRx1Downlink(10, true);
        LoraFrameHeader fhdr;
        SendUplink(fhdr);
        NS_TEST_EXPECT_MSG_EQ(fhdr.GetFCnt(), 0, "Unexpected FCnt value in uplink FHDR");
        NS_TEST_EXPECT_MSG_EQ(m_mac->GetUplinkFrameCounter(),
                              1,
                              "Unexpected FCnt value in MAC layer");
        NS_TEST_EXPECT_MSG_EQ(m_phyStartSendingCalls,
                              10,
                              "Unexpected number of PHY layer StartSending calls");
        NS_TEST_EXPECT_MSG_EQ(m_phyReceivedPacketCalls,
                              1,
                              "Unexpected number of PHY layer ReceivedPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macSentNewPacketCalls,
                              1,
                              "Unexpected number of MAC layer SendNewPacket calls");
        NS_TEST_EXPECT_MSG_EQ(m_macConfirmedTxOutcome,
                              1,
                              "Unexpected number of MAC layer ConfirmedTransmissionOutcome calls");
        NS_TEST_EXPECT_MSG_EQ(m_numTransmissions,
                              10,
                              "Unexpected number of transmissions for confirmed packet");
        NS_TEST_EXPECT_MSG_EQ(m_successfullyAcked,
                              true,
                              "Unexpected acknowledgment state for confirmed packet");
    }
}

/**
 * @ingroup lorawan
 *
 * It tests that LoRa device correctly turning OFF on energy depletion
 */
class EnergyDepletionTest : public TestCase
{
    using State = EndDeviceLoraPhy::State; //!< PHY state

  public:
    EnergyDepletionTest();           //!< Default constructor
    ~EnergyDepletionTest() override; //!< Destructor

    /**
     * Reset device for new sub test case.
     *
     * @param energyJ Initial battery energy in Joule
     * @param batteryTh Battery depletion threshold (0-1 percentage)
     * @param rxTime (optional) Schedule a PHY RX at provided time > 0
     */
    void Reset(double energyJ, double batteryTh, Time rxTime = Time());

  private:
    /**
     * Callback for tracing changes in the LoRa PHY state
     *
     * @param prev old PHY state
     * @param curr new PHY state
     */
    void OnEndDeviceStateChange(State prev, State curr);

    /**
     * Callback for tracing a device PHY's energy model energy consumption
     *
     * @param prev old value of total energy consumption in Joules
     * @param curr new value of total energy consumption in Joules
     */
    void OnTotalEnergyConsumptionChange(double prev, double curr);

    void DoRun() override;

    Ptr<Node> m_node; //!< LoRaWAN end device node used in tests

    std::vector<State> m_expectedStates; //!< States the PHY must go through

    double m_totalEnergyConsumption;  //!< Track PHY energy consumption in Joules
    size_t m_currentDeviceStateIndex; //!< Track current PHY state of the device
};

EnergyDepletionTest::EnergyDepletionTest()
    : TestCase("Test the energy depletion of a LoRaWAN device")
{
}

EnergyDepletionTest::~EnergyDepletionTest()
{
    m_node = nullptr;
}

void
EnergyDepletionTest::Reset(double energyJ, double batteryTh, Time rxTime)
{
    // Reset simulation engine and tracing
    Simulator::Destroy();
    m_currentDeviceStateIndex = 0;
    m_totalEnergyConsumption = 0;

    // Configure LoRaWAN device
    m_node = CreateObject<Node>();
    m_node->AggregateObject(CreateObject<ConstantPositionMobilityModel>());
    auto dev = CreateObject<LoraNetDevice>();
    auto phy = CreateObject<SimpleEndDeviceLoraPhy>();
    phy->SetChannel(CreateObject<LoraChannel>());
    phy->SetDevice(dev);
    dev->SetPhy(phy);
    LorawanMacHelper macHelper;
    macHelper.SetRegion(LorawanMacHelper::EU);
    macHelper.SetDeviceType(LorawanMacHelper::ED_A);
    auto mac = DynamicCast<ClassAEndDeviceLorawanMac>(macHelper.Install(m_node, dev));
    mac->SetPhy(phy);
    dev->SetMac(mac);
    m_node->AddDevice(dev);
    auto app = CreateObject<PeriodicSender>();
    app->SetInterval(Seconds(1200));
    app->SetInitialDelay(Time());
    app->SetPacketSize(0);
    app->SetNode(m_node);
    m_node->AddApplication(app);

    // Configure and install energy source model on device
    BasicEnergySourceHelper basicSourceHelper;
    basicSourceHelper.Set("BasicEnergySourceInitialEnergyJ", DoubleValue(energyJ));
    basicSourceHelper.Set("BasicEnergySupplyVoltageV", DoubleValue(3.3));
    basicSourceHelper.Set("BasicEnergyLowBatteryThreshold", DoubleValue(batteryTh));
    basicSourceHelper.Set("PeriodicEnergyUpdateInterval", TimeValue(Time::Max()));
    auto source = basicSourceHelper.Install(m_node).Get(0);

    // Configure and install energy consumption model on device
    LoraRadioEnergyModelHelper radioEnergyHelper;
    radioEnergyHelper.Set("SleepCurrentA", DoubleValue(0.1e-6));
    radioEnergyHelper.Set("StandbyCurrentA", DoubleValue(1.4e-3));
    radioEnergyHelper.Set("RxCurrentA", DoubleValue(10.8e-3));
    radioEnergyHelper.SetTxCurrentModel("ns3::LinearLoraTxCurrentModel",
                                        "Eta",
                                        DoubleValue(0.452750),
                                        "Voltage",
                                        DoubleValue(3.3),
                                        "BaseCurrent",
                                        DoubleValue(0.014646));
    auto model = radioEnergyHelper.Install(dev, source).Get(0);

    if (rxTime.IsStrictlyPositive())
    {
        // Force uplinks on 1st channel for deterministic RX1 params
        const auto channels = mac->GetLogicalLoraChannelHelper()->GetRawChannelArray();
        channels.at(1)->DisableForUplink();
        channels.at(2)->DisableForUplink();

        const auto rx1Frequency = channels.at(0)->GetFrequency();
        const auto rx2Frequency = mac->GetSecondReceiveWindowFrequency();

        auto rxPkt = Create<Packet>(0); // empty lorawan packet
        LoraFrameHeader fHdr;
        fHdr.SetAsDownlink();
        rxPkt->AddHeader(fHdr);
        LorawanMacHeader mHdr;
        mHdr.SetFType(LorawanMacHeader::UNCONFIRMED_DATA_DOWN);
        rxPkt->AddHeader(mHdr);
        rxPkt->AddAtEnd(Create<Packet>(4)); // MIC

        // Schedule downlink reception
        auto params = LoraTxParameters();
        params.spreadingFactor = 12;
        params.lowDataRateOptimize = true;
        const auto pktToA = LoraPhy::GetTimeOnAir(rxPkt->GetSize(), params);
        Simulator::ScheduleWithContext(m_node->GetId(),
                                       rxTime,
                                       &SimpleEndDeviceLoraPhy::StartReceive,
                                       phy,
                                       rxPkt,
                                       (rxTime < pktToA + Seconds(2)) ? rx1Frequency : rx2Frequency,
                                       IQPolarity::DOWN,
                                       params.spreadingFactor,
                                       -100,
                                       pktToA);
    }

    // Connect trace sources
    phy->TraceConnectWithoutContext(
        "EndDeviceState",
        MakeCallback(&EnergyDepletionTest::OnEndDeviceStateChange, this));
    model->TraceConnectWithoutContext(
        "TotalEnergyConsumption",
        MakeCallback(&EnergyDepletionTest::OnTotalEnergyConsumptionChange, this));

    // Set maximum simulation time
    Simulator::Stop(Seconds(1300));
}

void
EnergyDepletionTest::OnTotalEnergyConsumptionChange(double prev, double curr)
{
    m_totalEnergyConsumption = curr;
}

void
EnergyDepletionTest::OnEndDeviceStateChange(State old, State curr)
{
    NS_TEST_EXPECT_MSG_LT(m_currentDeviceStateIndex,
                          m_expectedStates.size() - 1,
                          "Too many state transitions");
    NS_TEST_EXPECT_MSG_EQ(old,
                          m_expectedStates.at(m_currentDeviceStateIndex),
                          "Unexpected previous state after transition");
    NS_TEST_EXPECT_MSG_EQ(curr,
                          m_expectedStates.at(m_currentDeviceStateIndex + 1),
                          "Unexpected current state after transition");
    m_currentDeviceStateIndex++;
}

void
EnergyDepletionTest::DoRun()
{
    NS_LOG_DEBUG("EnergyDepletionTest");

    /* Pre-compute expected test values */

    // LoRaWAN defaults
    auto params = LoraTxParameters();
    params.spreadingFactor = 12;
    params.lowDataRateOptimize = true;
    const double txPowerDbm = 14;
    const uint8_t rxWinSymN = 8;

    const auto pktInterval = Seconds(1200);
    const uint32_t phyPayloadLen = 13; // empty lorawan packet
    const auto pktToA = LoraPhy::GetTimeOnAir(phyPayloadLen, params);

    // Energy model parameters
    const double voltageV = 3.3;
    const double txEta = 0.452750;
    const double txBaseCurrentA = 0.014646;
    const double sleepCurrentA = 0.1e-6;
    const double rxCurrentA = 10.8e-3;

    /// @see LinearLoraTxCurrentModel
    const double txCurrentA = DbmToW(txPowerDbm) / (voltageV * txEta) + txBaseCurrentA;
    const double txEnergy = txCurrentA * voltageV * pktToA.GetSeconds();

    const auto rxWinTime = rxWinSymN * LoraPhy::GetTSym(params.spreadingFactor, params.bandwidthHz);
    const double rxWinEnergy = rxCurrentA * voltageV * rxWinTime.GetSeconds();
    const double rxEnergy = rxCurrentA * voltageV * pktToA.GetSeconds();

    // between TX and RX1
    const auto sleepTime1 = Seconds(1);
    const double sleepEnergy1 = sleepCurrentA * voltageV * sleepTime1.GetSeconds();
    // between RX1 and RX2
    const auto sleepTime2 = Seconds(1) - rxWinTime;
    const double sleepEnergy2 = sleepCurrentA * voltageV * sleepTime2.GetSeconds();
    // between RX in RX1 and next TX
    const auto sleepTime3 = pktInterval - pktToA - Seconds(1) - .5 * rxWinTime - pktToA;
    const double sleepEnergy3 = sleepCurrentA * voltageV * sleepTime3.GetSeconds();
    // between RX in RX2 and next TX
    const auto sleepTime4 = pktInterval - pktToA - Seconds(2) - .5 * rxWinTime - pktToA;
    const double sleepEnergy4 = sleepCurrentA * voltageV * sleepTime4.GetSeconds();
    // between RX2 (no RX) and next TX
    const auto sleepTime5 = pktInterval - pktToA - Seconds(2) - rxWinTime;
    const double sleepEnergy5 = sleepCurrentA * voltageV * sleepTime3.GetSeconds();

    static constexpr auto ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J =
        LoraRadioEnergyModel::ENERGY_EPSILON_J;

    // Die during TX
    {
        const double initialEnergy = txEnergy / 2;
        const double lowBatteryTh = .1 * txEnergy / initialEnergy; // anything works
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected at TX end
    {
        const double initialEnergy = txEnergy + sleepEnergy1;
        const double lowBatteryTh = (txEnergy / 2 + sleepEnergy1) / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during SLEEP between TX and RX1
    {
        const double initialEnergy = txEnergy + sleepEnergy1 / 2;
        const double lowBatteryTh = .1 * sleepEnergy1 / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected at RX1 start
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy;
        const double lowBatteryTh = (sleepEnergy1 / 2 + rxWinEnergy) / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during RX1
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy / 2;
        const double lowBatteryTh = .1 * rxWinEnergy / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected upon preamble lock in RX1
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy;
        const double lowBatteryTh = (rxWinEnergy / 2) / initialEnergy;
        const auto rxDelay = pktToA + Seconds(1) + .75 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during reception started in RX1
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + .5 * rxWinEnergy + rxEnergy / 2;
        const double lowBatteryTh = .1 * rxEnergy / initialEnergy;
        const auto rxDelay = pktToA + Seconds(1) + .5 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected on RX termination (RX started in RX1)
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + .5 * rxWinEnergy + rxEnergy + sleepEnergy3;
        const double lowBatteryTh = (rxEnergy / 2 + sleepEnergy3) / initialEnergy;
        const auto rxDelay = pktToA + Seconds(1) + .5 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::STANDBY,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during SLEEP after RX in RX1
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + .5 * rxWinEnergy + rxEnergy + sleepEnergy3 / 2;
        const double lowBatteryTh = .1 * sleepEnergy3 / initialEnergy;
        const auto rxDelay = pktToA + Seconds(1) + .5 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::STANDBY,
            State::SLEEP,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected at RX1 end (no RX)
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2;
        const double lowBatteryTh = (rxWinEnergy / 2 + sleepEnergy2) / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during SLEEP between RX1 and RX2
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 / 2;
        const double lowBatteryTh = .1 * sleepEnergy2 / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected at RX2 start
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 + rxWinEnergy;
        const double lowBatteryTh = (sleepEnergy2 / 2 + rxWinEnergy) / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Low battery detected upon preamble lock in RX2
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 + rxWinEnergy;
        const double lowBatteryTh = (rxWinEnergy / 2) / initialEnergy;
        const auto rxDelay = pktToA + Seconds(2) + .75 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during reception started in RX2
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 + .5 * rxWinEnergy + rxEnergy / 2;
        const double lowBatteryTh = .1 * rxEnergy / initialEnergy;
        const auto rxDelay = pktToA + Seconds(2) + .5 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected on RX termination (RX started in RX2)
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 +
                                     .5 * rxWinEnergy + rxEnergy + sleepEnergy4;
        const double lowBatteryTh = (rxEnergy / 2 + sleepEnergy4) / initialEnergy;
        const auto rxDelay = pktToA + Seconds(2) + .5 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::STANDBY,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during SLEEP after RX in RX2
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 +
                                     .5 * rxWinEnergy + rxEnergy + sleepEnergy4 / 2;
        const double lowBatteryTh = .1 * sleepEnergy4 / initialEnergy;
        const auto rxDelay = pktToA + Seconds(2) + .5 * rxWinTime;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::RX_ACTIVE,
            State::STANDBY,
            State::SLEEP,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh, rxDelay);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Die during RX2 (no RX)
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 + rxWinEnergy / 2;
        const double lowBatteryTh = .1 * rxWinEnergy / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected at RX2 end
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 + rxWinEnergy + sleepEnergy5;
        const double lowBatteryTh = (rxWinEnergy / 2 + sleepEnergy5) / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }

    // Die during SLEEP
    {
        const double initialEnergy =
            txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 + rxWinEnergy + sleepEnergy5 / 2;
        const double lowBatteryTh = .1 * sleepEnergy5 / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_LT(initialEnergy - m_totalEnergyConsumption,
                              ENERGY_DEPLETION_SCHEDULING_TOLERANCE_J,
                              "Unexpected energy consumption");
    }

    // Low battery detected at TX start
    {
        const double initialEnergy = txEnergy + sleepEnergy1 + rxWinEnergy + sleepEnergy2 +
                                     rxWinEnergy + sleepEnergy5 + .1 * txEnergy;
        const double lowBatteryTh = (sleepEnergy5 / 2 + .1 * txEnergy) / initialEnergy;
        m_expectedStates = {
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::RX_ENABLED,
            State::STANDBY,
            State::SLEEP,
            State::TX,
            State::OFF,
        };
        Reset(initialEnergy, lowBatteryTh);
        Simulator::Run();
        NS_TEST_EXPECT_MSG_EQ(m_currentDeviceStateIndex,
                              m_expectedStates.size() - 1,
                              "Unexpected number of state transitions");
        NS_TEST_EXPECT_MSG_GT_OR_EQ(m_totalEnergyConsumption,
                                    initialEnergy * (1 - lowBatteryTh),
                                    "Unexpected energy consumption");
    }
}

/**
 * @ingroup lorawan
 *
 * The TestSuite class names the TestSuite, identifies what type of TestSuite, and enables the
 * TestCases to be run. Typically, only the constructor for this class must be defined
 */
class LorawanTestSuite : public TestSuite
{
  public:
    LorawanTestSuite(); //!< Default constructor
};

LorawanTestSuite::LorawanTestSuite()
    : TestSuite("lorawan", Type::UNIT)
{
    // LogComponentEnable("LorawanTestSuite", LOG_LEVEL_DEBUG);
    // LogComponentEnable("LorawanMac", LOG_LEVEL_DEBUG);
    // LogComponentEnable("EndDeviceLorawanMac", LOG_LEVEL_DEBUG);
    // LogComponentEnable("ClassAEndDeviceLorawanMac", LOG_LEVEL_DEBUG);
    // LogComponentEnable("SimpleEndDeviceLoraPhy", LOG_LEVEL_DEBUG);
    // LogComponentEnable("EndDeviceLoraPhy", LOG_LEVEL_DEBUG);
    // LogComponentEnable("LoraPhy", LOG_LEVEL_DEBUG);
    // LogComponentEnable("LoraChannel", LOG_LEVEL_DEBUG);
    // LogComponentEnable("LoraFrameHeader", LOG_LEVEL_DEBUG);
    // LogComponentEnable("BasicEnergySource", LOG_LEVEL_DEBUG);
    // LogComponentEnable("LoraRadioEnergyModel", LOG_LEVEL_DEBUG);
    // LogComponentEnableAll(LOG_PREFIX_FUNC);
    // LogComponentEnableAll(LOG_PREFIX_NODE);
    // LogComponentEnableAll(LOG_PREFIX_TIME);

    AddTestCase(new InterferenceTest, Duration::QUICK);
    AddTestCase(new LorawanAddressTest, Duration::QUICK);
    AddTestCase(new HeaderTest, Duration::QUICK);
    AddTestCase(new ReceivePathTest, Duration::QUICK);
    AddTestCase(new LogicalLoraChannelTest, Duration::QUICK);
    AddTestCase(new TimeOnAirTest, Duration::QUICK);
    AddTestCase(new PhyConnectivityTest, Duration::QUICK);
    AddTestCase(new MacCommandTest, Duration::QUICK);
    AddTestCase(new AdrBackoffTest, Duration::QUICK);
    AddTestCase(new RetransmissionTest, Duration::QUICK);
    AddTestCase(new EnergyDepletionTest, Duration::QUICK);
    AddTestCase(new CroceInterferenceTest, Duration::QUICK);
}

// Do not forget to allocate an instance of this TestSuite
static LorawanTestSuite lorawanTestSuite;
