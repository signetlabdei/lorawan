/*
 * Copyright (c) 2017 University of Padova
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Davide Magrin <magrinda@dei.unipd.it>
 *         Martina Capuzzo <capuzzom@dei.unipd.it>
 *
 * Modified by: Peggy Anderson <peggy.anderson@usask.ca>
 */

#ifndef END_DEVICE_LORAWAN_MAC_H
#define END_DEVICE_LORAWAN_MAC_H

#include "lora-frame-header.h"
#include "lorawan-mac-header.h"
#include "lorawan-mac.h"

#include "ns3/random-variable-stream.h"
#include "ns3/traced-value.h"

namespace ns3
{
namespace lorawan
{

enum class CodingRate : uint8_t;

/**
 * @ingroup lorawan
 *
 * Class representing the MAC layer of a LoRaWAN device.
 */
class EndDeviceLorawanMac : public LorawanMac
{
  public:
    /**
     *  Register this type.
     *  @return The object TypeId.
     */
    static TypeId GetTypeId();

    EndDeviceLorawanMac();           //!< Default constructor
    ~EndDeviceLorawanMac() override; //!< Destructor

    static constexpr uint16_t ADR_ACK_LIMIT = 64; //!< ADRACKCnt threshold for setting ADRACKReq
    static constexpr uint16_t ADR_ACK_DELAY = 32; //!< ADRACKCnt threshold for ADR backoff action

    /**
     * Send a packet.
     *
     * The MAC layer of the end device will take care of using the right parameters. This function
     * may return immediately if the packet cannot be sent with the current MAC parameters, or it
     * may automatically reschedule itself later on if the device has exhausted it duty cycle budget
     * or if it is currently busy on another task.
     *
     * @param packet The packet to send.
     */
    void Send(Ptr<Packet> packet) override;

    /**
     * Evaluate whether this packet can be sent in the current device state
     *
     * @param [in] packet The packet to be evaluated
     * @param [out] nextTxDelay Minimum delay for sending the packet
     * @return Whether the packet can be sent in the current device state
     */
    bool ValidatePacketForSend(Ptr<const Packet> packet, Time& nextTxDelay) const;

    /**
     * Add a MAC command to the list of those that will be sent out in the next packet.
     *
     * @param macCommand A pointer to the MAC command.
     */
    void AddMacCommand(Ptr<MacCommand> macCommand);

    /**
     * Signals to the network server that this device will or may not comply with LinkADRReq
     * settings (data rate, transmission power and number of retransmissions) received in downlink.
     * This also controls whether the local ADR backoff procedure can reset configurations in case
     * of connectivity loss. A false value effectively allows for a fully static transmission
     * parameters configuration.
     *
     * @note Setting this to false does not prevent the device from setting the ADRACKReq bit
     * in its FHDR to request a keepalive downlink message from the server.
     *
     * @param adr The ADR bit.
     */
    void SetUplinkAdrBit(bool adr);

    /**
     * Get the current value of the device's uplink ADR bit of the LoRaWAN FHDR.
     *
     * @return true The device will comply with data rate, transmission power and number of
     * retransmissions settings received from the network server via LinkADRReq.
     * @return false Signals to the network server that the device may not comply with the data
     * rate, transmission power and number of retransmissions settings received via LikADRReq.
     */
    bool GetUplinkAdrBit() const;

    /**
     * Set the max number of unacknowledged redundant transmissions of each packet. If,
     * after a transmission, any acknowledgement is received, no more are sent for that packet.
     *
     * @param nbTrans The number of transmissions.
     */
    void SetMaxNumberOfTransmissions(uint8_t nbTrans);

    /**
     * Get the max number of unacknowledged redundant transmissions of each packet. If,
     * after a transmission, any acknowledgement is received, no more are sent for that packet.
     *
     * @return The number of transmissions as uint8_t.
     */
    uint8_t GetMaxNumberOfTransmissions();

    /**
     * Set the data rate this end device will use when transmitting. For End
     * Devices, this value is assumed to be fixed, and can be modified via MAC
     * commands issued by the gateway.
     *
     * @param dataRate The dataRate to use when transmitting.
     */
    void SetDataRate(uint8_t dataRate);

    /**
     * Get the data rate this end device is set to use.
     *
     * @return The data rate this device uses when transmitting.
     */
    uint8_t GetDataRate();

    /**
     * Get the transmission power this end device is set to use.
     *
     * @return The transmission ERP [dBm] this device uses when transmitting.
     */
    double GetTransmissionPowerDbm();

    /**
     * Set the transmission power of this end device.
     *
     * @param txPowerDbm The transmission ERP [dBm] value.
     */
    void SetTransmissionPowerDbm(double txPowerDbm);

    /**
     * Set the network address of this device.
     *
     * @param address The address to set.
     */
    void SetDeviceAddress(LoraDeviceAddress address);

    /**
     * Get the network address of this device.
     *
     * @return This device's address.
     */
    LoraDeviceAddress GetDeviceAddress();

    /**
     * Get the last known link margin from the demodulation floor.
     *
     * This is intended for asynchronous polling by the Application layer of the device. For
     * synchronous behavior provide a callback using the trace system.
     *
     * @return The last known link margin [dB]
     */
    uint8_t GetLastKnownLinkMarginDb() const;

    /**
     * Get the last known number of gateways concurrently receiving transmissions from the device.
     *
     * This is intended for asynchronous polling by the Application layer of the device. For
     * synchronous behavior provide a callback using the trace system.
     *
     * @return The last known number of receiver gateways.
     */
    uint8_t GetLastKnownGatewayCount() const;

    /**
     * Get the aggregated duty cycle.
     *
     * @return A time instance containing the aggregated duty cycle in fractional form.
     */
    double GetAggregatedDutyCycle();

    /**
     * Set the frame type to send when the Send method is called.
     *
     * @param fType The frame type.
     */
    void SetFType(LorawanMacHeader::FType fType);

    /**
     * Get the frame type to send when the Send method is called.
     *
     * @return The frame type.
     */
    LorawanMacHeader::FType GetFType();

    /**
     * Get the current value of the LoRaWAN uplink frame counter (FCnt) of this device
     *
     * @return This device's current uplink frame counter (FCnt)
     */
    uint16_t GetUplinkFrameCounter() const;

  protected:
    /**
     * Current packet transmission context tracking transmissions attempts mandated by the protocol
     */
    struct PacketTxContext
    {
        Ptr<Packet> packet = nullptr; //!< A pointer to the packet being transmitted
        Time firstAttempt = Time();   //!< Timestamp of the first transmission of the packet
        bool needsAck = false;        //!< Whether the packet requires explicit acknowledgment
        int8_t nbTxLeft = 0;          //!< Number of transmission attempts left for this packet
    };

    /**
     * Postpone transmission to the specified time.
     *
     * @param nextTxDelay Delay at which the transmission will be performed.
     * @param packet The packet to delay the transmission of.
     */
    void PostponeTransmission(Time nextTxDelay, Ptr<Packet> packet);

    /**
     * Find a suitable channel for transmission. The channel is chosen randomly among the
     * ones that are available in the end device, based on their duty cycle limitations.
     *
     * @return A pointer to the channel.
     */
    Ptr<LogicalLoraChannel> GetRandomChannelForTx();

    /**
     * Take action on the commands contained on this FrameHeader.
     *
     * @param frameHeader The frame header.
     */
    void ApplyMACCommands(LoraFrameHeader frameHeader);

    /**
     * TracedCallback signature for the (re)transmission and acknowledgement process outcome of
     * confirmed uplink packets.
     *
     * @param [in] txCount Number of transmissions attempted during the process.
     * @param [in] ack Whether the transmission process led to network acknowledgement.
     * @param [in] firstAttempt Timestamp of the initial transmission attempt.
     * @param [in] packet The packet being transmitted.
     */
    typedef void (*ConfirmedTxOutcomeCallback)(uint8_t txCount,
                                               bool ack,
                                               Time firstAttempt,
                                               Ptr<Packet> packet);

    /// Traced Callback: confirmed transmission process outcome event.
    TracedCallback<uint8_t, bool, Time, Ptr<Packet>> m_confirmedTxOutcomeCallback;

    PacketTxContext m_txContext; //!< Structure containing the transmission context for the last
                                 //!< packet sent by this device, used to track retransmissions.
    /**
     * @brief The event of transmitting a packet at a later moment.
     *
     * A packet transmission is scheduled for the future in the following cases:
     * - Duty cycle restrictions apply (either legal or imposed by the network)
     * - The application layer wants to send but the device is currently busy
     * - A packet needs to be retransmitted later by the LoRaWAN MAC protocol
     *
     * This Event is used to cancel postponed transmissions in case the application layer wants to
     * send a new packet, overwriting the one currently scheduled. Notice that this can be used to
     * interrupt an ongoing retransmission process. It somewhat acts as a size-1 queue of packets
     * to be sent.
     */
    EventId m_nextTx;

    Ptr<UniformRandomVariable>
        m_uniformRV; //!< An uniform random variable, used to randomly pick from the channel list
                     //!< and to sample random retransmission scheduling backoff.

    LoraDeviceAddress m_address;                 //!< The LoRaWAN address of this device.
    std::list<Ptr<MacCommand>> m_macCommandList; //!< List of the MAC commands that need to be
                                                 //!< applied to the next UL packet.

    uint16_t m_fCnt;      //!< Current value of the uplink frame counter
    uint16_t m_adrAckCnt; //!< ADRACKCnt counter of the number of consecutive uplinks without
                          //!< downlink reply from the server. Reset upon reception of any Class A
                          //!< downlink destined to the device.

    TracedValue<uint8_t> m_dataRate; //!< The data rate this device is using to transmit.
    TracedValue<double>
        m_txPowerDbm;  //!< The transmission ERP [dBm] this device is currently using.
    uint8_t m_nbTrans; //!< Default number of repeated transmissions of each packet.

    CodingRate m_codingRate; //!< The coding rate used by this device.
    bool m_headerDisabled; //!< Whether or not the LoRa PHY header is disabled for communications by
                           //!< this device.

    /**
     * @brief The duration of reception windows in number of symbols. This is converted to time by
     * the PHY layer based or the reception parameters used.
     *
     * The downlink preamble transmitted by the gateways contains 8 symbols. The receiver requires 5
     * symbols to detect the preamble and synchronize. Therefore there must be a 5 symbols overlap
     * between the receive window and the transmitted preamble. (Ref: Recommended SX1272/76 Settings
     * for EU868 LoRaWAN Network Operation )
     */
    uint8_t m_receiveWindowDurationInSymbols;

    double m_lastRxSnr; //!< Record latest reception SNR measurement to provide via DevStatusAns

    Time m_lastTxStartTime; //!< Record of the last transmission start time
    Time m_lastTxDuration;  //!< Record of the last transmission duration

  private:
    /**
     * Apply ADR backoff as in LoRaWAN specification, V1.0.4 (2020) on the provided input
     * parameters passed by reference. This is useful for testing whether a packet could be sent
     * without changing the device state or interrupting any ongoing retransmission process.
     *
     * @param [in,out] txPowerDbm Output transmission power [dBm]
     * @param [in,out] dataRate LoRaWAN MAC data rate
     * @param [in,out] nbTrans Number of redundant packet transmissions
     * @param [in,out] txChannelArray Array of channels for uplink transmission
     */
    static void DoExecuteADRBackoff(double& txPowerDbm,
                                    uint8_t& dataRate,
                                    uint8_t& nbTrans,
                                    const std::vector<Ptr<LogicalLoraChannel>>& txChannelArray);

    /**
     * Check whether the size of the application payload is under the maximum allowed.
     *
     * From LoRaWAN L2 1.0.4 Specification (TS001-1.0.4), Section 4.3.2: "N is the number of octets
     * of the application payload and SHALL be equal to or less than N ≤ M − 1 − (length of FHDR in
     * octets), where M is the maximum MACPayload length. The valid ranges of both N and M are
     * region-specific and defined in the "LoRaWAN Regional Parameters" [RP002] document."
     *
     * @param appPayloadSize Number of bytes of the application payload.
     * @param dataRate Data rate to evaluate the max MACPayload for.
     * @return Whether the payload size is valid.
     */
    bool IsPayloadSizeValid(uint32_t appPayloadSize, uint8_t dataRate) const;

    /**
     * Get the set of active transmission channels among the provided array which are compatible
     * with the a certain data rate and transmission power.
     *
     * @param txChannelArray Set of transmission channels to evaluate
     * @param dataRate Data rate that the channels need to be compatible with
     * @param txPowerDbm Transmission power [dBm] that the channels need to be compatible with
     * @return A (possibly empty) vector of compatible transmission channels.
     */
    std::vector<Ptr<LogicalLoraChannel>> GetCompatibleTxChannels(
        const std::vector<Ptr<LogicalLoraChannel>>& txChannelArray,
        uint8_t dataRate,
        double txPowerDbm) const;

    /**
     * Find the base minimum wait time before the next possible transmission based on channels legal
     * duty cycle, server-imposed aggregated duty-cycle, and device class operation.
     *
     * @warning This function does not check whether the input channels are compatible with other
     * device transmission parameters (data rate, output power), filtering is left to the caller
     *
     * @param [in] txChannelArray Array of channels to use for duty cycle evaluation
     *
     * @return The base minimum wait time.
     */
    Time GetNextTransmissionDelay(const std::vector<Ptr<LogicalLoraChannel>>& txChannelArray) const;

    /**
     * Compute the wait time imposed by the aggregated duty-cycle set by the network
     * server via DutyCycleReq MAC command
     *
     * @return The wait Time before the next MAC send from the aggregated duty-cycle.
     */
    Time GetAggregatedDutyCycleWaitTime() const;

    /**
     * Find the minimum wait time before the next possible transmission based
     * on end device's Class Type scheduled operations.
     *
     * @return The wait Time before the next MAC send.
     */
    virtual Time GetNextClassTransmissionDelay() const = 0;

    /**
     * Perform operations to update the MAC layer with the new packet context and call SendToPhy
     * function. This function does not fail, only call it after doing the appropriate checks.
     *
     * @param packet The packet to send.
     */
    virtual void DoSend(Ptr<Packet> packet);

    /**
     * Execute ADR backoff as in LoRaWAN specification, V1.0.4 (2020) on this device
     */
    void ExecuteADRBackoff();

    /**
     * Add the necessary options and MAC commands to the LoraFrameHeader.
     *
     * @param frameHeader The frame header on which to apply the options.
     */
    void ApplyNecessaryOptions(LoraFrameHeader& frameHeader);

    /**
     * Add the necessary options and MAC commands to the LorawanMacHeader.
     *
     * @param macHeader The mac header on which to apply the options.
     */
    void ApplyNecessaryOptions(LorawanMacHeader& macHeader);

    /**
     * Gather PHY transmission parameters and send a packet through the LoRa physical layer.
     *
     * @param packet The packet to send.
     */
    virtual void SendToPhy(Ptr<Packet> packet) = 0;

    void TxFinished(Ptr<const Packet> packet) override = 0;
    void Receive(Ptr<const Packet> packet) override = 0;
    void FailedReception(Ptr<const Packet> packet) override = 0;

    /**
     * Perform the actions that need to be taken when receiving a LinkCheckAns command.
     *
     * @param margin The margin value of the command.
     * @param gwCnt The gateway count value of the command.
     */
    void OnLinkCheckAns(uint8_t margin, uint8_t gwCnt);

    /**
     * Perform the actions that need to be taken when receiving a LinkAdrReq command.
     *
     * @param dataRate The data rate value of the command.
     * @param txPower The transmission power value of the command.
     * @param chMask Mask of enabled channels of the command.
     * @param chMaskCntl Indicator of the 16 channel bank to apply the chMask to.
     * @param nbTrans The number of repetitions prescribed by the command.
     */
    void OnLinkAdrReq(uint8_t dataRate,
                      uint8_t txPower,
                      uint16_t chMask,
                      uint8_t chMaskCntl,
                      uint8_t nbTrans);

    /**
     * Perform the actions that need to be taken when receiving a DutyCycleReq command.
     *
     * @param maxDutyCycle The aggregate duty cycle encoded by the command.
     */
    void OnDutyCycleReq(uint8_t maxDutyCycle);

    /**
     * Perform the actions that need to be taken when receiving a RxParamSetupReq
     * command based on the Device's Class Type.
     *
     * @param rx1DrOffset The first reception window data rate offset to set.
     * @param rx2DataRate The data rate to use for the second receive window.
     * @param frequencyHz The frequency [Hz] to use for the second receive window.
     */
    virtual void OnRxParamSetupReq(uint8_t rx1DrOffset,
                                   uint8_t rx2DataRate,
                                   double frequencyHz) = 0;

    /**
     * Perform the actions that need to be taken when receiving a DevStatusReq command.
     */
    void OnDevStatusReq();

    /**
     * Perform the actions that need to be taken when receiving a NewChannelReq command.
     *
     * @param chIndex The ChIndex field of the received NewChannelReq command.
     * @param frequencyHz The Frequency [Hz] field of the received NewChannelReq command.
     * @param minDataRate The MinDR field of the received NewChannelReq command.
     * @param maxDataRate The MaxDR field of the received NewChannelReq command.
     */
    void OnNewChannelReq(uint8_t chIndex,
                         uint32_t frequencyHz,
                         uint8_t minDataRate,
                         uint8_t maxDataRate);

    LorawanMacHeader::FType
        m_fType; //!< The frame type to apply to packets sent with the Send method.

    bool m_adr; //!< Uplink ADR bit contained in the FCtrl field of the LoRaWAN FHDR.
                //!< Controlled by the device, if set to false signals the network server
                //!< that the device may not accept attempts to control the number of
                //!< retransmissions, the data rate, or the TX power with downlink
                //!< LinkADRReq commands. This also allows the device's local ADR backoff
                //!< procedure to reset configurations in case of connectivity loss.

    TracedValue<double> m_aggregatedDutyCycle; //!< The aggregated duty cycle this device needs to
                                               //!< respect across all sub-bands.

    TracedValue<uint8_t> m_lastKnownLinkMarginDb; //!< Last known best link margin [dB] from the
                                                  //!< demodulation floor, obtained via LinkCheckReq
    TracedValue<uint8_t> m_lastKnownGatewayCount; //!< Last known number of gateways in range of
                                                  //!< this end device, obtained via LinkCheckReq

    bool m_adrAckReq; //!< ADRACKReq bit, set to 1 after ADR_ACK_LIMIT consecutive uplinks without
                      //!< downlink messages received from the server. It requests the server to
                      //!< send a downlink for keepalive purposes.
};

} // namespace lorawan
} // namespace ns3

#endif /* END_DEVICE_LORAWAN_MAC_H */
