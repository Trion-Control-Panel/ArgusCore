/*
 * This file is part of the ArgusCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ARGUSCORE_PROXY_PROTOCOL_H
#define ARGUSCORE_PROXY_PROTOCOL_H

#include "Define.h"
#include "Optional.h"
#include <boost/asio/ip/address.hpp>
#include <span>

// Reader for the PROXY protocol header (versions 1 and 2) that HAProxy, nginx and similar TCP proxies put in front
// of a forwarded connection to tell the server the address of the real client.
// https://www.haproxy.org/download/2.8/doc/proxy-protocol.txt
namespace Trinity::Net::ProxyProtocol
{
// Longest version 1 header, "\r\n" included
inline constexpr std::size_t MaxV1HeaderSize = 107;

// Size of the fixed part of a version 2 header: 12 bytes signature, version/command, family/transport, length
inline constexpr std::size_t V2FixedHeaderSize = 16;

// Longest accepted variable part of a version 2 header (addresses and TLV vectors); the format allows 65535
inline constexpr std::size_t MaxV2PayloadSize = 4096;

enum class ParseStatus : uint8
{
    Complete,   // a whole header was read
    Incomplete, // BytesNeeded more bytes have to be read before parsing again
    Invalid     // not a PROXY protocol header, or one this reader refuses
};

struct ParseResult
{
    ParseStatus Status = ParseStatus::Invalid;

    // Incomplete: how many more bytes to read. Reading exactly this many never reads past the end of the header,
    // so the bytes of the client's own protocol (a TLS handshake, for example) are left in the socket.
    std::size_t BytesNeeded = 0;

    // Complete: size of the header
    std::size_t HeaderSize = 0;

    // Complete: address and port of the real client. Empty when the header carries none (version 1 "UNKNOWN",
    // version 2 "LOCAL" command used by health checks, non-IP address families): keep the address of the connection.
    Optional<boost::asio::ip::address> SourceAddress;
    uint16 SourcePort = 0;
};

// Parses the bytes received so far from the start of a connection.
TC_NETWORK_API ParseResult Parse(std::span<uint8 const> data);
}

#endif // ARGUSCORE_PROXY_PROTOCOL_H
