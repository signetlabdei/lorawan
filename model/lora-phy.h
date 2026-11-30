/*
 * Copyright (c) 2017 University of Padova
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Davide Magrin <magrinda@dei.unipd.it>
 */

#ifndef LORA_PHY_H
#define LORA_PHY_H

#include "lora-interference-helper.h"

#include "ns3/mobility-model.h"
#include "ns3/net-device.h"

namespace ns3
{
namespace lorawan
{

class LoraChannel;

/**
 * @ingroup lorawan
 *
 * I/Q Polarity of LoRa transmission symbols
 *
 * In LoRa, uplink symbols are often called upchirps and downlink symbols downchirps. They represent
 * symbols of opposite I/Q polarity in the LoRa Chirp Spread Spectrum (CSS) modulation.
 */
enum class IQPolarity
{
    UP,  //!< Uplink / Upchirp / Normal polarity
    DOWN //!< Downlink / Downchirp / Inverted polarity
};

/**
 * Allow logging of IQPolarity like any other data type.
 */
std::ostream& operator<<(std::ostream& os, const IQPolarity& iqPolarity);

/**
 * @ingroup lorawan
 *
 * Enumeration of the LoRa supported coding rates
 */
enum class CodingRate : uint8_t
{
    CR_4_5 = 1, //!< Coding rate 4/5
    CR_4_6,     //!< Coding rate 4/6
    CR_4_7,     //!< Coding rate 4/7
    CR_4_8,     //!< Coding rate 4/8
};

/**
 * Allow logging of CodingRate like any other data type.
 */
std::ostream& operator<<(std::ostream& os, const CodingRate& codingRate);

/**
 * Allow parsing of CodingRate from CommandLine.
 */
std::istream& operator>>(std::istream& is, CodingRate& codingRate);

/**
 * @ingroup lorawan
 *
 * Structure to collect all parameters that are used to compute the duration of
 * a packet (excluding payload length).
 */
struct LoraTxParameters
{
    // Modulation parameters
    uint8_t spreadingFactor = 7;                //!< Symbol Spreading Factor (SF)
    uint32_t bandwidthHz = 125'000;             //!< Transmission bandwidth in Hz
    CodingRate codingRate = CodingRate::CR_4_5; //!< Transmission coding rate
    bool lowDataRateOptimize = false; //!< Low Data Rate Optimization (mandated for SF11 and SF12)
    // PHY packet parameters
    uint16_t preambleLenSymb = 8; //!< Number of symbols in the packet preamble
    bool implicitHeader = false;  //!< Whether to use implicit header mode
    bool crcEnabled = true;       //!< Whether Cyclic Redundancy Check (CRC) is enabled
};

/**
 * Allow logging of LoraTxParameters like with any other data type.
 */
std::ostream& operator<<(std::ostream& os, const LoraTxParameters& params);

/**
 * @ingroup lorawan
 *
 * Base class for PHY layers implementing the LoRa modulation scheme.
 *
 * This class features common callbacks and defines the interfaces that are used
 * to send and receive packets at the PHY layer. Furthermore, it features an
 * implementation of the GetTimeOnAir function, used to compute the actual
 * duration of a packet based on a series of parameters that are collected in
 * LoraTxParameters objects.
 */
class LoraPhy : public Object
{
  public:
    /**
     * Type definition for a callback for when a packet is correctly received.
     *
     * This callback can be set by an upper layer that wishes to be informed of
     * correct reception events.
     */
    typedef Callback<void, Ptr<const Packet>> RxOkCallback;

    /**
     * Type definition for a callback for when a packet reception fails.
     *
     * This callback can be set by an upper layer that wishes to be informed of
     * failed reception events.
     */
    typedef Callback<void, Ptr<const Packet>> RxFailedCallback;

    /**
     * Type definition for a callback to call when a packet has finished sending.
     *
     * This callback is used by the MAC layer, to determine when to open a receive
     * window.
     */
    typedef Callback<void, Ptr<const Packet>> TxFinishedCallback;

    /**
     * Compute the symbol time from spreading factor and bandwidth.
     *
     * @param spreadingFactor The spreading factor.
     * @param bandwidthHz The bandwidth in Hz.
     * @return TSym, the time required to send a LoRa modulation symbol.
     */
    static Time GetTSym(uint8_t spreadingFactor, uint32_t bandwidthHz);

    /**
     * Compute the total transmission time for a physical packet based on modulation parameters.
     *
     * Besides from the ones saved in LoraTxParameters, the packet's payload (obtained through a
     * Packet::GetSize() call to account for the presence of Headers and Trailers) also influences
     * the packet transmit time.
     *
     * @param phyPayloadLen The total number of Bytes that need to be transmitted.
     * @param txParams The set of parameters that will be used for transmission.
     * @return The time needed to transmit the packet.
     */
    static Time GetTimeOnAir(uint32_t phyPayloadLen, const LoraTxParameters& txParams);

    /**
     * Compute the maximum payload size in bytes that can be sent in a time window based on
     * modulation parameters. This implements the inverted formula of GetTimeOnAir
     *
     * @param txTime The transmission window duration.
     * @param txParams The set of parameters that will be used for transmission.
     * @return The maximum payload that can be sent.
     */
    uint32_t GetMaxPayloadLen(Time txTime, const LoraTxParameters& txParams);

    /**
     *  Register this type.
     *  @return The object TypeId.
     */
    static TypeId GetTypeId();

    LoraPhy();           //!< Default constructor
    ~LoraPhy() override; //!< Destructor

    /**
     * Instruct the PHY to send a packet according to some parameters.
     *
     * @param packet The packet to send.
     * @param frequencyHz The frequency on which to transmit.
     * @param iqPolarity The transmission's I/Q polarity (uplink or downlink).
     * @param txParams The desired transmission parameters.
     * @param txPowerDbm The power in dBm with which to transmit the packet.
     */
    virtual void Send(Ptr<Packet> packet,
                      uint32_t frequencyHz,
                      IQPolarity iqPolarity,
                      const LoraTxParameters& txParams,
                      double txPowerDbm) = 0;

    /**
     * Start receiving a packet.
     *
     * This method is typically called by LoraChannel.
     *
     * @param packet The packet that is arriving at this PHY layer.
     * @param frequencyHz The frequency this packet is being transmitted on.
     * @param iqPolarity The transmission's I/Q polarity (uplink or downlink).
     * @param spreadingFactor The Spreading Factor of the arriving packet.
     * @param rxPowerDbm The power of the arriving packet (assumed to be constant for the whole
     * reception).
     * @param duration The on air time of this packet.
     */
    virtual void StartReceive(Ptr<Packet> packet,
                              uint32_t frequencyHz,
                              IQPolarity iqPolarity,
                              uint8_t spreadingFactor,
                              double rxPowerDbm,
                              Time duration) = 0;

    /**
     * Whether this device is transmitting or not.
     *
     * @return True if the device is currently transmitting a packet, false
     * otherwise.
     */
    virtual bool IsTransmitting() const = 0;

    /**
     * Whether this device is listening on the specified frequency or not.
     *
     * @param frequencyHz The frequency [Hz] to query.
     * @return True if the device is listening on that frequency, false
     * otherwise.
     */
    virtual bool IsOnFrequency(uint32_t frequencyHz) const = 0;

    /**
     * Set the callback to call after transmission of a packet.
     *
     * This method is typically called by an upper MAC layer that wants to be
     * notified after the transmission of a packet.
     *
     * @param callback The TxFinishedCallback instance.
     */
    void SetTxFinishedCallback(TxFinishedCallback callback);

    /**
     * Set the callback to call upon successful reception of a packet.
     *
     * This method is typically called by an upper MAC layer that wants to be
     * notified after the successful reception of a packet.
     *
     * @param callback The RxOkCallback instance.
     */
    void SetReceiveOkCallback(RxOkCallback callback);

    /**
     * Set the callback to call upon failed reception of a packet we were
     * previously locked on.
     *
     * This method is typically called by an upper MAC layer that wants to be
     * notified after the failed reception of a packet.
     *
     * @param callback The RxFailedCallback instance.
     */
    void SetReceiveFailedCallback(RxFailedCallback callback);

    /**
     * Get the mobility model associated to this PHY.
     *
     * @return The MobilityModel associated to this PHY.
     */
    Ptr<MobilityModel> GetMobility();

    /**
     * Set the mobility model associated to this PHY.
     *
     * @param mobility The mobility model to associate to this PHY.
     */
    void SetMobility(Ptr<MobilityModel> mobility);

    /**
     * Set the LoraChannel instance PHY transmits on.
     *
     * Typically, there is only one instance per simulation.
     *
     * @param channel The LoraChannel instance this PHY will transmit on.
     */
    void SetChannel(Ptr<LoraChannel> channel);

    /**
     * Get the channel instance associated to this PHY.
     *
     * @return The LoraChannel instance this PHY transmits on.
     */
    Ptr<LoraChannel> GetChannel() const;

    /**
     * Get the NetDevice associated to this PHY.
     *
     * @return The NetDevice associated to this PHY.
     */
    Ptr<NetDevice> GetDevice() const;

    /**
     * Set the NetDevice that owns this PHY.
     *
     * @param device The NetDevice this PHY will reference as its owner.
     */
    void SetDevice(Ptr<NetDevice> device);

  protected:
    // Callbacks

    /**
     * The callback to perform upon the end of a transmission.
     */
    TxFinishedCallback m_txFinishedCallback;

    /**
     * The callback to perform upon correct reception of a packet.
     */
    RxOkCallback m_rxOkCallback;

    /**
     * The callback to perform upon failed reception of a packet we were locked on.
     */
    RxFailedCallback m_rxFailedCallback;

    // Member objects

    Ptr<NetDevice> m_device; //!< The net device this PHY is attached to.

    Ptr<LoraChannel> m_channel; //!< The channel this PHY transmits on.

    LoraInterferenceHelper m_interference; //!< The LoraInterferenceHelper associated to this PHY.

    // Trace sources

    /**
     * The trace source fired when a packet transmission starts.
     */
    TracedCallback<Ptr<const Packet>, uint32_t> m_startSending;

    /**
     * The trace source fired when a packet transmission concludes.
     */
    TracedCallback<Ptr<const Packet>> m_stopSending;

    /**
     * The trace source fired when a packet begins the reception process from the
     * medium.
     */
    TracedCallback<Ptr<const Packet>> m_phyRxBeginTrace;

    /**
     * The trace source fired when a packet reception ends.
     */
    TracedCallback<Ptr<const Packet>> m_phyRxEndTrace;

    /**
     * The trace source fired when a packet was correctly received.
     */
    TracedCallback<Ptr<const Packet>, uint32_t> m_successfullyReceivedPacket;

    /**
     * The trace source fired when a packet cannot be received because its power
     * is below the sensitivity threshold.
     */
    TracedCallback<Ptr<const Packet>, uint32_t> m_underSensitivity;

    /**
     * The trace source fired when a packet cannot be correctly received because
     * of interference.
     */
    TracedCallback<Ptr<const Packet>, uint32_t> m_interferedPacket;

    /**
     * The trace source fired when a packet is received with a CRC error.
     */
    TracedCallback<Ptr<const Packet>, uint32_t> m_malformedPacket;

  private:
    /**
     * Internal call when transmission of a packet finishes.
     *
     * Calls to this function are typically scheduled by the Send function.
     *
     * @param packet A pointer to the packet that has been transmitted.
     */
    virtual void TxFinished(Ptr<const Packet> packet) = 0;

    /**
     * Finish reception of a packet.
     *
     * This method is scheduled by StartReceive, based on the packet duration. By
     * passing a LoraInterferenceHelper Event to this method, the class will be
     * able to identify the packet that is being received among all those that
     * were registered as interference by StartReceive.
     *
     * @param packet The received packet.
     * @param event The event tied to this packet in the LoraInterferenceHelper.
     */
    virtual void EndReceive(Ptr<Packet> packet, Ptr<LoraInterferenceHelper::Event> event) = 0;

    Ptr<MobilityModel> m_mobility; //!< The mobility model associated to this PHY.
};

} // namespace lorawan
} // namespace ns3

#endif /* LORA_PHY_H */
