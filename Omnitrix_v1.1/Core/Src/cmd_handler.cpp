/*
 * cmd_handler.cpp
 *
 *  Created on: 17-Oct-2026
 *      Author: ashish
 */
#include <UartIO.h>
#include <InterfaceStream.h>
#include "cmd_handler.h"
#include "as_pkt.hpp"

extern InterfaceStream cout;
extern InterfaceStream debugIO;
extern UartIO MainUart;

AsPkt SendPacket; //kept global to avoid the stacking and unstacking of sizeof(AsPkt)
char OutBuffer[512];

void send_operation_ack(const ACKFLAG Flag);

void decode_packet(const AsPkt &Pkt)
{
	ACKFLAG Flag =  ACKFLAG::ACK; // TO prevent the Flag from having some invalid value
	bool ackSendFlag = false;

//	debugIO << "Got the packet" << endl;
//	debugIO << "Payload Length - " << Pkt.length << endl;
//	debugIO << "Flags - " << static_cast<int>(Pkt.flagsRaised) << endl;
//	debugIO << "PacketID - " << static_cast<int> (Pkt.pkt_id) << endl;
//	debugIO << "Packet : ";
//
//    for(uint16_t Iter = 0; Iter < Pkt.length; ++Iter)
//    {
//    	debugIO << "0x" << hex(Pkt.payload[Iter]) << ' ';
//    }

    debugIO << endl;

    switch(Pkt.pkt_id)
    {
        case PktID::FIRMWARE_UPDATE:
        	send_operation_ack(ACKFLAG::ACK_BOOT_RESP1);
        	HAL_Delay(5);
        	NVIC_SystemReset();
        	break;

//        case PktID::GNSS_DATA:
//        	decode_gnss_data(DecodeBuffering(Pkt.payload, Pkt.length));
////        	print_gnss_data(debugIO, gnssInfo);
////        	HAL_Delay(10);
//        	make_nmea_snprintf(gnssInfo, OutBuffer, sizeof(OutBuffer));
//        	debugIO << "\r\n" << OutBuffer << endl;
//        	HAL_Delay(50);
//        	break;

        default:
            break;
    }

    if(ackSendFlag)
    {
    	send_operation_ack(Flag);
    }
}

/*
 * Send Configuration Acknowledgment
 */
void send_operation_ack(const ACKFLAG Flag)
{
    SendPacket.reset();
    SendPacket.pkt_id = PktID::OPERATION_ACK;
    const uint8_t payload = static_cast<uint8_t>(Flag);

    SendPacket.make_packet(&payload, 1);

    MainUart.write(SendPacket.payload, SendPacket.length);
}


