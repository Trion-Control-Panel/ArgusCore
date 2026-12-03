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

#include "tc_catch2.h"

#include "ProxyProtocol.h"
#include <array>
#include <string_view>
#include <vector>

namespace
{
using namespace Trinity::Net::ProxyProtocol;

std::vector<uint8> Bytes(std::string_view text)
{
    return std::vector<uint8>(text.begin(), text.end());
}

std::vector<uint8> V2Header(uint8 versionAndCommand, uint8 familyAndTransport, std::vector<uint8> const& payload)
{
    std::array<uint8, V2FixedHeaderSize> const fixedPart =
    {
        0x0D, 0x0A, 0x0D, 0x0A, 0x00, 0x0D, 0x0A, 0x51, 0x55, 0x49, 0x54, 0x0A,
        versionAndCommand, familyAndTransport, uint8(payload.size() >> 8), uint8(payload.size() & 0xFF)
    };

    std::vector<uint8> header;
    header.reserve(fixedPart.size() + payload.size());
    header.insert(header.end(), fixedPart.begin(), fixedPart.end());
    header.insert(header.end(), payload.begin(), payload.end());
    return header;
}

// 203.0.113.7:51234 -> 10.0.0.1:8085
std::vector<uint8> const V2Inet4Payload = { 203, 0, 113, 7, 10, 0, 0, 1, 0xC8, 0x22, 0x1F, 0x95 };

// Feeds the stream to the parser the way the connection initializer does: only as many bytes as the parser asked for.
// Returns the final result and, through consumed, how many bytes of the stream were taken.
ParseResult ReadLikeSocket(std::vector<uint8> const& stream, std::size_t& consumed)
{
    consumed = 0;
    for (;;)
    {
        ParseResult result = Parse(std::span<uint8 const>(stream.data(), consumed));
        if (result.Status != ParseStatus::Incomplete)
            return result;

        REQUIRE(result.BytesNeeded > 0);
        if (consumed + result.BytesNeeded > stream.size())
            return result; // the stream ended before the header did

        consumed += result.BytesNeeded;
    }
}
}

TEST_CASE("ProxyProtocol: version 1 TCP4 header", "[ProxyProtocol]")
{
    std::vector<uint8> header = Bytes("PROXY TCP4 203.0.113.7 10.0.0.1 51234 8085\r\n");
    ParseResult result = Parse(header);

    REQUIRE(result.Status == ParseStatus::Complete);
    REQUIRE(result.HeaderSize == header.size());
    REQUIRE(result.SourceAddress.has_value());
    REQUIRE(result.SourceAddress->to_string() == "203.0.113.7");
    REQUIRE(result.SourcePort == 51234);
}

TEST_CASE("ProxyProtocol: version 1 TCP6 header", "[ProxyProtocol]")
{
    std::vector<uint8> header = Bytes("PROXY TCP6 2001:db8::7 2001:db8::1 51234 8085\r\n");
    ParseResult result = Parse(header);

    REQUIRE(result.Status == ParseStatus::Complete);
    REQUIRE(result.HeaderSize == header.size());
    REQUIRE(result.SourceAddress.has_value());
    REQUIRE(result.SourceAddress->is_v6());
    REQUIRE(result.SourceAddress->to_string() == "2001:db8::7");
    REQUIRE(result.SourcePort == 51234);
}

TEST_CASE("ProxyProtocol: version 1 UNKNOWN keeps the connection address", "[ProxyProtocol]")
{
    for (std::string_view text : { "PROXY UNKNOWN\r\n", "PROXY UNKNOWN ffff::1 ffff::2 1 2\r\n" })
    {
        std::vector<uint8> header = Bytes(text);
        ParseResult result = Parse(header);

        REQUIRE(result.Status == ParseStatus::Complete);
        REQUIRE(result.HeaderSize == header.size());
        REQUIRE_FALSE(result.SourceAddress.has_value());
    }
}

TEST_CASE("ProxyProtocol: version 1 malformed headers are refused", "[ProxyProtocol]")
{
    for (std::string_view text : {
        "PROXY TCP4 203.0.113.7 10.0.0.1 51234\r\n",            // a field is missing
        "PROXY TCP4 203.0.113.7 10.0.0.1 51234 8085 1\r\n",     // one field too many
        "PROXY TCP4  203.0.113.7 10.0.0.1 51234 8085\r\n",      // two separators
        "PROXY TCP4 203.0.113.700 10.0.0.1 51234 8085\r\n",     // not an address
        "PROXY TCP4 2001:db8::7 2001:db8::1 51234 8085\r\n",    // family does not match the address
        "PROXY TCP6 203.0.113.7 10.0.0.1 51234 8085\r\n",
        "PROXY TCP4 203.0.113.7 10.0.0.1 70000 8085\r\n",       // port out of range
        "PROXY TCP4 203.0.113.7 10.0.0.1 port 8085\r\n",
        "PROXY UDP4 203.0.113.7 10.0.0.1 51234 8085\r\n",       // unknown transport
        "PROXY TCP4 203.0.113.7 10.0.0.1 51234 8085\n",         // line not ended with CR LF
        })
    {
        INFO(text);
        REQUIRE(Parse(Bytes(text)).Status == ParseStatus::Invalid);
    }
}

TEST_CASE("ProxyProtocol: version 1 line longer than the maximum is refused", "[ProxyProtocol]")
{
    std::vector<uint8> header = Bytes("PROXY UNKNOWN ");
    header.resize(MaxV1HeaderSize, uint8('a'));
    REQUIRE(Parse(header).Status == ParseStatus::Invalid);

    // one byte below the maximum may still be completed
    header.pop_back();
    REQUIRE(Parse(header).Status == ParseStatus::Incomplete);
}

TEST_CASE("ProxyProtocol: version 2 IPv4 header", "[ProxyProtocol]")
{
    std::vector<uint8> header = V2Header(0x21, 0x11, V2Inet4Payload);
    ParseResult result = Parse(header);

    REQUIRE(result.Status == ParseStatus::Complete);
    REQUIRE(result.HeaderSize == header.size());
    REQUIRE(result.SourceAddress.has_value());
    REQUIRE(result.SourceAddress->to_string() == "203.0.113.7");
    REQUIRE(result.SourcePort == 51234);
}

TEST_CASE("ProxyProtocol: version 2 IPv6 header", "[ProxyProtocol]")
{
    std::vector<uint8> payload(36, 0);
    payload[0] = 0x20; payload[1] = 0x01; payload[2] = 0x0D; payload[3] = 0xB8; payload[15] = 0x07;     // 2001:db8::7
    payload[16] = 0x20; payload[17] = 0x01; payload[18] = 0x0D; payload[19] = 0xB8; payload[31] = 0x01; // 2001:db8::1
    payload[32] = 0xC8; payload[33] = 0x22;                                                             // 51234
    payload[34] = 0x1F; payload[35] = 0x95;                                                             // 8085

    std::vector<uint8> header = V2Header(0x21, 0x21, payload);
    ParseResult result = Parse(header);

    REQUIRE(result.Status == ParseStatus::Complete);
    REQUIRE(result.HeaderSize == header.size());
    REQUIRE(result.SourceAddress.has_value());
    REQUIRE(result.SourceAddress->to_string() == "2001:db8::7");
    REQUIRE(result.SourcePort == 51234);
}

TEST_CASE("ProxyProtocol: version 2 extra TLV bytes are part of the header", "[ProxyProtocol]")
{
    std::vector<uint8> payload = V2Inet4Payload;
    payload.insert(payload.end(), { 0x04, 0x00, 0x03, 0x00, 0x00, 0x00 }); // PP2_TYPE_NOOP, 3 bytes

    std::vector<uint8> header = V2Header(0x21, 0x11, payload);
    ParseResult result = Parse(header);

    REQUIRE(result.Status == ParseStatus::Complete);
    REQUIRE(result.HeaderSize == header.size());
    REQUIRE(result.SourceAddress->to_string() == "203.0.113.7");
}

TEST_CASE("ProxyProtocol: version 2 without a usable address keeps the connection address", "[ProxyProtocol]")
{
    // LOCAL command (health check of the proxy): addresses are ignored even when present
    ParseResult local = Parse(V2Header(0x20, 0x11, V2Inet4Payload));
    REQUIRE(local.Status == ParseStatus::Complete);
    REQUIRE_FALSE(local.SourceAddress.has_value());

    // LOCAL command with no payload at all
    ParseResult emptyLocal = Parse(V2Header(0x20, 0x00, { }));
    REQUIRE(emptyLocal.Status == ParseStatus::Complete);
    REQUIRE(emptyLocal.HeaderSize == V2FixedHeaderSize);
    REQUIRE_FALSE(emptyLocal.SourceAddress.has_value());

    // PROXY command, unspecified family
    ParseResult unspecified = Parse(V2Header(0x21, 0x00, { }));
    REQUIRE(unspecified.Status == ParseStatus::Complete);
    REQUIRE_FALSE(unspecified.SourceAddress.has_value());

    // PROXY command, unix socket addresses
    ParseResult unixSocket = Parse(V2Header(0x21, 0x31, std::vector<uint8>(216, 0)));
    REQUIRE(unixSocket.Status == ParseStatus::Complete);
    REQUIRE_FALSE(unixSocket.SourceAddress.has_value());
}

TEST_CASE("ProxyProtocol: version 2 malformed headers are refused", "[ProxyProtocol]")
{
    // wrong version
    REQUIRE(Parse(V2Header(0x11, 0x11, V2Inet4Payload)).Status == ParseStatus::Invalid);
    // unknown command
    REQUIRE(Parse(V2Header(0x22, 0x11, V2Inet4Payload)).Status == ParseStatus::Invalid);
    // IPv4 family with a payload too short for IPv4 addresses
    REQUIRE(Parse(V2Header(0x21, 0x11, std::vector<uint8>(11, 0))).Status == ParseStatus::Invalid);
    // IPv6 family with a payload too short for IPv6 addresses
    REQUIRE(Parse(V2Header(0x21, 0x21, std::vector<uint8>(35, 0))).Status == ParseStatus::Invalid);

    // announced payload above the accepted maximum: refused from the fixed part alone, before reading any of it
    std::vector<uint8> oversized = V2Header(0x21, 0x11, { });
    oversized[14] = uint8((MaxV2PayloadSize + 1) >> 8);
    oversized[15] = uint8((MaxV2PayloadSize + 1) & 0xFF);
    REQUIRE(Parse(oversized).Status == ParseStatus::Invalid);
}

TEST_CASE("ProxyProtocol: anything that is not a header is refused from its first byte", "[ProxyProtocol]")
{
    REQUIRE(Parse(Bytes("G")).Status == ParseStatus::Invalid);                 // "GET / HTTP/1.1"
    REQUIRE(Parse(Bytes("WORLD OF WARCRAFT")).Status == ParseStatus::Invalid); // world protocol greeting
    REQUIRE(Parse(std::vector<uint8>{ 0x16, 0x03, 0x01 }).Status == ParseStatus::Invalid); // TLS ClientHello
    REQUIRE(Parse(Bytes("PROXZ")).Status == ParseStatus::Invalid);
    REQUIRE(Parse(std::vector<uint8>{ 0x0D, 0x0A, 0x0D, 0x0B }).Status == ParseStatus::Invalid);
}

TEST_CASE("ProxyProtocol: nothing received yet asks for more", "[ProxyProtocol]")
{
    ParseResult result = Parse({ });
    REQUIRE(result.Status == ParseStatus::Incomplete);
    REQUIRE(result.BytesNeeded > 0);
}

TEST_CASE("ProxyProtocol: incremental reads never take bytes that follow the header", "[ProxyProtocol]")
{
    // what the client sends right behind the header (start of a TLS ClientHello) must stay in the socket
    std::vector<uint8> const trailing = { 0x16, 0x03, 0x01, 0x02, 0x00, 0x01, 0x00, 0x01, 0xFC, 0x03, 0x03, 0x0D, 0x0A, 0x0D, 0x0A };

    std::vector<std::vector<uint8>> headers =
    {
        Bytes("PROXY TCP4 203.0.113.7 10.0.0.1 51234 8085\r\n"),
        Bytes("PROXY TCP4 203.0.113.7 10.0.0.1 5123 8085\r\n"),     // odd and even lengths both end on the last byte
        Bytes("PROXY TCP6 2001:db8::7 2001:db8::1 51234 8085\r\n"),
        Bytes("PROXY UNKNOWN\r\n"),
        V2Header(0x21, 0x11, V2Inet4Payload),
        V2Header(0x20, 0x00, { }),
        V2Header(0x21, 0x31, std::vector<uint8>(216, 0)),
    };

    for (std::vector<uint8> const& header : headers)
    {
        std::vector<uint8> stream = header;
        stream.insert(stream.end(), trailing.begin(), trailing.end());

        std::size_t consumed = 0;
        ParseResult result = ReadLikeSocket(stream, consumed);

        REQUIRE(result.Status == ParseStatus::Complete);
        REQUIRE(result.HeaderSize == header.size());
        REQUIRE(consumed == header.size());
    }
}

TEST_CASE("ProxyProtocol: a header cut short stays incomplete", "[ProxyProtocol]")
{
    for (std::vector<uint8> const& header : { Bytes("PROXY TCP4 203.0.113.7 10.0.0.1 51234 8085\r\n"), V2Header(0x21, 0x11, V2Inet4Payload) })
    {
        for (std::size_t size = 0; size < header.size(); ++size)
        {
            INFO("size " << size);
            ParseResult result = Parse(std::span<uint8 const>(header.data(), size));
            REQUIRE(result.Status == ParseStatus::Incomplete);
            REQUIRE(result.BytesNeeded > 0);
            REQUIRE(size + result.BytesNeeded <= header.size());
        }
    }
}
