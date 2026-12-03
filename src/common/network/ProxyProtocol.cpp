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

#include "ProxyProtocol.h"
#include "IpAddress.h"
#include "StringConvert.h"
#include "Util.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <string_view>

namespace Trinity::Net::ProxyProtocol
{
namespace
{
constexpr std::array<uint8, 12> V2Signature = { 0x0D, 0x0A, 0x0D, 0x0A, 0x00, 0x0D, 0x0A, 0x51, 0x55, 0x49, 0x54, 0x0A };
constexpr std::string_view V1Signature = "PROXY ";

constexpr uint8 V2CommandLocal = 0x0;
constexpr uint8 V2CommandProxy = 0x1;

constexpr uint8 V2FamilyInet = 0x1;
constexpr uint8 V2FamilyInet6 = 0x2;

constexpr std::size_t V2InetAddressesSize = 4 + 4 + 2 + 2;
constexpr std::size_t V2Inet6AddressesSize = 16 + 16 + 2 + 2;

ParseResult Incomplete(std::size_t bytesNeeded)
{
    ParseResult result;
    result.Status = ParseStatus::Incomplete;
    result.BytesNeeded = bytesNeeded;
    return result;
}

uint16 ReadBigEndianUInt16(uint8 const* data)
{
    return uint16((uint16(data[0]) << 8) | uint16(data[1]));
}

ParseResult ParseV2(std::span<uint8 const> data)
{
    if (data.size() < V2FixedHeaderSize)
        return Incomplete(V2FixedHeaderSize - data.size());

    uint8 version = data[12] >> 4;
    uint8 command = data[12] & 0xF;
    uint8 family = data[13] >> 4;
    std::size_t payloadSize = ReadBigEndianUInt16(&data[14]);

    if (version != 2 || (command != V2CommandLocal && command != V2CommandProxy) || payloadSize > MaxV2PayloadSize)
        return { };

    std::size_t headerSize = V2FixedHeaderSize + payloadSize;
    if (data.size() < headerSize)
        return Incomplete(headerSize - data.size());

    ParseResult result;
    result.Status = ParseStatus::Complete;
    result.HeaderSize = headerSize;

    // LOCAL: the proxy talks for itself (health check), the addresses must be ignored
    if (command != V2CommandProxy)
        return result;

    uint8 const* addresses = &data[V2FixedHeaderSize];
    switch (family)
    {
        case V2FamilyInet:
        {
            if (payloadSize < V2InetAddressesSize)
                return { };

            boost::asio::ip::address_v4::bytes_type source;
            std::memcpy(source.data(), addresses, source.size());
            result.SourceAddress = boost::asio::ip::address_v4(source);
            result.SourcePort = ReadBigEndianUInt16(addresses + 8);
            break;
        }
        case V2FamilyInet6:
        {
            if (payloadSize < V2Inet6AddressesSize)
                return { };

            boost::asio::ip::address_v6::bytes_type source;
            std::memcpy(source.data(), addresses, source.size());
            result.SourceAddress = boost::asio::ip::address_v6(source);
            result.SourcePort = ReadBigEndianUInt16(addresses + 32);
            break;
        }
        default: // unspecified or unix socket: no usable address
            break;
    }

    return result;
}

ParseResult ParseV1(std::span<uint8 const> data)
{
    std::string_view text(reinterpret_cast<char const*>(data.data()), std::min(data.size(), MaxV1HeaderSize));

    std::size_t lineEnd = text.find('\n');
    if (lineEnd == std::string_view::npos)
    {
        if (data.size() >= MaxV1HeaderSize)
            return { };

        // the line still has to end with "\r\n": one byte is missing after a '\r', at least two otherwise
        return Incomplete(text.back() == '\r' ? 1 : 2);
    }

    if (text[lineEnd - 1] != '\r')
        return { };

    std::vector<std::string_view> tokens = Trinity::Tokenize(text.substr(0, lineEnd - 1), ' ', true);

    ParseResult result;
    result.Status = ParseStatus::Complete;
    result.HeaderSize = lineEnd + 1;

    // "PROXY UNKNOWN[ anything]": the proxy has no address to give
    if (tokens.size() >= 2 && tokens[1] == "UNKNOWN")
        return result;

    // "PROXY TCP4|TCP6 <source address> <destination address> <source port> <destination port>"
    if (tokens.size() != 6 || (tokens[1] != "TCP4" && tokens[1] != "TCP6"))
        return { };

    boost::system::error_code error;
    boost::asio::ip::address source = Trinity::Net::make_address(tokens[2], error);
    if (error || source.is_v4() != (tokens[1] == "TCP4"))
        return { };

    Optional<uint16> sourcePort = Trinity::StringTo<uint16>(tokens[4]);
    if (!sourcePort)
        return { };

    result.SourceAddress = source;
    result.SourcePort = *sourcePort;
    return result;
}
}

ParseResult Parse(std::span<uint8 const> data)
{
    // Both signatures are told apart by their first byte; a connection that does not start with either is refused
    // at once instead of being kept waiting for bytes that will never make it a header.
    std::size_t v2Compared = std::min(data.size(), V2Signature.size());
    if (std::equal(data.begin(), data.begin() + v2Compared, V2Signature.begin()))
    {
        if (data.size() < V2Signature.size())
            return Incomplete(V2Signature.size() - data.size());

        return ParseV2(data);
    }

    std::size_t v1Compared = std::min(data.size(), V1Signature.size());
    if (std::equal(data.begin(), data.begin() + v1Compared, V1Signature.begin()))
    {
        if (data.size() < V1Signature.size())
            return Incomplete(V1Signature.size() - data.size());

        return ParseV1(data);
    }

    return { };
}
}
